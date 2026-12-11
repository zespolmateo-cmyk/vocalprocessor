#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "Presets.h"

class MateoVocalProcessorAudioProcessor : public juce::AudioProcessor,
                                          private juce::Timer,
                                          private juce::AudioProcessorValueTreeState::Listener
{
public:
    MateoVocalProcessorAudioProcessor();
    ~MateoVocalProcessorAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;
    mvp::Engine engine;
    PresetManager presets;

    // Samples ------------------------------------------------------------------
    juce::StringArray getSampleIds() const;          // built-ins + files in the sample folder
    juce::String getSampleId (int layer) const;
    juce::String getSampleName (int layer) const;
    mvp::SampleData::Ptr getSample (int layer) const { return layerSample[layer]; }
    bool selectSample (int layer, const juce::String& id);
    bool loadSampleFile (int layer, const juce::File& f);
    void stepSample (int layer, int direction);

    juce::File getSampleFolder() const;
    void setSampleFolder (const juce::File& folder);
    void rescanSampleFolder();
    const juce::Array<juce::File>& getFolderFiles() const noexcept { return folderFiles; }
    const mvp::BuiltinLibrary& getLibrary() const noexcept { return *library; }

    std::atomic<int> sampleVersion { 0 };
    juce::String lastError;

private:
    juce::SharedResourcePointer<mvp::BuiltinLibrary> library;
    mvp::SampleData::Ptr layerSample[2];
    mvp::SampleData::Ptr pending[2];
    bool pendingDirty[2] { false, false };
    juce::SpinLock sampleLock;
    juce::ReferenceCountedArray<mvp::SampleData> pool;
    juce::Array<juce::File> folderFiles;
    std::unique_ptr<juce::PropertiesFile> settings;
    std::atomic<bool> transformDirty { true };
    bool prepared = false;

    struct LayerPtrs
    {
        std::atomic<float>* on, *vol, *mode, *srcbpm, *loop, *start, *end, *ssr, *aar, *cloud, *attack, *release,
                          *motion1, *motion2, *filter, *delay, *reverb, *tune;
    } lp[2];
    std::atomic<float>* transform, *blend, *morph, *character, *drive, *bright, *smooth, *chorus, *output,
                      *tfwet, *tfdry, *blendmotion, *motionspeed, *delayrate, *feedback, *revtype, *revsize,
                      *revdamp, *veltone;

    void readParams (mvp::EngineParams& p) const noexcept;
    void setLayerSample (int layer, mvp::SampleData::Ptr s);
    void parameterChanged (const juce::String& id, float newValue) override;
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoVocalProcessorAudioProcessor)
};
