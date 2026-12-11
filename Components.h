#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "MateoLookAndFeel.h"
#include "SampleSource.h"

namespace mvp::ui
{
using APVTS = juce::AudioProcessorValueTreeState;

//==============================================================================
// 3D rotary knob with its name underneath (shows the value while hovering/dragging)
class Knob : public juce::Component
{
public:
    Knob (APVTS& state, const juce::String& paramId, const juce::String& label, juce::Colour accent, bool bipolar = false);
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { repaint(); }

    juce::Slider slider;

private:
    juce::String label;
    std::unique_ptr<APVTS::SliderAttachment> attachment;
};

//==============================================================================
// Hardware-style push button with an LED
class LedButton : public juce::Button
{
public:
    explicit LedButton (const juce::String& text, bool withLed = true);
    void paintButton (juce::Graphics&, bool over, bool down) override;
    bool showLed;
    juce::Colour ledColour { col::ledOn };
    float fontSize = 12.0f;
};

// LedButton bound to a bool parameter
class ParamToggle : public LedButton
{
public:
    ParamToggle (APVTS& state, const juce::String& paramId, const juce::String& text, bool withLed = true);
private:
    std::unique_ptr<APVTS::ButtonAttachment> attachment;
};

// Row of radio LedButtons bound to a choice parameter
class ChoiceButtons : public juce::Component
{
public:
    ChoiceButtons (APVTS& state, const juce::String& paramId, const juce::StringArray& labels);
    void resized() override;
private:
    juce::OwnedArray<LedButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

//==============================================================================
class ArrowButton : public juce::Button
{
public:
    explicit ArrowButton (bool pointsLeft) : juce::Button (pointsLeft ? "<" : ">"), left (pointsLeft) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    bool left;
};

// "<  name  >" browser used for samples, transforms and presets
class Selector : public juce::Component
{
public:
    explicit Selector (juce::Colour accent, bool showDropArrow = true);
    void setText (const juce::String& t) { text = t; repaint(); }
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

    std::function<void()> onPrev, onNext, onClick;
    juce::Rectangle<int> getNameArea() const { return nameArea; }

private:
    ArrowButton prev { true }, next { false };
    juce::String text;
    juce::Colour accent;
    bool dropArrow;
    juce::Rectangle<int> nameArea;
};

//==============================================================================
// Waveform with Start/End handles, playhead and drag & drop import
class WaveformView : public juce::Component, public juce::FileDragAndDropTarget, public juce::SettableTooltipClient
{
public:
    WaveformView (APVTS& state, int layer, juce::Colour accent);
    void setSample (SampleData::Ptr s) { sample = std::move (s); repaint(); }
    void setPlayhead (float p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }

    std::function<void (const juce::File&)> onFileDropped;

private:
    SampleData::Ptr sample;
    juce::Colour accent;
    float startV = 0.0f, endV = 1.0f, playhead = -1.0f;
    int dragging = 0;
    bool dragOver = false;
    std::unique_ptr<juce::ParameterAttachment> startAtt, endAtt;
    juce::Rectangle<float> waveArea() const { return getLocalBounds().toFloat().reduced (8.0f, 6.0f); }
};

//==============================================================================
// Trapezoid Attack / Release display with draggable corners
class EnvelopeView : public juce::Component, public juce::SettableTooltipClient
{
public:
    EnvelopeView (APVTS& state, int layer, juce::Colour accent);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Colour accent;
    float attack = 0.01f, release = 0.5f;
    int dragging = 0;
    float dragStartValue = 0.0f;
    std::unique_ptr<juce::ParameterAttachment> attAtt, relAtt;
    juce::RangedAudioParameter* attParam = nullptr;
    juce::RangedAudioParameter* relParam = nullptr;
    void geometry (juce::Point<float>& a, juce::Point<float>& b, juce::Point<float>& c, juce::Point<float>& d) const;
};

//==============================================================================
// Centre orb: Morph arc (top) + Blend arc (bottom) around an animated display
class MorphOrb : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit MorphOrb (APVTS& state);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void animate (float levelA, float levelB, float blendNow);

private:
    float blend = 0.5f, morph = 0.0f, liveBlend = 0.5f;
    float lvA = 0.0f, lvB = 0.0f;
    double phase = 0.0;
    int dragging = 0;  // 1 = morph, 2 = blend
    std::unique_ptr<juce::ParameterAttachment> blendAtt, morphAtt;
    juce::Point<float> centre() const;
    float radius() const;
    void setFromMouse (juce::Point<float> p);
};

//==============================================================================
class LevelMeter : public juce::Component
{
public:
    void setLevels (float l, float r);
    void paint (juce::Graphics&) override;
private:
    float lv[2] {};
};
} // namespace mvp::ui
