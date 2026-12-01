#pragma once

#include <array>

#include <juce_audio_basics/juce_audio_basics.h>

namespace tonnetz
{
// Small allocation-free preview synth: fixed 8-voice pool fed by a lock-free
// FIFO. trigger() is message-thread only; render() is audio-thread only.
class PreviewSynth
{
public:
    PreviewSynth() = default;

    void prepare (double newSampleRate);
    void reset();

    void trigger (const std::array<int, 3>& midiNotes);
    void render (juce::AudioBuffer<float>& buffer);

private:
    static constexpr int numVoices = 8;
    static constexpr int fifoCapacity = 8;

    struct Voice
    {
        bool active = false;
        bool inAttack = true;
        double phase = 0.0;
        double phaseIncrement = 0.0;
        double envelope = 0.0;
        double attackIncrement = 0.0;
        double decayCoefficient = 0.0;
    };

    void startVoice (const std::array<int, 3>& midiNotes);

    double sampleRate = 44100.0;
    std::array<Voice, numVoices> voices {};
    int nextVoiceToSteal = 0;

    juce::AbstractFifo fifo { fifoCapacity };
    std::array<std::array<int, 3>, fifoCapacity> pending {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PreviewSynth)
};
}
