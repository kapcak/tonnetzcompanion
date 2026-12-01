#include "PreviewSynth.h"

#include <cmath>
#include <cstddef>

namespace tonnetz
{
namespace
{
constexpr double twoPi = juce::MathConstants<double>::twoPi;
constexpr float voiceGain = 0.18f;
constexpr double silenceLevel = 1.0e-3;

struct Preset
{
    std::array<float, 8> harmonics;
    double attackSeconds;
    double decaySeconds;
};

// Harmonic weights k = 1..8. Literal table from the iteration-3 spec.
constexpr Preset presetTable[] = {
    { { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, 0.008, 1.2 },   // Sine
    { { 1.0f, 0.30f, 0.15f, 0.08f, 0.0f, 0.0f, 0.0f, 0.0f }, 0.060, 2.5 }, // Soft Pad
    { { 1.0f, 0.0f, 0.50f, 0.0f, 0.25f, 0.0f, 0.12f, 0.0f }, 0.003, 1.5 },  // Bell
    { { 1.0f, 0.60f, 0.0f, 0.40f, 0.0f, 0.0f, 0.0f, 0.20f }, 0.015, 3.0 },  // Organ
    { { 1.0f, 0.50f, 0.33f, 0.25f, 0.20f, 0.16f, 0.14f, 0.12f }, 0.002, 0.35 }, // Pluck
    { { 1.0f, 0.50f, 0.33f, 0.25f, 0.20f, 0.16f, 0.14f, 0.12f }, 0.005, 1.2 },  // Saw
    { { 1.0f, 0.0f, 0.33f, 0.0f, 0.20f, 0.0f, 0.14f, 0.0f }, 0.005, 1.2 },  // Square
    { { 1.0f, 0.0f, 0.0f, 0.50f, 0.0f, 0.0f, 0.30f, 0.0f }, 0.005, 2.0 },   // Glass
};

constexpr int numPresets = static_cast<int> (sizeof (presetTable) / sizeof (presetTable[0]));
}

void PreviewSynth::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    reset();
}

void PreviewSynth::reset()
{
    fifo.reset();

    for (auto& voice : voices)
        voice = Voice {};

    nextVoiceToSteal = 0;
}

void PreviewSynth::setPreset (int index)
{
    presetIndex.store (juce::jlimit (0, numPresets - 1, index), std::memory_order_relaxed);
}

void PreviewSynth::trigger (const std::array<int, 3>& midiNotes)
{
    const auto scope = fifo.write (1);

    if (scope.blockSize1 > 0)
        pending[static_cast<std::size_t> (scope.startIndex1)] = midiNotes;
    else if (scope.blockSize2 > 0)
        pending[static_cast<std::size_t> (scope.startIndex2)] = midiNotes;
    // Full FIFO: drop silently.
}

void PreviewSynth::startVoice (const std::array<int, 3>& midiNotes)
{
    const auto& preset = presetTable[juce::jlimit (0, numPresets - 1,
                                                   presetIndex.load (std::memory_order_relaxed))];

    float weightSum = 0.0f;
    for (const float weight : preset.harmonics)
        weightSum += weight;

    for (const int note : midiNotes)
    {
        int index = -1;

        for (int i = 0; i < numVoices; ++i)
        {
            if (! voices[static_cast<std::size_t> (i)].active)
            {
                index = i;
                break;
            }
        }

        if (index < 0)
        {
            index = nextVoiceToSteal;
            nextVoiceToSteal = (nextVoiceToSteal + 1) % numVoices;
        }

        auto& voice = voices[static_cast<std::size_t> (index)];
        const double frequency = 440.0 * std::pow (2.0, (note - 69) / 12.0);

        voice = Voice {};
        voice.active = true;
        voice.inAttack = true;
        voice.phaseIncrement = twoPi * frequency / sampleRate;
        voice.attackIncrement = 1.0 / (preset.attackSeconds * sampleRate);
        voice.decayCoefficient = std::pow (silenceLevel, 1.0 / (preset.decaySeconds * sampleRate));

        // Normalise so the summed harmonics never exceed the sine level.
        for (int k = 0; k < numHarmonics; ++k)
            voice.amplitudes[static_cast<std::size_t> (k)] =
                preset.harmonics[static_cast<std::size_t> (k)] / weightSum;
    }
}

void PreviewSynth::render (juce::AudioBuffer<float>& buffer)
{
    const auto scope = fifo.read (fifo.getNumReady());

    for (int i = 0; i < scope.blockSize1; ++i)
        startVoice (pending[static_cast<std::size_t> (scope.startIndex1 + i)]);

    for (int i = 0; i < scope.blockSize2; ++i)
        startVoice (pending[static_cast<std::size_t> (scope.startIndex2 + i)]);

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    if (numChannels == 0)
        return;

    auto* left = buffer.getWritePointer (0);
    auto* right = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int n = 0; n < numSamples; ++n)
    {
        float mixed = 0.0f;

        for (auto& voice : voices)
        {
            if (! voice.active)
                continue;

            double sines = 0.0;
            for (int k = 0; k < numHarmonics; ++k)
            {
                const float amplitude = voice.amplitudes[static_cast<std::size_t> (k)];

                if (amplitude != 0.0f)
                    sines += amplitude * std::sin (voice.phase * (k + 1));
            }

            mixed += static_cast<float> (voice.envelope * sines) * voiceGain;

            voice.phase += voice.phaseIncrement;

            if (voice.phase >= twoPi)
                voice.phase -= twoPi;

            if (voice.inAttack)
            {
                voice.envelope += voice.attackIncrement;

                if (voice.envelope >= 1.0)
                {
                    voice.envelope = 1.0;
                    voice.inAttack = false;
                }
            }
            else
            {
                voice.envelope *= voice.decayCoefficient;

                if (voice.envelope < silenceLevel)
                    voice.active = false;
            }
        }

        left[n] += mixed;
        if (right != nullptr)
            right[n] += mixed;
    }
}
}
