#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "TriadState.h"

TonnetzAudioProcessor::TonnetzAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

TonnetzAudioProcessor::~TonnetzAudioProcessor() = default;

void TonnetzAudioProcessor::prepareToPlay (double, int)
{
    detector.reset();
    packedTriad.store (0, std::memory_order_relaxed);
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
    buffer.clear();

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

void TonnetzAudioProcessor::getStateInformation (juce::MemoryBlock&)
{
}

void TonnetzAudioProcessor::setStateInformation (const void*, int)
{
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TonnetzAudioProcessor();
}
