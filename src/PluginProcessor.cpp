#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "TriadState.h"

#include <cmath>

TonnetzAudioProcessor::TonnetzAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TonnetzCompanion", createParameterLayout())
{
    apvts.addParameterListener (tonnetz::previewSoundParamId, this);
    syncPreviewSoundPreset();
}

TonnetzAudioProcessor::~TonnetzAudioProcessor()
{
    apvts.removeParameterListener (tonnetz::previewSoundParamId, this);
}

void TonnetzAudioProcessor::parameterChanged (const juce::String& parameterID, float newValue)
{
    if (parameterID == tonnetz::previewSoundParamId)
        previewSynth.setPreset (static_cast<int> (std::lround (newValue)));
}

void TonnetzAudioProcessor::syncPreviewSoundPreset()
{
    if (const auto* value = apvts.getRawParameterValue (tonnetz::previewSoundParamId))
        previewSynth.setPreset (static_cast<int> (std::lround (value->load())));
}

juce::AudioProcessorValueTreeState::ParameterLayout TonnetzAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        tonnetz::chordLengthParamId, "Chord Length",
        juce::StringArray { "1/4 beat", "1/2 beat", "1 beat", "2 beats",
                            "4 beats", "8 beats", "16 beats" },
        tonnetz::defaultChordLengthIndex));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        tonnetz::previewSoundParamId, "Preview Sound",
        juce::StringArray { "Sine", "Soft Pad", "Bell", "Organ",
                            "Pluck", "Saw", "Square", "Glass" },
        tonnetz::defaultPreviewSoundIndex));

    return layout;
}

juce::var TonnetzAudioProcessor::getViewState()
{
    const juce::ScopedLock lock (viewStateLock);
    return viewState;
}

void TonnetzAudioProcessor::setViewState (const juce::var& state)
{
    const juce::ScopedLock lock (viewStateLock);
    viewState = state;
}

void TonnetzAudioProcessor::prepareToPlay (double sampleRate, int)
{
    detector.reset();
    previewSynth.prepare (sampleRate);
    packedTriad.store (0, std::memory_order_relaxed);
}

void TonnetzAudioProcessor::triggerPreview (std::array<int, 3> midiNotes)
{
    previewSynth.trigger (midiNotes);
}

void TonnetzAudioProcessor::releaseResources()
{
}

bool TonnetzAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void TonnetzAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                          juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    if (auto* head = getPlayHead())
        if (const auto position = head->getPosition())
            if (const auto bpm = position->getBpm())
                hostBpm.store (*bpm, std::memory_order_relaxed);

    buffer.clear();
    previewSynth.render (buffer);

    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();

        if (msg.isNoteOn())
            detector.noteOn (msg.getNoteNumber());
        else if (msg.isNoteOff())
            detector.noteOff (msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            detector.reset();
    }

    const auto triad = detector.currentTriad();
    packedTriad.store (triad.has_value()
                           ? tonnetz::packTriad (triad->rootPc, triad->mode, true)
                           : tonnetz::packTriad (0, tonnetz::Mode::Major, false),
                       std::memory_order_relaxed);
}

juce::AudioProcessorEditor* TonnetzAudioProcessor::createEditor()
{
    return new TonnetzAudioProcessorEditor (*this);
}

bool TonnetzAudioProcessor::hasEditor() const
{
    return true;
}

const juce::String TonnetzAudioProcessor::getName() const
{
    return "Tonnetz Companion";
}

bool TonnetzAudioProcessor::acceptsMidi() const
{
    return true;
}

bool TonnetzAudioProcessor::producesMidi() const
{
    return false;
}

bool TonnetzAudioProcessor::isMidiEffect() const
{
    return false;
}

double TonnetzAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int TonnetzAudioProcessor::getNumPrograms()
{
    return 1;
}

int TonnetzAudioProcessor::getCurrentProgram()
{
    return 0;
}

void TonnetzAudioProcessor::setCurrentProgram (int)
{
}

const juce::String TonnetzAudioProcessor::getProgramName (int)
{
    return {};
}

void TonnetzAudioProcessor::changeProgramName (int, const juce::String&)
{
}

void TonnetzAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("viewState", getViewState(), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void TonnetzAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0)
        return;

    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    const auto tree = juce::ValueTree::fromXml (*xml);
    if (! tree.isValid())
        return;

    setViewState (tree.getProperty ("viewState"));
    apvts.replaceState (tree);
    syncPreviewSoundPreset();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TonnetzAudioProcessor();
}
