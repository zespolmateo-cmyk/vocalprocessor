#pragma once

#include "Components.h"
#include "PluginProcessor.h"

namespace mvp::ui
{
//==============================================================================
class LayerPanel : public juce::Component
{
public:
    LayerPanel (MateoVocalProcessorAudioProcessor& p, int layer);
    void resized() override;
    void paint (juce::Graphics&) override;
    void refreshSample();
    void setPlayhead (float p) { wave.setPlayhead (p); }

private:
    MateoVocalProcessorAudioProcessor& proc;
    const int layer;
    const juce::Colour accent;

    ParamToggle power;
    juce::ComboBox mode;
    std::unique_ptr<APVTS::ComboBoxAttachment> modeAtt;
    ParamToggle loop;
    Selector sampleSel;
    LedButton loadBtn { "+", false };
    WaveformView wave;
    ParamToggle ssr, aar, cloud;
    EnvelopeView env;
    Knob vol, tune, srcBpm, attack, release, motion1, motion2, filter, delay, reverb;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> envCaption, knobCaption1, knobCaption2;

    void showSampleMenu();
    void browseForFile();
};

//==============================================================================
class CenterPanel : public juce::Component
{
public:
    explicit CenterPanel (MateoVocalProcessorAudioProcessor& p);
    void resized() override;
    void paint (juce::Graphics&) override;
    void tick();

private:
    MateoVocalProcessorAudioProcessor& proc;
    Selector transformSel { col::accentC };
    std::unique_ptr<juce::ParameterAttachment> transformAtt;
    int transformIndex = 0;
    MorphOrb orb;
    ChoiceButtons character;
    Knob drive, bright, smooth, chorus, output;
    LevelMeter meter;
    juce::Rectangle<int> capTransform, capCharacter, capMaster;

    void setTransform (int idx);
};

//==============================================================================
class AdvancedPanel : public juce::Component
{
public:
    explicit AdvancedPanel (MateoVocalProcessorAudioProcessor& p);
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void refreshFolder();
    std::function<void()> onClose;

private:
    MateoVocalProcessorAudioProcessor& proc;
    juce::Rectangle<int> panel;
    juce::Rectangle<int> secTransformer, secMotion, secDelay, secReverb, secPlay, secSamples;
    Knob wet, dry, blendMotion, motionSpeed, feedback, revSize, revDamp, velTone;
    juce::ComboBox delayRate;
    std::unique_ptr<APVTS::ComboBoxAttachment> delayRateAtt;
    ChoiceButtons revType;
    juce::Label folderLabel;
    LedButton changeFolder { "CHANGE...", false }, rescan { "RESCAN", false }, openFolder { "OPEN", false };
    LedButton close { "CLOSE", false };
    std::unique_ptr<juce::FileChooser> chooser;
};

//==============================================================================
class PresetBrowser : public juce::Component, private juce::ListBoxModel
{
public:
    explicit PresetBrowser (MateoVocalProcessorAudioProcessor& p);
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void open (bool focusSave);
    std::function<void()> onClose, onLoaded;

private:
    MateoVocalProcessorAudioProcessor& proc;
    juce::Rectangle<int> panel;
    LedButton factoryTab { "FACTORY" }, userTab { "USER" };
    juce::OwnedArray<LedButton> catButtons;
    juce::ListBox list;
    juce::TextEditor nameEditor;
    juce::ComboBox categoryBox;
    LedButton saveBtn { "SAVE AS", false }, loadBtn { "LOAD", false }, deleteBtn { "DELETE", false }, closeBtn { "CLOSE", false };
    bool showFactory = true;
    juce::String category { "All" };
    std::vector<int> visible;   // indices into PresetManager entries

    void rebuild();
    int getNumRows() override { return (int) visible.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    void selectedRowsChanged (int row) override;
    void loadSelected();
};
} // namespace mvp::ui
