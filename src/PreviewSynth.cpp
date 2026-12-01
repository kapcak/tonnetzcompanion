#include "PreviewSynth.h"

#include <cmath>

namespace tonnetz
{
namespace
{
constexpr double twoPi = juce::MathConstants<double>::twoPi;
constexpr float voiceGain = 0.18f;
constexpr double attackSeconds = 0.008;
constexpr double decaySeconds = 1.2;
constexpr double silenceLevel = 1.0e-3;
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
        voice.attackIncrement = 1.0 / (attackSeconds * sampleRate);
        voice.decayCoefficient = std::pow (silenceLevel, 1.0 / (decaySeconds * sampleRate));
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

            const double sines = std::sin (voice.phase) + 0.25 * std::sin (2.0 * voice.phase);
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
