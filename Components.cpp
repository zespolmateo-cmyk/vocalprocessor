#include "Components.h"
#include "Parameters.h"

namespace mvp::ui
{
//==============================================================================
// Knob
//==============================================================================
Knob::Knob (APVTS& state, const juce::String& paramId, const juce::String& lbl, juce::Colour accent, bool bipolar)
    : label (lbl)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.getProperties().set ("bipolar", bipolar);
    slider.setMouseDragSensitivity (220);
    slider.addMouseListener (this, false);
    slider.onValueChange = [this] { repaint(); };
    addAndMakeVisible (slider);

    attachment = std::make_unique<APVTS::SliderAttachment> (state, paramId, slider);
    if (auto* p = state.getParameter (paramId))
    {
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        slider.setTooltip (p->getName (64));
    }
}

void Knob::resized()
{
    slider.setBounds (getLocalBounds().withTrimmedBottom (16));
}

void Knob::paint (juce::Graphics& g)
{
    const auto textArea = getLocalBounds().removeFromBottom (16);
    if (slider.isMouseOverOrDragging())
    {
        g.setFont (font (11.5f));
        g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));
        g.drawText (slider.getTextFromValue (slider.getValue()), textArea, juce::Justification::centred, false);
    }
    else
        drawEngraved (g, label, textArea, juce::Justification::centred, 11.0f);
}

//==============================================================================
// LedButton
//==============================================================================
LedButton::LedButton (const juce::String& buttonText, bool withLed) : juce::Button (buttonText), showLed (withLed) {}

void LedButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f, 1.0f);
    const bool on = getToggleState();

    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0.0f, 1.8f), 4.0f);

    juce::Colour top (0xFF4B4B53), bot (0xFF19191D);
    if (over) { top = top.brighter (0.15f); bot = bot.brighter (0.1f); }
    if (down) std::swap (top, bot);
    g.setGradientFill (juce::ColourGradient (top, r.getX(), r.getY(), bot, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawLine (r.getX() + 4.0f, r.getY() + 1.2f, r.getRight() - 4.0f, r.getY() + 1.2f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    auto textArea = r.toNearestInt();
    if (showLed)
    {
        const float d = juce::jmin (8.0f, r.getHeight() * 0.34f);
        const juce::Point<float> c (r.getX() + 10.0f, r.getCentreY());
        if (on)
        {
            g.setGradientFill (juce::ColourGradient (ledColour.withAlpha (0.55f), c.x, c.y,
                                                     ledColour.withAlpha (0.0f), c.x + d * 1.6f, c.y, true));
            g.fillEllipse (juce::Rectangle<float> (d * 3.2f, d * 3.2f).withCentre (c));
            g.setColour (ledColour);
            g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (c));
            g.setColour (juce::Colours::white.withAlpha (0.8f));
            g.fillEllipse (juce::Rectangle<float> (d * 0.35f, d * 0.35f).withCentre (c.translated (-d * 0.15f, -d * 0.15f)));
        }
        else
        {
            g.setColour (col::ledOff);
            g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (c));
            g.setColour (juce::Colours::black);
            g.drawEllipse (juce::Rectangle<float> (d, d).withCentre (c), 0.8f);
        }
        textArea = textArea.withTrimmedLeft (16);
    }

    g.setFont (font (fontSize));
    g.setColour (on ? col::cream : col::creamDim.withAlpha (0.85f));
    g.drawText (getButtonText(), textArea, juce::Justification::centred, false);
}

ParamToggle::ParamToggle (APVTS& state, const juce::String& paramId, const juce::String& buttonText, bool withLed)
    : LedButton (buttonText, withLed)
{
    setClickingTogglesState (true);
    attachment = std::make_unique<APVTS::ButtonAttachment> (state, paramId, *this);
    if (auto* p = state.getParameter (paramId)) setTooltip (p->getName (64));
}

//==============================================================================
// ChoiceButtons
//==============================================================================
ChoiceButtons::ChoiceButtons (APVTS& state, const juce::String& paramId, const juce::StringArray& labels)
{
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* b = buttons.add (new LedButton (labels[i]));
        b->onClick = [this, i] { if (attachment) attachment->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }
    attachment = std::make_unique<juce::ParameterAttachment> (*state.getParameter (paramId), [this] (float v)
    {
        const int idx = juce::roundToInt (v);
        for (int i = 0; i < buttons.size(); ++i)
            buttons[i]->setToggleState (i == idx, juce::dontSendNotification);
    });
    attachment->sendInitialUpdate();
}

void ChoiceButtons::resized()
{
    auto r = getLocalBounds();
    const int n = juce::jmax (1, buttons.size());
    const int gap = 5;
    const int w = (r.getWidth() - gap * (n - 1)) / n;
    for (auto* b : buttons)
    {
        b->setBounds (r.removeFromLeft (w));
        r.removeFromLeft (gap);
    }
}

//==============================================================================
// ArrowButton / Selector
//==============================================================================
void ArrowButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    drawGlass (g, r, 4.0f);
    const auto c = r.getCentre().translated (0.0f, down ? 1.0f : 0.0f);
    const float s = juce::jmin (r.getWidth(), r.getHeight()) * 0.22f;
    juce::Path tri;
    if (left) tri.addTriangle (c.x + s * 0.7f, c.y - s, c.x + s * 0.7f, c.y + s, c.x - s * 0.8f, c.y);
    else      tri.addTriangle (c.x - s * 0.7f, c.y - s, c.x - s * 0.7f, c.y + s, c.x + s * 0.8f, c.y);
    g.setColour (over ? col::accentA : col::cream);
    g.fillPath (tri);
}

Selector::Selector (juce::Colour a, bool showDropArrow) : accent (a), dropArrow (showDropArrow)
{
    addAndMakeVisible (prev);
    addAndMakeVisible (next);
    prev.onClick = [this] { if (onPrev) onPrev(); };
    next.onClick = [this] { if (onNext) onNext(); };
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void Selector::resized()
{
    auto r = getLocalBounds();
    const int bw = juce::jmin (26, r.getHeight());
    prev.setBounds (r.removeFromLeft (bw));
    next.setBounds (r.removeFromRight (bw));
    nameArea = r.reduced (4, 0);
}

void Selector::paint (juce::Graphics& g)
{
    drawGlass (g, nameArea.toFloat().reduced (0.0f, 1.0f), 4.0f);
    auto ta = nameArea.reduced (8, 0);
    if (dropArrow)
    {
        const auto ar = ta.removeFromRight (12).toFloat();
        juce::Path tri;
        const auto c = ar.getCentre();
        tri.addTriangle (c.x - 4.0f, c.y - 2.0f, c.x + 4.0f, c.y - 2.0f, c.x, c.y + 3.0f);
        g.setColour (accent.withAlpha (0.8f));
        g.fillPath (tri);
    }
    g.setFont (font (juce::jmin (14.0f, (float) getHeight() * 0.5f)));
    g.setColour (col::cream);
    g.drawFittedText (text, ta, juce::Justification::centred, 1, 0.8f);
}

void Selector::mouseUp (const juce::MouseEvent& e)
{
    if (nameArea.contains (e.getPosition()) && onClick) onClick();
}

//==============================================================================
// WaveformView
//==============================================================================
WaveformView::WaveformView (APVTS& state, int layer, juce::Colour a) : accent (a)
{
    startAtt = std::make_unique<juce::ParameterAttachment> (*state.getParameter (lid (layer, "start")),
                                                            [this] (float v) { startV = v; repaint(); });
    endAtt = std::make_unique<juce::ParameterAttachment> (*state.getParameter (lid (layer, "end")),
                                                          [this] (float v) { endV = v; repaint(); });
    startAtt->sendInitialUpdate();
    endAtt->sendInitialUpdate();
    setTooltip ("Drag the handles to set Start / End. Drop WAV, AIFF, MP3, FLAC or OGG here.");
}

void WaveformView::setPlayhead (float p)
{
    if (std::abs (p - playhead) > 0.0005f)
    {
        playhead = p;
        repaint();
    }
}

void WaveformView::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    drawGlass (g, b, 5.0f);
    const auto wa = waveArea();

    g.setColour (col::cream.withAlpha (0.05f));
    for (int i = 1; i < 8; ++i)
    {
        const float x = wa.getX() + wa.getWidth() * (float) i / 8.0f;
        g.drawVerticalLine ((int) x, wa.getY(), wa.getBottom());
    }
    g.drawHorizontalLine ((int) wa.getCentreY(), wa.getX(), wa.getRight());

    if (sample != nullptr && ! sample->peaks.empty())
    {
        const auto& pk = sample->peaks;
        const int bins = (int) pk.size();
        const float cy = wa.getCentreY(), hh = wa.getHeight() * 0.47f;
        g.setGradientFill (juce::ColourGradient (accent.brighter (0.4f), 0, wa.getY(), accent.darker (0.6f), 0, wa.getBottom(), false));
        for (int x = 0; x < (int) wa.getWidth(); ++x)
        {
            const int b0 = (int) ((float) x / wa.getWidth() * (float) bins);
            const int b1 = juce::jmax (b0 + 1, (int) ((float) (x + 1) / wa.getWidth() * (float) bins));
            float p = 0.0f;
            for (int k = b0; k < juce::jmin (b1, bins); ++k) p = juce::jmax (p, pk[(size_t) k]);
            const float hgt = juce::jmax (0.6f, p * hh);
            g.fillRect (wa.getX() + (float) x, cy - hgt, 1.0f, hgt * 2.0f);
        }
    }
    else
    {
        g.setFont (font (12.0f, false));
        g.setColour (col::creamDim.withAlpha (0.6f));
        g.drawText ("Drop an audio file here", wa, juce::Justification::centred, false);
    }

    const float xs = wa.getX() + startV * wa.getWidth();
    const float xe = wa.getX() + endV * wa.getWidth();
    g.setColour (juce::Colours::black.withAlpha (0.58f));
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (wa.getX(), wa.getY(), juce::jmax (wa.getX(), xs), wa.getBottom()));
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (wa.getRight(), xe), wa.getY(), wa.getRight(), wa.getBottom()));

    for (int h = 0; h < 2; ++h)
    {
        const float x = h == 0 ? xs : xe;
        g.setColour (col::cream);
        g.drawLine (x, wa.getY(), x, wa.getBottom(), 1.5f);
        juce::Path grip;
        const float s = 7.0f;
        if (h == 0) grip.addTriangle (x, wa.getY(), x + s, wa.getY(), x, wa.getY() + s);
        else        grip.addTriangle (x, wa.getY(), x - s, wa.getY(), x, wa.getY() + s);
        g.fillPath (grip);
    }

    if (playhead >= 0.0f)
    {
        const float x = wa.getX() + juce::jlimit (0.0f, 1.0f, playhead) * wa.getWidth();
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.drawLine (x, wa.getY(), x, wa.getBottom(), 1.2f);
    }

    if (sample != nullptr)
    {
        g.setFont (font (10.0f, false));
        g.setColour (col::creamDim.withAlpha (0.55f));
        const double secs = sample->length() / sample->sampleRate;
        g.drawText (juce::String (secs, 2) + " s", b.reduced (10.0f, 6.0f).toNearestInt(), juce::Justification::bottomRight, false);
    }

    if (dragOver)
    {
        g.setColour (accent.withAlpha (0.22f));
        g.fillRoundedRectangle (b, 5.0f);
        g.setColour (col::cream);
        g.setFont (font (13.0f));
        g.drawText ("Drop to load", b, juce::Justification::centred, false);
    }
}

void WaveformView::mouseDown (const juce::MouseEvent& e)
{
    const auto wa = waveArea();
    const float x = e.position.x;
    const float xs = wa.getX() + startV * wa.getWidth();
    const float xe = wa.getX() + endV * wa.getWidth();
    dragging = std::abs (x - xs) <= std::abs (x - xe) ? 1 : 2;
    if (x < xs) dragging = 1;
    if (x > xe) dragging = 2;
    (dragging == 1 ? startAtt : endAtt)->beginGesture();
    mouseDrag (e);
}

void WaveformView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging == 0) return;
    const auto wa = waveArea();
    float v = juce::jlimit (0.0f, 1.0f, (e.position.x - wa.getX()) / wa.getWidth());
    if (dragging == 1)
    {
        v = juce::jmin (v, endV - 0.005f);
        startV = v;
        startAtt->setValueAsPartOfGesture (v);
    }
    else
    {
        v = juce::jmax (v, startV + 0.005f);
        endV = v;
        endAtt->setValueAsPartOfGesture (v);
    }
    repaint();
}

void WaveformView::mouseUp (const juce::MouseEvent&)
{
    if (dragging == 1) startAtt->endGesture();
    if (dragging == 2) endAtt->endGesture();
    dragging = 0;
}

void WaveformView::mouseMove (const juce::MouseEvent& e)
{
    const auto wa = waveArea();
    const float xs = wa.getX() + startV * wa.getWidth();
    const float xe = wa.getX() + endV * wa.getWidth();
    const bool near = std::abs (e.position.x - xs) < 8.0f || std::abs (e.position.x - xe) < 8.0f;
    setMouseCursor (near ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
}

bool WaveformView::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;mp3;flac;ogg")) return true;
    return false;
}

void WaveformView::filesDropped (const juce::StringArray& files, int, int)
{
    dragOver = false;
    repaint();
    for (const auto& f : files)
    {
        const juce::File file (f);
        if (file.hasFileExtension ("wav;aif;aiff;mp3;flac;ogg"))
        {
            if (onFileDropped) onFileDropped (file);
            return;
        }
    }
}

//==============================================================================
// EnvelopeView
//==============================================================================
EnvelopeView::EnvelopeView (APVTS& state, int layer, juce::Colour a) : accent (a)
{
    attParam = state.getParameter (lid (layer, "attack"));
    relParam = state.getParameter (lid (layer, "release"));
    attAtt = std::make_unique<juce::ParameterAttachment> (*attParam, [this] (float v) { attack = v; repaint(); });
    relAtt = std::make_unique<juce::ParameterAttachment> (*relParam, [this] (float v) { release = v; repaint(); });
    attAtt->sendInitialUpdate();
    relAtt->sendInitialUpdate();
    setTooltip ("Drag A / R to change Attack and Release");
}

void EnvelopeView::geometry (juce::Point<float>& a, juce::Point<float>& b, juce::Point<float>& c, juce::Point<float>& d) const
{
    const auto r = getLocalBounds().toFloat().reduced (12.0f, 9.0f).withTrimmedBottom (13.0f);
    const float maxSeg = r.getWidth() * 0.40f;
    const float aw = 3.0f + maxSeg * std::sqrt (juce::jlimit (0.0f, 1.0f, attack / 2.0f));
    const float rw = 3.0f + maxSeg * std::sqrt (juce::jlimit (0.0f, 1.0f, (release - 0.04f) / 4.96f));
    a = { r.getX(), r.getBottom() };
    b = { r.getX() + aw, r.getY() + 3.0f };
    c = { r.getRight() - rw, r.getY() + 3.0f };
    d = { r.getRight(), r.getBottom() };
}

void EnvelopeView::paint (juce::Graphics& g)
{
    drawGlass (g, getLocalBounds().toFloat(), 5.0f);
    juce::Point<float> a, b, c, d;
    geometry (a, b, c, d);

    juce::Path p;
    p.startNewSubPath (a);
    p.lineTo (b);
    p.lineTo (c);
    p.lineTo (d);
    juce::Path fill (p);
    fill.closeSubPath();
    g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.35f), 0, b.y, accent.withAlpha (0.05f), 0, a.y, false));
    g.fillPath (fill);
    g.setColour (accent);
    g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const auto handle = [&] (juce::Point<float> pt, const char* t)
    {
        const auto rr = juce::Rectangle<float> (14.0f, 14.0f).withCentre (pt);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse (rr.translated (0.5f, 1.0f));
        g.setColour (accent);
        g.fillEllipse (rr);
        g.setColour (juce::Colours::black);
        g.setFont (font (9.5f));
        g.drawText (t, rr, juce::Justification::centred, false);
    };
    handle (b, "A");
    handle (c, "R");

    g.setFont (font (10.0f, false));
    g.setColour (col::creamDim.withAlpha (0.75f));
    const auto r = getLocalBounds().reduced (10, 3);
    g.drawText ("A " + attParam->getCurrentValueAsText(), r, juce::Justification::bottomLeft, false);
    g.drawText ("R " + relParam->getCurrentValueAsText(), r, juce::Justification::bottomRight, false);
}

void EnvelopeView::mouseDown (const juce::MouseEvent& e)
{
    juce::Point<float> a, b, c, d;
    geometry (a, b, c, d);
    dragging = e.position.getDistanceFrom (b) <= e.position.getDistanceFrom (c) ? 1 : 2;
    auto* p = dragging == 1 ? attParam : relParam;
    dragStartValue = p->getValue();
    (dragging == 1 ? attAtt : relAtt)->beginGesture();
}

void EnvelopeView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging == 0) return;
    const float span = (float) getWidth() * 0.40f;
    float delta = (float) e.getDistanceFromDragStartX() / span;
    if (dragging == 2) delta = -delta;
    auto* p = dragging == 1 ? attParam : relParam;
    const float norm = juce::jlimit (0.0f, 1.0f, dragStartValue + delta);
    (dragging == 1 ? attAtt : relAtt)->setValueAsPartOfGesture (p->convertFrom0to1 (norm));
}

void EnvelopeView::mouseUp (const juce::MouseEvent&)
{
    if (dragging == 1) attAtt->endGesture();
    if (dragging == 2) relAtt->endGesture();
    dragging = 0;
}

//==============================================================================
// MorphOrb
//==============================================================================
namespace
{
constexpr float morphA0 = -1.05f, morphA1 = 1.05f;                          // top arc
constexpr float blendLeft = juce::MathConstants<float>::pi + 1.05f;          // bottom arc, A side
constexpr float blendRight = juce::MathConstants<float>::pi - 1.05f;         // bottom arc, B side
} // namespace

MorphOrb::MorphOrb (APVTS& state)
{
    blendAtt = std::make_unique<juce::ParameterAttachment> (*state.getParameter ("blend"), [this] (float v) { blend = v; repaint(); });
    morphAtt = std::make_unique<juce::ParameterAttachment> (*state.getParameter ("morph"), [this] (float v) { morph = v; repaint(); });
    blendAtt->sendInitialUpdate();
    morphAtt->sendInitialUpdate();
    setTooltip ("Top arc: MORPH (spectral cross-breeding).  Bottom arc: BLEND (A <-> B).  Double-click resets.");
}

juce::Point<float> MorphOrb::centre() const { return getLocalBounds().toFloat().getCentre(); }

float MorphOrb::radius() const
{
    return juce::jmin ((float) getWidth(), (float) getHeight() - 44.0f) * 0.5f - 2.0f;
}

void MorphOrb::animate (float levelA, float levelB, float blendNow)
{
    lvA = lvA * 0.8f + 0.2f * juce::jmin (1.0f, levelA * 2.5f);
    lvB = lvB * 0.8f + 0.2f * juce::jmin (1.0f, levelB * 2.5f);
    liveBlend = blendNow;
    phase += 0.045;
    repaint();
}

void MorphOrb::paint (juce::Graphics& g)
{
    const auto c = centre();
    const float R = radius();
    const float rArc = R - 11.0f;
    const float rOrb = R - 25.0f;
    using MC = juce::MathConstants<float>;

    // shadow + outer groove
    for (int i = 8; i > 0; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.05f));
        g.fillEllipse (juce::Rectangle<float> ((R + (float) i) * 2, (R + (float) i) * 2).withCentre (c.translated (1.0f, 3.0f)));
    }
    juce::ColourGradient ring (juce::Colour (0xFFE9EAED), c.x - R * 0.5f, c.y - R, juce::Colour (0xFF55585F), c.x + R * 0.5f, c.y + R, false);
    g.setGradientFill (ring);
    g.fillEllipse (juce::Rectangle<float> (R * 2, R * 2).withCentre (c));
    g.setColour (juce::Colour (0xFF110405));
    g.fillEllipse (juce::Rectangle<float> ((R - 3) * 2, (R - 3) * 2).withCentre (c));

    // arc tracks
    const auto stroke = juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path mt, bt;
    mt.addCentredArc (c.x, c.y, rArc, rArc, 0.0f, morphA0, morphA1, true);
    bt.addCentredArc (c.x, c.y, rArc, rArc, 0.0f, blendRight, blendLeft, true);
    g.setColour (juce::Colour (0xFF2E0609));
    g.strokePath (mt, stroke);
    g.strokePath (bt, stroke);

    // morph value
    const float am = morphA0 + morph * (morphA1 - morphA0);
    if (morph > 0.002f)
    {
        juce::Path mv;
        mv.addCentredArc (c.x, c.y, rArc, rArc, 0.0f, morphA0, am, true);
        g.setColour (col::accentC.withAlpha (0.25f));
        g.strokePath (mv, juce::PathStrokeType (13.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (col::accentC);
        g.strokePath (mv, stroke);
    }

    // blend value (from A side)
    const float ab = blendLeft - blend * (blendLeft - blendRight);
    {
        juce::Path bv;
        bv.addCentredArc (c.x, c.y, rArc, rArc, 0.0f, ab, blendLeft, true);
        g.setGradientFill (juce::ColourGradient (col::accentA, c.x - R, c.y, col::accentB, c.x + R, c.y, false));
        g.strokePath (bv, stroke);
    }

    const auto ball = [&] (float angle, juce::Colour colour)
    {
        const auto p = c.getPointOnCircumference (rArc, angle);
        const auto rr = juce::Rectangle<float> (16.0f, 16.0f).withCentre (p);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse (rr.translated (0.8f, 1.8f));
        g.setGradientFill (juce::ColourGradient (juce::Colours::white, p.x - 3, p.y - 4, colour.darker (0.5f), p.x + 5, p.y + 7, true));
        g.fillEllipse (rr);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawEllipse (rr, 0.8f);
    };
    ball (am, col::accentC);
    ball (ab, col::accentA.interpolatedWith (col::accentB, blend));

    // inner orb: silver rim + glass
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xFFF5F5F7), c.x, c.y - rOrb, juce::Colour (0xFF4C4F56), c.x, c.y + rOrb, false));
    g.fillEllipse (juce::Rectangle<float> ((rOrb + 3) * 2, (rOrb + 3) * 2).withCentre (c));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xFF4A0C12), c.x, c.y - rOrb * 0.2f, juce::Colour (0xFF070203), c.x, c.y + rOrb, true));
    g.fillEllipse (juce::Rectangle<float> (rOrb * 2, rOrb * 2).withCentre (c));

    // animated rings
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip;
        clip.addEllipse (juce::Rectangle<float> (rOrb * 2, rOrb * 2).withCentre (c));
        g.reduceClipRegion (clip);

        const auto drawRing = [&] (juce::Colour colour, float base, float amp, int lobes, double ph, float alpha, juce::Point<float> off)
        {
            if (alpha < 0.02f) return;
            juce::Path p;
            for (int i = 0; i <= 120; ++i)
            {
                const float t = (float) i / 120.0f * MC::twoPi;
                const float r = base + amp * (float) std::sin (lobes * t + ph) + amp * 0.4f * (float) std::sin ((lobes + 2) * t - ph * 1.3);
                const auto pt = c + off + juce::Point<float> (std::sin (t) * r, -std::cos (t) * r);
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            p.closeSubPath();
            g.setColour (colour.withAlpha (alpha * 0.10f));
            g.fillPath (p);
            g.setColour (colour.withAlpha (alpha * 0.55f));
            g.strokePath (p, juce::PathStrokeType (2.5f));
            g.setColour (colour.withAlpha (alpha));
            g.strokePath (p, juce::PathStrokeType (1.0f));
        };

        const float shift = rOrb * 0.22f;
        const float aA = 0.35f + 0.65f * (1.0f - liveBlend);
        const float aB = 0.35f + 0.65f * liveBlend;
        drawRing (col::accentA, rOrb * (0.42f + 0.18f * lvA), rOrb * (0.03f + 0.10f * lvA), 3, phase, aA,
                  { -shift * (1.0f - morph) * (1.0f - liveBlend), 0.0f });
        drawRing (col::accentB, rOrb * (0.42f + 0.18f * lvB), rOrb * (0.03f + 0.10f * lvB), 4, -phase * 1.2, aB,
                  { shift * (1.0f - morph) * liveBlend, 0.0f });
        drawRing (col::accentC, rOrb * (0.30f + 0.12f * (lvA + lvB) * 0.5f), rOrb * (0.02f + 0.12f * morph), 5 + (int) (morph * 4),
                  phase * 0.7, morph, { 0.0f, 0.0f });
    }

    // faint M emblem
    {
        const float s = rOrb * 0.55f;
        const auto in = juce::Rectangle<float> (s, s * 0.8f).withCentre (c);
        juce::Path m;
        m.startNewSubPath (in.getX(), in.getBottom());
        m.lineTo (in.getX(), in.getY());
        m.lineTo (in.getCentreX(), in.getY() + in.getHeight() * 0.58f);
        m.lineTo (in.getRight(), in.getY());
        m.lineTo (in.getRight(), in.getBottom());
        g.setColour (col::cream.withAlpha (0.07f));
        g.strokePath (m, juce::PathStrokeType (s * 0.12f, juce::PathStrokeType::mitered, juce::PathStrokeType::square));
    }

    // glass reflection
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.14f), c.x, c.y - rOrb, juce::Colours::transparentWhite, c.x, c.y, false));
    g.fillEllipse (juce::Rectangle<float> (rOrb * 1.5f, rOrb * 0.9f).withCentre (c.translated (0.0f, -rOrb * 0.45f)));

    // labels
    const auto top = juce::Rectangle<float> (0, 0, (float) getWidth(), 20.0f).toNearestInt();
    drawEngraved (g, "MORPH  " + juce::String (juce::roundToInt (morph * 100.0f)) + "%", top, juce::Justification::centred, 12.0f);
    auto bottom = juce::Rectangle<int> (0, getHeight() - 20, getWidth(), 20);
    drawEngraved (g, "BLEND  " + juce::String (juce::roundToInt (blend * 100.0f)) + "%", bottom, juce::Justification::centred, 12.0f);
    drawEngraved (g, "A", bottom.withWidth (getWidth() / 2 - 50).withX ((int) (c.x - R)), juce::Justification::centredLeft, 13.0f, col::accentA);
    drawEngraved (g, "B", bottom.withX ((int) (c.x + 50)).withRight ((int) (c.x + R)), juce::Justification::centredRight, 13.0f, col::accentB);
}

void MorphOrb::setFromMouse (juce::Point<float> p)
{
    const auto c = centre();
    float a = std::atan2 (p.x - c.x, -(p.y - c.y));   // 0 = 12 o'clock, clockwise
    if (dragging == 1)
    {
        const float v = juce::jlimit (0.0f, 1.0f, (a - morphA0) / (morphA1 - morphA0));
        morph = v;
        morphAtt->setValueAsPartOfGesture (v);
    }
    else if (dragging == 2)
    {
        if (a < 0.0f) a += juce::MathConstants<float>::twoPi;
        const float v = juce::jlimit (0.0f, 1.0f, (blendLeft - a) / (blendLeft - blendRight));
        blend = v;
        blendAtt->setValueAsPartOfGesture (v);
    }
    repaint();
}

void MorphOrb::mouseDown (const juce::MouseEvent& e)
{
    dragging = e.position.y < centre().y ? 1 : 2;
    (dragging == 1 ? morphAtt : blendAtt)->beginGesture();
    setFromMouse (e.position);
}

void MorphOrb::mouseDrag (const juce::MouseEvent& e) { setFromMouse (e.position); }

void MorphOrb::mouseUp (const juce::MouseEvent&)
{
    if (dragging == 1) morphAtt->endGesture();
    if (dragging == 2) blendAtt->endGesture();
    dragging = 0;
}

void MorphOrb::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.position.y < centre().y) morphAtt->setValueAsCompleteGesture (0.0f);
    else                           blendAtt->setValueAsCompleteGesture (0.5f);
}

//==============================================================================
// LevelMeter
//==============================================================================
void LevelMeter::setLevels (float l, float r)
{
    lv[0] = juce::jmax (l, lv[0] * 0.85f);
    lv[1] = juce::jmax (r, lv[1] * 0.85f);
    repaint();
}

void LevelMeter::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    drawGlass (g, b, 3.0f);
    const auto inner = b.reduced (4.0f, 3.0f);
    const float h = (inner.getHeight() - 2.0f) * 0.5f;
    const int segs = 30;
    const float sw = inner.getWidth() / (float) segs;
    for (int ch = 0; ch < 2; ++ch)
    {
        const float y = inner.getY() + (float) ch * (h + 2.0f);
        const float db = juce::Decibels::gainToDecibels (lv[ch], -60.0f);
        const float frac = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 63.0f);
        for (int s = 0; s < segs; ++s)
        {
            const float t = (float) s / (float) segs;
            const juce::Colour c = t < 0.7f ? col::ledOn : (t < 0.9f ? juce::Colour (0xFFFFD34A) : juce::Colour (0xFFFF4A3A));
            g.setColour (t < frac ? c : c.withAlpha (0.10f));
            g.fillRect (inner.getX() + (float) s * sw + 0.5f, y, sw - 1.5f, h);
        }
    }
}
} // namespace mvp::ui
