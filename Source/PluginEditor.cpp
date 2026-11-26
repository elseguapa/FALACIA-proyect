#include "PluginEditor.h"

// ---------------------------------------------------------------------------
// LookAndFeel
// ---------------------------------------------------------------------------
FalaciaLookAndFeel::FalaciaLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, theme::text);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, theme::accent.withAlpha (0.4f));
    setColour (juce::Label::textColourId, theme::text);
}

void FalaciaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float startAngle, float endAngle,
                                           juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const float arcR = radius - 2.0f;
    const float stroke = 4.0f;

    // pista
    juce::Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (theme::knobTrack);
    g.strokePath (track, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // valor (bipolar si el rango incluye negativos)
    float from = startAngle, to = angle;
    if (slider.getMinimum() < 0.0)
    {
        const float zeroPos = (float) ((0.0 - slider.getMinimum()) / (slider.getMaximum() - slider.getMinimum()));
        from = startAngle + zeroPos * (endAngle - startAngle);
    }
    if (from > to) std::swap (from, to);

    if (to - from > 0.001f)
    {
        juce::Path value;
        value.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, from, to, true);

        // brillo
        g.setColour (theme::accent.withAlpha (0.25f));
        g.strokePath (value, juce::PathStrokeType (stroke + 5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setGradientFill (juce::ColourGradient (theme::accent2, c.x - arcR, c.y + arcR,
                                                 theme::accent, c.x + arcR, c.y - arcR, false));
        g.strokePath (value, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // cuerpo
    const float bodyR = radius - 9.0f;
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (c.x - bodyR, c.y - bodyR + 2.5f, bodyR * 2.0f, bodyR * 2.0f);

    g.setGradientFill (juce::ColourGradient (theme::knobBodyHi, c.x, c.y - bodyR,
                                             theme::knobBodyLo, c.x, c.y + bodyR, false));
    g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    g.setColour (theme::panelEdge);
    g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.2f);

    // indicador
    const float inner = bodyR * 0.45f, outer = bodyR * 0.88f;
    const float sa = std::sin (angle), ca = std::cos (angle);
    juce::Line<float> pointer (c.x + inner * sa, c.y - inner * ca, c.x + outer * sa, c.y - outer * ca);
    g.setColour (theme::accent2);
    g.drawLine (pointer, 3.0f);
}

// ---------------------------------------------------------------------------
// Editor
// ---------------------------------------------------------------------------
namespace
{
constexpr int kWidth = 760, kHeight = 500;
constexpr int kHeader = 86, kFooter = 104;
}

FalaciaEditor::FalaciaEditor (FalaciaProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);

    setupKnob (knobs[0], ids::shaper,   "SHAPER");
    setupKnob (knobs[1], ids::warmth,   "WARMTH");
    setupKnob (knobs[2], ids::bitcrash, "BIT CRASH");
    setupKnob (knobs[3], ids::chorus,   "CHORUS");
    setupKnob (knobs[4], ids::autopan,  "AUTOPAN");
    setupKnob (knobs[5], ids::delay,    "DELAY");
    setupKnob (knobs[6], ids::reverb,   "REVERB");
    setupKnob (knobs[7], ids::air,      "AIR");
    setupKnob (knobs[8], ids::mix,      "MIX");
    setupKnob (knobs[9], ids::output,   "OUTPUT");

    setSize (kWidth, kHeight);
}

FalaciaEditor::~FalaciaEditor()
{
    setLookAndFeel (nullptr);
}

void FalaciaEditor::setupKnob (Knob& k, const char* paramId, const juce::String& name)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                  juce::MathConstants<float>::pi * 2.8f, true);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 18);
    k.slider.setMouseDragSensitivity (180);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, paramId, k.slider);

    // doble clic -> valor por defecto
    if (auto* param = processor.apvts.getParameter (paramId))
        k.slider.setDoubleClickReturnValue (true, (double) param->convertFrom0to1 (param->getDefaultValue()));

    k.label.setText (name, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)).withExtraKerningFactor (0.12f));
    k.label.setColour (juce::Label::textColourId, theme::textDim);
    k.label.setInterceptsMouseClicks (false, false);

    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);
}

void FalaciaEditor::placeKnob (Knob& k, juce::Rectangle<int> cell)
{
    auto r = cell.reduced (4);
    k.label.setBounds (r.removeFromTop (22));
    k.slider.setBounds (r);
}

void FalaciaEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (kHeader);
    auto footer = area.removeFromBottom (kFooter);
    auto grid = area.reduced (20, 4);

    const int cw = grid.getWidth() / 4;
    const int ch = grid.getHeight() / 2;

    for (int i = 0; i < 8; ++i)
    {
        cells[(size_t) i] = juce::Rectangle<int> (grid.getX() + (i % 4) * cw,
                                                  grid.getY() + (i / 4) * ch, cw, ch).reduced (6);
        placeKnob (knobs[(size_t) i], cells[(size_t) i]);
    }

    auto f = footer.reduced (20, 6);
    const int fw = 150;
    cells[9] = f.removeFromRight (fw).reduced (4);
    cells[8] = f.removeFromRight (fw).reduced (4);
    placeKnob (knobs[8], cells[8]);
    placeKnob (knobs[9], cells[9]);
}

void FalaciaEditor::paint (juce::Graphics& g)
{
    // fondo
    g.setGradientFill (juce::ColourGradient (theme::bgTop, 0.0f, 0.0f,
                                             theme::bgBottom, 0.0f, (float) getHeight(), false));
    g.fillAll();

    // halo decorativo
    g.setGradientFill (juce::ColourGradient (theme::accent.withAlpha (0.16f), (float) getWidth() * 0.5f, 0.0f,
                                             juce::Colours::transparentBlack, (float) getWidth() * 0.5f, 220.0f, true));
    g.fillRect (0, 0, getWidth(), 240);

    // título
    {
        const auto titleFont = juce::Font (juce::FontOptions (40.0f, juce::Font::bold)).withExtraKerningFactor (0.22f);
        g.setFont (titleFont);

        g.setColour (theme::accent.withAlpha (0.28f));
        g.drawText ("FALACIA", 29, 13, 360, 50, juce::Justification::centredLeft);

        g.setGradientFill (juce::ColourGradient (theme::accent2, 28.0f, 14.0f,
                                                 theme::accent, 260.0f, 60.0f, false));
        g.drawText ("FALACIA", 28, 12, 360, 50, juce::Justification::centredLeft);

        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::plain)).withExtraKerningFactor (0.3f));
        g.setColour (theme::textDim);
        g.drawText ("MULTI EFFECT", 30, 58, 240, 16, juce::Justification::centredLeft);

        g.drawText ("8 FX  /  ONE KNOB EACH", getWidth() - 270, 30, 242, 16, juce::Justification::centredRight);
    }

    // línea de cabecera
    juce::ColourGradient line (juce::Colours::transparentBlack, 20.0f, 0.0f,
                               juce::Colours::transparentBlack, (float) getWidth() - 20.0f, 0.0f, false);
    line.addColour (0.5, theme::accent.withAlpha (0.8f));
    g.setGradientFill (line);
    g.fillRect (20, kHeader - 6, getWidth() - 40, 2);

    // paneles de cada control
    for (const auto& c : cells)
    {
        const auto rc = c.toFloat();
        g.setColour (theme::panel.withAlpha (0.78f));
        g.fillRoundedRectangle (rc, 12.0f);
        g.setColour (theme::panelEdge.withAlpha (0.8f));
        g.drawRoundedRectangle (rc.reduced (0.5f), 12.0f, 1.0f);
    }

    // pie
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::plain)).withExtraKerningFactor (0.2f));
    g.setColour (theme::textDim.withAlpha (0.8f));
    g.drawText ("FALACIA  v1.0  -  VST3", 28, getHeight() - 34, 300, 16, juce::Justification::centredLeft);
}
