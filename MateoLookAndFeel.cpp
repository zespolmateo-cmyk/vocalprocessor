#include "MateoLookAndFeel.h"

namespace mvp::ui
{
juce::Font font (float height, bool bold)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}

void drawEngraved (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> area,
                   juce::Justification just, float height, juce::Colour colour)
{
    g.setFont (font (height));
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawText (text, area.translated (0, -1), just, false);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawText (text, area.translated (0, 1), just, false);
    g.setColour (colour);
    g.drawText (text, area, just, false);
}

void drawGlass (juce::Graphics& g, juce::Rectangle<float> r, float corner)
{
    // outer bevel
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (r.translated (0, 1.0f), corner, 1.0f);

    juce::ColourGradient grad (juce::Colour (0xFF1B090B), r.getX(), r.getY(), juce::Colour (0xFF0A0304), r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, corner);

    // inner shadow at the top
    juce::ColourGradient sh (juce::Colours::black.withAlpha (0.6f), r.getX(), r.getY(),
                             juce::Colours::transparentBlack, r.getX(), r.getY() + juce::jmin (10.0f, r.getHeight() * 0.3f), false);
    g.setGradientFill (sh);
    g.fillRoundedRectangle (r, corner);

    // faint reflection
    g.setColour (juce::Colours::white.withAlpha (0.035f));
    g.fillRoundedRectangle (r.reduced (2.0f).withHeight (r.getHeight() * 0.35f), corner);

    g.setColour (col::glassEdge);
    g.drawRoundedRectangle (r, corner, 1.2f);
}

void drawRecess (juce::Graphics& g, juce::Rectangle<float> r, float corner)
{
    juce::ColourGradient grad (col::recessTop, r.getX(), r.getY(), col::recessBot, r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, corner);

    // inner shadows
    for (int i = 0; i < 6; ++i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.10f - i * 0.015f));
        g.drawRoundedRectangle (r.reduced ((float) i), corner, 1.0f);
    }
    // lower highlight edge
    g.setColour (juce::Colour (0xFFE0434D).withAlpha (0.35f));
    g.drawLine (r.getX() + corner, r.getBottom() + 0.5f, r.getRight() - corner, r.getBottom() + 0.5f, 1.0f);
}

void drawScrew (juce::Graphics& g, juce::Point<float> c, float rad, float slotAngle)
{
    auto rr = juce::Rectangle<float> (rad * 2, rad * 2).withCentre (c);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (rr.translated (0.8f, 1.5f));
    juce::ColourGradient grad (juce::Colour (0xFFF4F4F6), c.x - rad * 0.5f, c.y - rad * 0.6f,
                               juce::Colour (0xFF5A5D64), c.x + rad * 0.6f, c.y + rad, true);
    g.setGradientFill (grad);
    g.fillEllipse (rr);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (rr, 0.8f);
    const auto d = juce::Point<float> (std::cos (slotAngle), std::sin (slotAngle)) * (rad * 0.75f);
    g.setColour (juce::Colour (0xFF2A2B2F));
    g.drawLine ({ c - d, c + d }, rad * 0.28f);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawLine ({ c - d + juce::Point<float> (0, rad * 0.16f), c + d + juce::Point<float> (0, rad * 0.16f) }, 0.6f);
}

void drawLogoBadge (juce::Graphics& g, juce::Rectangle<float> b)
{
    const float corner = b.getWidth() * 0.18f;
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (b.translated (1.0f, 2.5f), corner);

    juce::ColourGradient metal (juce::Colour (0xFFFAFAFB), b.getX(), b.getY(), juce::Colour (0xFF8B8E96), b.getRight(), b.getBottom(), false);
    metal.addColour (0.5, juce::Colour (0xFFCFD2D8));
    g.setGradientFill (metal);
    g.fillRoundedRectangle (b, corner);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (b, corner, 1.2f);
    g.setColour (juce::Colours::white.withAlpha (0.7f));
    g.drawRoundedRectangle (b.reduced (1.5f), corner - 1.0f, 0.8f);

    // the "M"
    const auto in = b.reduced (b.getWidth() * 0.16f);
    juce::Path m;
    m.startNewSubPath (in.getX(), in.getBottom());
    m.lineTo (in.getX(), in.getY());
    m.lineTo (in.getCentreX(), in.getY() + in.getHeight() * 0.58f);
    m.lineTo (in.getRight(), in.getY());
    m.lineTo (in.getRight(), in.getBottom());
    const float sw = b.getWidth() * 0.13f;
    juce::PathStrokeType st (sw, juce::PathStrokeType::mitered, juce::PathStrokeType::square);
    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.strokePath (m, st, juce::AffineTransform::translation (0.0f, 1.0f));
    juce::ColourGradient red (juce::Colour (0xFFD81E2A), in.getX(), in.getY(), juce::Colour (0xFF7A0A12), in.getX(), in.getBottom(), false);
    g.setGradientFill (red);
    g.strokePath (m, st);
}

//==============================================================================
namespace
{
inline float hash2 (int x, int y, int seed)
{
    juce::uint32 h = (juce::uint32) x * 374761393u + (juce::uint32) y * 668265263u + (juce::uint32) seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (float) (h & 0xffffffu) / 16777215.0f;
}

float valueNoise (float x, float y, int seed)
{
    const int xi = (int) std::floor (x), yi = (int) std::floor (y);
    const float fx = x - (float) xi, fy = y - (float) yi;
    const float ux = fx * fx * (3.0f - 2.0f * fx), uy = fy * fy * (3.0f - 2.0f * fy);
    const float a = hash2 (xi, yi, seed), b = hash2 (xi + 1, yi, seed);
    const float c = hash2 (xi, yi + 1, seed), d = hash2 (xi + 1, yi + 1, seed);
    return juce::jmap (uy, juce::jmap (ux, a, b), juce::jmap (ux, c, d));
}

float fbm (float x, float y, int seed)
{
    return 0.533f * valueNoise (x, y, seed) + 0.267f * valueNoise (x * 2.1f, y * 2.1f, seed + 1)
         + 0.133f * valueNoise (x * 4.3f, y * 4.3f, seed + 2) + 0.067f * valueNoise (x * 8.7f, y * 8.7f, seed + 3);
}
} // namespace

juce::Image makeWoodImage (int w, int h, bool vertical, int seed)
{
    juce::Image img (juce::Image::RGB, juce::jmax (1, w), juce::jmax (1, h), false);
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
    const juce::Colour dark (0xFF3A2213), mid (0xFF6B3F23), light (0xFFA06A3B);

    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            const float u = (float) (vertical ? x : y) + (float) seed * 37.0f;   // across the grain
            const float v = (float) (vertical ? y : x);                          // along the grain
            const float n = fbm (u * 0.018f, v * 0.0022f, seed);
            const float ring = std::sin (u * 0.23f + n * 15.0f);
            float t = 0.5f + 0.5f * ring;
            t = t * t * (3.0f - 2.0f * t);
            const float fine = (valueNoise (u * 0.9f, v * 0.025f, seed + 7) - 0.5f) * 0.22f;
            const float blotch = (fbm (u * 0.04f, v * 0.008f, seed + 3) - 0.5f) * 0.3f;
            const float shade = juce::jlimit (0.0f, 1.0f, 0.32f + 0.42f * t + fine + blotch);
            const auto c = shade < 0.5f ? dark.interpolatedWith (mid, shade * 2.0f)
                                        : mid.interpolatedWith (light, (shade - 0.5f) * 2.0f);
            bd.setPixelColour (x, y, c);
        }
    return img;
}

//==============================================================================
MateoLookAndFeel::MateoLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xFF1A0A0C));
    setColour (juce::PopupMenu::textColourId, col::cream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xFF8A1018));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::PopupMenu::headerTextColourId, col::accentA);
    setColour (juce::ComboBox::textColourId, col::cream);
    setColour (juce::ComboBox::arrowColourId, col::accentC);
    setColour (juce::TextButton::textColourOffId, col::cream);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::TextEditor::textColourId, col::cream);
    setColour (juce::TextEditor::highlightColourId, juce::Colour (0xFF8A1018));
    setColour (juce::CaretComponent::caretColourId, col::accentA);
    setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ScrollBar::thumbColourId, col::cream.withAlpha (0.35f));
    setColour (juce::Label::textColourId, col::cream);
    setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xFF2A0B0E));
    setColour (juce::AlertWindow::textColourId, col::cream);
}

void MateoLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1,
                                         juce::Slider& s)
{
    const auto area = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (1.0f);
    const float size = juce::jmin (area.getWidth(), area.getHeight());
    const auto c = area.getCentre();
    const float rOuter = size * 0.5f;
    const float rArc = rOuter * 0.80f;
    const float arcW = juce::jmax (2.0f, rOuter * 0.075f);
    const float rKnob = rOuter * 0.68f;
    const float angle = a0 + pos * (a1 - a0);
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    const bool bipolar = (bool) s.getProperties().getWithDefault ("bipolar", false);
    const bool enabled = s.isEnabled();

    // scale ticks
    for (int i = 0; i <= 10; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 10.0f;
        const float r0 = rOuter * (i % 5 == 0 ? 0.88f : 0.91f), r1 = rOuter * 0.99f;
        g.setColour (col::cream.withAlpha (i % 5 == 0 ? 0.75f : 0.45f));
        g.drawLine ({ c.getPointOnCircumference (r0, a), c.getPointOnCircumference (r1, a) }, i % 5 == 0 ? 1.5f : 1.0f);
    }

    // arc track + value arc
    juce::Path track;
    track.addCentredArc (c.x, c.y, rArc, rArc, 0.0f, a0, a1, true);
    g.setColour (juce::Colour (0xFF240205));
    g.strokePath (track, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float from = bipolar ? (a0 + a1) * 0.5f : a0;
    if (std::abs (angle - from) > 0.01f)
    {
        juce::Path val;
        val.addCentredArc (c.x, c.y, rArc, rArc, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
        g.setColour (accent.withAlpha (enabled ? 0.22f : 0.08f));
        g.strokePath (val, juce::PathStrokeType (arcW * 2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (enabled ? accent : accent.withAlpha (0.35f));
        g.strokePath (val, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // drop shadow
    for (int i = 7; i > 0; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.055f));
        g.fillEllipse (juce::Rectangle<float> (rKnob * 2 + (float) i * 1.6f, rKnob * 2 + (float) i * 1.6f)
                           .withCentre (c.translated (1.2f, 3.0f)));
    }

    // black knurled skirt
    const auto skirt = juce::Rectangle<float> (rKnob * 2, rKnob * 2).withCentre (c);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xFF44444B), c.x, c.y - rKnob,
                                             juce::Colour (0xFF09090B), c.x, c.y + rKnob, false));
    g.fillEllipse (skirt);
    g.setColour (juce::Colours::white.withAlpha (0.09f));
    for (int i = 0; i < 44; ++i)
    {
        const float a = (float) i * juce::MathConstants<float>::twoPi / 44.0f + angle;
        g.drawLine ({ c.getPointOnCircumference (rKnob * 0.84f, a), c.getPointOnCircumference (rKnob * 0.98f, a) }, 1.0f);
    }
    g.setColour (juce::Colours::black);
    g.drawEllipse (skirt, 1.0f);

    // silver cap
    const float rCap = rKnob * 0.76f;
    const auto cap = juce::Rectangle<float> (rCap * 2, rCap * 2).withCentre (c);
    juce::ColourGradient body (juce::Colour (0xFFFFFFFF), c.x - rCap * 0.45f, c.y - rCap * 0.75f,
                               juce::Colour (0xFF62656D), c.x + rCap * 0.55f, c.y + rCap * 1.05f, true);
    body.addColour (0.42, juce::Colour (0xFFD3D6DC));
    body.addColour (0.75, juce::Colour (0xFF9A9DA5));
    g.setGradientFill (body);
    g.fillEllipse (cap);

    // brushed concentric rings
    for (float r = rCap * 0.12f; r < rCap - 1.0f; r += 1.7f)
    {
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.drawEllipse (juce::Rectangle<float> (r * 2, r * 2).withCentre (c), 0.6f);
    }
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (cap, 1.0f);

    juce::Path hl;
    hl.addCentredArc (c.x, c.y, rCap - 1.4f, rCap - 1.4f, 0.0f, -2.4f, -0.4f, true);
    g.setColour (juce::Colours::white.withAlpha (0.75f));
    g.strokePath (hl, juce::PathStrokeType (1.1f));

    // pointer
    const auto p0 = c.getPointOnCircumference (rCap * 0.20f, angle);
    const auto p1 = c.getPointOnCircumference (rCap * 0.90f, angle);
    g.setColour (juce::Colour (0xFF16161A));
    g.drawLine ({ p0, p1 }, juce::jmax (2.0f, rCap * 0.14f));
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawLine ({ p0.translated (0.6f, 0.6f), p1.translated (0.6f, 0.6f) }, 0.7f);

    // accent dot on the skirt
    const auto pd = c.getPointOnCircumference (rKnob * 0.91f, angle);
    g.setColour (enabled ? accent : accent.withAlpha (0.4f));
    g.fillEllipse (juce::Rectangle<float> (rKnob * 0.13f, rKnob * 0.13f).withCentre (pd));
}

void MateoLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f, 1.0f);
    drawGlass (g, r, 4.0f);
    const float ax = (float) w - 13.0f, ay = (float) h * 0.5f;
    juce::Path tri;
    tri.addTriangle (ax - 4.5f, ay - 2.5f, ax + 4.5f, ay - 2.5f, ax, ay + 3.0f);
    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.fillPath (tri);
}

juce::Font MateoLookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    return font (juce::jmin (13.0f, (float) box.getHeight() * 0.55f));
}

void MateoLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (6, 1, box.getWidth() - 24, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
}

void MateoLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
    g.setColour (col::accentC.withAlpha (0.25f));
    g.drawRect (0, 0, w, h, 1);
}

juce::Font MateoLookAndFeel::getPopupMenuFont()
{
    return font (14.0f, false);
}

void MateoLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f, 1.0f);
    const bool on = b.getToggleState();
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (r.translated (0.0f, 1.5f), 4.0f);

    juce::Colour top = on ? juce::Colour (0xFFB3232D) : juce::Colour (0xFF47474E);
    juce::Colour bot = on ? juce::Colour (0xFF6A0C13) : juce::Colour (0xFF1B1B1F);
    if (over) { top = top.brighter (0.12f); bot = bot.brighter (0.08f); }
    if (down) std::swap (top, bot);
    g.setGradientFill (juce::ColourGradient (top, r.getX(), r.getY(), bot, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.drawLine (r.getX() + 4, r.getY() + 1.2f, r.getRight() - 4, r.getY() + 1.2f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

juce::Font MateoLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return font (juce::jmin (13.0f, (float) buttonHeight * 0.5f));
}

void MateoLookAndFeel::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor&)
{
    drawGlass (g, juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f), 4.0f);
}

void MateoLookAndFeel::drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& te)
{
    if (te.hasKeyboardFocus (true))
    {
        g.setColour (col::accentA.withAlpha (0.7f));
        g.drawRoundedRectangle (juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f), 4.0f, 1.2f);
    }
}
} // namespace mvp::ui
