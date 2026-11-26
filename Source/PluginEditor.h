#pragma once

#include "PluginProcessor.h"
#include <array>

// ---------------------------------------------------------------------------
// Tema visual. Todos los colores viven aquí para poder adaptarlos fácilmente
// a la estética de una imagen de referencia.
// ---------------------------------------------------------------------------
namespace theme
{
inline const juce::Colour bgTop      { 0xff0c0716 };
inline const juce::Colour bgBottom   { 0xff1c0d33 };
inline const juce::Colour panel      { 0xff160c28 };
inline const juce::Colour panelEdge  { 0xff3a2563 };
inline const juce::Colour accent     { 0xffb765ff };   // violeta
inline const juce::Colour accent2    { 0xff35e4ff };   // cian
inline const juce::Colour text       { 0xffeee4ff };
inline const juce::Colour textDim    { 0xff8f7fb0 };
inline const juce::Colour knobTrack  { 0xff2c1f47 };
inline const juce::Colour knobBodyHi { 0xff3a2860 };
inline const juce::Colour knobBodyLo { 0xff0f0920 };
}

class FalaciaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    FalaciaLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;
};

class FalaciaEditor : public juce::AudioProcessorEditor
{
public:
    explicit FalaciaEditor (FalaciaProcessor&);
    ~FalaciaEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void setupKnob (Knob&, const char* paramId, const juce::String& name);
    static void placeKnob (Knob&, juce::Rectangle<int> cell);

    FalaciaProcessor& processor;
    FalaciaLookAndFeel lnf;
    std::array<Knob, 10> knobs;                       // 0-7 efectos, 8 mix, 9 output
    std::array<juce::Rectangle<int>, 10> cells;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FalaciaEditor)
};
