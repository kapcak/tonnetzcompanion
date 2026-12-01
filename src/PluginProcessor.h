#pragma once

#include <array>
#include <atomic>
#include <cstdint>

#include <juce_audio_processors/juce_audio_processors.h>

#include "ChordDetector.h"
#include "PreviewSynth.h"

namespace tonnetz
{
constexpr const char* chordLengthParamId = "chordLength";
constexpr int defaultChordLengthIndex = 4;
constexpr const char* previewSoundParamId = "previewSound";
constexpr int defaultPreviewSoundIndex = 0;
}

class TonnetzAudioProcessor : public juce::AudioProcessor,
                              private juce::AudioProcessorValueTreeState::Listener
{
public:
    TonnetzAudioProcessor();
    ~TonnetzAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    std::uint16_t getPackedTriad() const { return packedTriad.load (std::memory_order_relaxed); }

    double getHostBpm() const { return hostBpm.load (std::memory_order_relaxed); }

    juce::AudioProcessorValueTreeState& getValueTreeState() { return apvts; }

    juce::var getViewState();
    void setViewState (const juce::var& state);

    void triggerPreview (std::array<int, 3> midiNotes);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void syncPreviewSoundPreset();

    tonnetz::ChordDetector detector;
    tonnetz::PreviewSynth previewSynth;
    std::atomic<std::uint16_t> packedTriad { 0 };
    std::atomic<double> hostBpm { 120.0 };

    juce::AudioProcessorValueTreeState apvts;
    juce::CriticalSection viewStateLock;
    juce::var viewState;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonnetzAudioProcessor)
};
