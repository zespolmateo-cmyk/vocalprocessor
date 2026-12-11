#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace mvp::ui
{
namespace col
{
const juce::Colour cream     { 0xFFF3E6D0 };
const juce::Colour creamDim  { 0xFFD9B9A3 };
const juce::Colour redTop    { 0xFFAC1520 };
const juce::Colour redBottom { 0xFF6A0910 };
const juce::Colour recessTop { 0xFF5C070D };
const juce::Colour recessBot { 0xFF43050A };
const juce::Colour glass     { 0xFF130607 };
const juce::Colour glassEdge { 0xFF311114 };
const juce::Colour accentA   { 0xFFF4B942 };   // Layer A (gold)
const juce::Colour accentB   { 0xFF8FD3FF };   // Layer B (ice)
const juce::Colour accentC   { 0xFFFFD9B8 };   // centre / master
const juce::Colour ledOn     { 0xFF4BFF6E };
const juce::Colour ledOff    { 0xFF1C3320 };
} // namespace col

juce::Font font (float height, bool bold = true);
void drawEngraved (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> area,
                   juce::Justification just, float height, juce::Colour colour = col::cream);
void drawGlass (juce::Graphics& g, juce::Rectangle<float> r, float corner);
void drawRecess (juce::Graphics& g, juce::Rectangle<float> r, float corner);
void drawScrew (juce::Graphics& g, juce::Point<float> centre, float radius, float slotAngle);
void drawLogoBadge (juce::Graphics& g, juce::Rectangle<float> badge);
juce::Image makeWoodImage (int width, int height, bool verticalGrain, int seed);

class MateoLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MateoLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1,
                           juce::Slider&) override;

    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;

    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    juce::Font getPopupMenuFont() override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;

    void fillTextEditorBackground (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int w, int h, juce::TextEditor&) override;
};
} // namespace mvp::ui
