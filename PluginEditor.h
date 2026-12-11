#pragma once

#include "PluginProcessor.h"
#include "Panels.h"

class MateoVocalProcessorAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MateoVocalProcessorAudioProcessorEditor (MateoVocalProcessorAudioProcessor&);
    ~MateoVocalProcessorAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int editorW = 1200, editorH = 780;

    // used by the offline test tool: 0 = main view, 1 = advanced panel, 2 = preset browser
    void showOverlay (int which)
    {
        showAdvanced (which == 1);
        if (which == 2) browser.open (false); else browser.setVisible (false);
        for (int i = 0; i < 20; ++i) timerCallback();
    }

private:
    MateoVocalProcessorAudioProcessor& proc;
    mvp::ui::MateoLookAndFeel laf;

    struct Backdrop : public juce::Component
    {
        juce::Image image;
        void paint (juce::Graphics& g) override { g.drawImageAt (image, 0, 0); }
    } content;

    juce::TooltipWindow tooltips { &content, 600 };

    mvp::ui::Selector presetSel { mvp::ui::col::accentC };
    mvp::ui::LedButton saveBtn { "SAVE", false };
    mvp::ui::LedButton advBtn { "ADVANCED" };
    mvp::ui::LayerPanel layerA, layerB;
    mvp::ui::CenterPanel centre;
    mvp::ui::AdvancedPanel advanced;
    mvp::ui::PresetBrowser browser;

    juce::Image background;
    int lastSampleVersion = -1;
    juce::String lastPresetName;

    void buildBackground();
    void showAdvanced (bool show);
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoVocalProcessorAudioProcessorEditor)
};
