#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "FX.h"

namespace ids
{
inline constexpr const char* shaper   = "shaper";
inline constexpr const char* warmth   = "warmth";
inline constexpr const char* bitcrash = "bitcrash";
inline constexpr const char* chorus   = "chorus";
inline constexpr const char* autopan  = "autopan";
inline constexpr const char* delay    = "delay";
inline constexpr const char* reverb   = "reverb";
inline constexpr const char* air      = "air";
inline constexpr const char* mix      = "mix";
inline constexpr const char* output   = "output";
}

class FalaciaProcessor : public juce::AudioProcessor
{
public:
    FalaciaProcessor();
    ~FalaciaProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Falacia"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    falacia::Params readParams() const;

    falacia::Engine engine;
    juce::Reverb reverb;

    std::atomic<float>* pShaper   = nullptr;
    std::atomic<float>* pWarmth   = nullptr;
    std::atomic<float>* pBitcrash = nullptr;
    std::atomic<float>* pChorus   = nullptr;
    std::atomic<float>* pAutopan  = nullptr;
    std::atomic<float>* pDelay    = nullptr;
    std::atomic<float>* pReverb   = nullptr;
    std::atomic<float>* pAir      = nullptr;
    std::atomic<float>* pMix      = nullptr;
    std::atomic<float>* pOutput   = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FalaciaProcessor)
};
