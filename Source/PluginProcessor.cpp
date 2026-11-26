#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
using Attr = juce::AudioParameterFloatAttributes;

std::unique_ptr<juce::AudioParameterFloat> makeAmount (const char* id, const juce::String& name)
{
    return std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { id, 1 }, name,
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f,
        Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }));
}
}

juce::AudioProcessorValueTreeState::ParameterLayout FalaciaProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ids::shaper, 1 }, "Shaper",
        juce::NormalisableRange<float> (-1.0f, 1.0f, 0.001f), 0.0f,
        Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })));

    layout.add (makeAmount (ids::warmth,   "Warmth"));
    layout.add (makeAmount (ids::bitcrash, "Bit Crash"));
    layout.add (makeAmount (ids::chorus,   "Chorus"));
    layout.add (makeAmount (ids::autopan,  "Autopan"));
    layout.add (makeAmount (ids::delay,    "Delay"));
    layout.add (makeAmount (ids::reverb,   "Reverb"));
    layout.add (makeAmount (ids::air,      "Air"));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ids::mix, 1 }, "Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f,
        Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ids::output, 1 }, "Output",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " dB"; })));

    return layout;
}

FalaciaProcessor::FalaciaProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "FALACIA_STATE", createLayout())
{
    pShaper   = apvts.getRawParameterValue (ids::shaper);
    pWarmth   = apvts.getRawParameterValue (ids::warmth);
    pBitcrash = apvts.getRawParameterValue (ids::bitcrash);
    pChorus   = apvts.getRawParameterValue (ids::chorus);
    pAutopan  = apvts.getRawParameterValue (ids::autopan);
    pDelay    = apvts.getRawParameterValue (ids::delay);
    pReverb   = apvts.getRawParameterValue (ids::reverb);
    pAir      = apvts.getRawParameterValue (ids::air);
    pMix      = apvts.getRawParameterValue (ids::mix);
    pOutput   = apvts.getRawParameterValue (ids::output);
}

bool FalaciaProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void FalaciaProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    reverb.setSampleRate (sampleRate);
    reverb.reset();
}

falacia::Params FalaciaProcessor::readParams() const
{
    falacia::Params p;
    p.shaper   = pShaper->load();
    p.warmth   = pWarmth->load();
    p.bitcrash = pBitcrash->load();
    p.chorus   = pChorus->load();
    p.autopan  = pAutopan->load();
    p.delay    = pDelay->load();
    p.reverb   = pReverb->load();
    p.air      = pAir->load();
    p.mix      = pMix->load();
    p.outputDb = pOutput->load();
    return p;
}

void FalaciaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (buffer.getNumChannels() < 2)
        return;

    const int n = buffer.getNumSamples();
    const auto p = readParams();

    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm())
                bpm = *b;

    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);

    engine.processPre (l, r, n, p, bpm);

    juce::Reverb::Parameters rp;
    rp.roomSize   = 0.35f + 0.55f * p.reverb;
    rp.damping    = 0.45f;
    rp.wetLevel   = p.reverb * 0.30f;
    rp.dryLevel   = 0.5f;           // x2 interno = ganancia 1.0 (transparente con Reverb = 0)
    rp.width      = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    reverb.processStereo (l, r, n);

    engine.processPost (l, r, n, p);
}

juce::AudioProcessorEditor* FalaciaProcessor::createEditor()
{
    return new FalaciaEditor (*this);
}

void FalaciaProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void FalaciaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FalaciaProcessor();
}
