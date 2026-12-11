#include "PluginEditor.h"

using namespace mvp::ui;

namespace
{
constexpr int woodSide = 26, woodTop = 22;
const juce::Rectangle<int> panelArea { woodSide, woodTop, MateoVocalProcessorAudioProcessorEditor::editorW - 2 * woodSide,
                                       MateoVocalProcessorAudioProcessorEditor::editorH - 2 * woodTop };
constexpr int bodyY = 96, bodyH = 642;
} // namespace

MateoVocalProcessorAudioProcessorEditor::MateoVocalProcessorAudioProcessorEditor (MateoVocalProcessorAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      layerA (p, 0), layerB (p, 1), centre (p), advanced (p), browser (p)
{
    setLookAndFeel (&laf);

    addAndMakeVisible (content);
    content.setSize (editorW, editorH);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &presetSel, &saveBtn, &advBtn, &layerA, &centre, &layerB })
        content.addAndMakeVisible (c);
    content.addChildComponent (advanced);
    content.addChildComponent (browser);

    presetSel.onPrev = [this] { proc.presets.step (-1); };
    presetSel.onNext = [this] { proc.presets.step (1); };
    presetSel.onClick = [this] { showAdvanced (false); browser.open (false); };
    saveBtn.onClick = [this] { showAdvanced (false); browser.open (true); };
    saveBtn.setTooltip ("Save the current sound as a user preset");
    advBtn.ledColour = col::accentC;
    advBtn.onClick = [this] { showAdvanced (! advanced.isVisible()); };
    advBtn.setTooltip ("Transformer wet/dry, motion, delay, reverb, velocity tone, sample folder");

    advanced.onClose = [this] { showAdvanced (false); };
    browser.onClose = [this] { browser.setVisible (false); };
    browser.onLoaded = [this] { presetSel.setText (proc.presets.getCurrentName()); };

    buildBackground();

    setResizable (true, true);
    setResizeLimits (editorW * 6 / 10, editorH * 6 / 10, editorW * 3 / 2, editorH * 3 / 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) editorW / (double) editorH);
    setSize (editorW, editorH);

    timerCallback();
    startTimerHz (30);
}

MateoVocalProcessorAudioProcessorEditor::~MateoVocalProcessorAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MateoVocalProcessorAudioProcessorEditor::showAdvanced (bool show)
{
    if (show) browser.setVisible (false);
    advanced.refreshFolder();
    advanced.setVisible (show);
    if (show) advanced.toFront (false);
    advBtn.setToggleState (show, juce::dontSendNotification);
}

void MateoVocalProcessorAudioProcessorEditor::buildBackground()
{
    juce::Image img (juce::Image::ARGB, editorW, editorH, true);
    juce::Graphics g (img);

    // ---- wooden case: top / bottom rails, then side cheeks
    const int railW = editorW - 2 * woodSide;
    g.drawImageAt (makeWoodImage (railW, woodTop, false, 3), woodSide, 0);
    g.drawImageAt (makeWoodImage (railW, woodTop, false, 4), woodSide, editorH - woodTop);
    g.drawImageAt (makeWoodImage (woodSide, editorH, true, 1), 0, 0);
    g.drawImageAt (makeWoodImage (woodSide, editorH, true, 2), editorW - woodSide, 0);

    // rounded shading on the cheeks
    for (int side = 0; side < 2; ++side)
    {
        const float x0 = side == 0 ? 0.0f : (float) (editorW - woodSide);
        juce::ColourGradient cg (juce::Colours::black.withAlpha (side == 0 ? 0.45f : 0.20f), x0, 0,
                                 juce::Colours::black.withAlpha (side == 0 ? 0.20f : 0.45f), x0 + woodSide, 0, false);
        cg.addColour (0.45, juce::Colours::white.withAlpha (0.07f));
        g.setGradientFill (cg);
        g.fillRect (juce::Rectangle<float> (x0, 0.0f, (float) woodSide, (float) editorH));
    }
    for (int rail = 0; rail < 2; ++rail)
    {
        const float y0 = rail == 0 ? 0.0f : (float) (editorH - woodTop);
        juce::ColourGradient cg (juce::Colours::black.withAlpha (rail == 0 ? 0.35f : 0.15f), 0, y0,
                                 juce::Colours::black.withAlpha (rail == 0 ? 0.15f : 0.4f), 0, y0 + woodTop, false);
        cg.addColour (0.4, juce::Colours::white.withAlpha (0.06f));
        g.setGradientFill (cg);
        g.fillRect (juce::Rectangle<float> ((float) woodSide, y0, (float) railW, (float) woodTop));
    }
    // joints between the rails and the cheeks
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawVerticalLine (woodSide, 0.0f, (float) editorH);
    g.drawVerticalLine (editorW - woodSide - 1, 0.0f, (float) editorH);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawVerticalLine (woodSide + 1, 0.0f, (float) woodTop);
    g.drawVerticalLine (woodSide + 1, (float) (editorH - woodTop), (float) editorH);

    // ---- red front panel
    const auto pa = panelArea.toFloat();
    g.setGradientFill (juce::ColourGradient (col::redTop, 0, pa.getY(), col::redBottom, 0, pa.getBottom(), false));
    g.fillRect (pa);
    juce::Random rng (7);
    for (int y = panelArea.getY(); y < panelArea.getBottom(); ++y)
        if (rng.nextFloat() < 0.65f)
        {
            g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.012f + rng.nextFloat() * 0.022f));
            g.drawHorizontalLine (y, pa.getX(), pa.getRight());
        }
    // shadow cast by the wooden case
    const auto edgeShadow = [&] (juce::Rectangle<float> r, bool vertical, bool reverse)
    {
        const auto a = juce::Colours::black.withAlpha (0.45f), b = juce::Colours::transparentBlack;
        juce::ColourGradient cg = vertical ? juce::ColourGradient (reverse ? b : a, 0, r.getY(), reverse ? a : b, 0, r.getBottom(), false)
                                           : juce::ColourGradient (reverse ? b : a, r.getX(), 0, reverse ? a : b, r.getRight(), 0, false);
        g.setGradientFill (cg);
        g.fillRect (r);
    };
    edgeShadow (pa.withHeight (12.0f), true, false);
    edgeShadow (pa.withWidth (10.0f), false, false);
    edgeShadow (pa.withLeft (pa.getRight() - 10.0f), false, true);
    edgeShadow (pa.withTop (pa.getBottom() - 6.0f), true, true);

    // header groove
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawHorizontalLine (88, pa.getX() + 14.0f, pa.getRight() - 14.0f);
    g.setColour (juce::Colour (0xFFE0434D).withAlpha (0.45f));
    g.drawHorizontalLine (89, pa.getX() + 14.0f, pa.getRight() - 14.0f);

    // screws
    drawScrew (g, { pa.getX() + 11.0f, pa.getY() + 11.0f }, 5.5f, 0.6f);
    drawScrew (g, { pa.getRight() - 11.0f, pa.getY() + 11.0f }, 5.5f, 2.1f);
    drawScrew (g, { pa.getX() + 11.0f, pa.getBottom() - 10.0f }, 5.5f, 1.2f);
    drawScrew (g, { pa.getRight() - 11.0f, pa.getBottom() - 10.0f }, 5.5f, 0.2f);

    // logo
    drawLogoBadge (g, { 58.0f, 33.0f, 46.0f, 46.0f });
    g.setFont (font (26.0f));
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawText ("M A T E O", 117, 31, 220, 30, juce::Justification::centredLeft, false);
    g.setColour (col::cream);
    g.drawText ("M A T E O", 116, 30, 220, 30, juce::Justification::centredLeft, false);
    drawEngraved (g, "V O C A L   P R O C E S S O R", { 117, 59, 260, 16 }, juce::Justification::centredLeft, 11.0f, col::creamDim);

    drawEngraved (g, "PRESET", { 352, 38, 62, 32 }, juce::Justification::centredRight, 11.0f, col::creamDim);

    content.image = img;
}

void MateoVocalProcessorAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xFF2A170C));
}

void MateoVocalProcessorAudioProcessorEditor::resized()
{
    const float scale = (float) getWidth() / (float) editorW;
    content.setTransform (juce::AffineTransform::scale (scale));

    presetSel.setBounds (420, 38, 360, 32);
    saveBtn.setBounds (790, 39, 74, 30);
    advBtn.setBounds (editorW - woodSide - 16 - 140, 39, 140, 30);

    layerA.setBounds (40, bodyY, 352, bodyH);
    centre.setBounds (404, bodyY, 392, bodyH);
    layerB.setBounds (808, bodyY, 352, bodyH);
    advanced.setBounds (woodSide, 90, editorW - 2 * woodSide, editorH - 90 - woodTop);
    browser.setBounds (woodSide, 90, editorW - 2 * woodSide, editorH - 90 - woodTop);
}

void MateoVocalProcessorAudioProcessorEditor::timerCallback()
{
    layerA.setPlayhead (proc.engine.playhead[0].load());
    layerB.setPlayhead (proc.engine.playhead[1].load());
    centre.tick();

    const int v = proc.sampleVersion.load();
    if (v != lastSampleVersion)
    {
        lastSampleVersion = v;
        layerA.refreshSample();
        layerB.refreshSample();
        if (advanced.isVisible()) advanced.refreshFolder();
    }

    const auto name = proc.presets.getCurrentName();
    if (name != lastPresetName)
    {
        lastPresetName = name;
        presetSel.setText (name);
    }
}
