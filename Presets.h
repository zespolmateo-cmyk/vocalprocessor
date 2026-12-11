#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

class MateoVocalProcessorAudioProcessor;

struct PresetEntry
{
    juce::String name, category;
    bool factory = true;
    int factoryIndex = -1;
    juce::File file;
};

// Factory presets (built into the plugin) + user presets (XML files in Documents/Mateo/Vocal Processor/Presets)
class PresetManager
{
public:
    explicit PresetManager (MateoVocalProcessorAudioProcessor& p);

    void refresh();
    const std::vector<PresetEntry>& getEntries() const noexcept { return entries; }
    void load (int entryIndex);
    void step (int direction);
    bool saveUser (const juce::String& name, const juce::String& category);
    bool deleteUser (int entryIndex);

    juce::String getCurrentName() const { return currentName; }
    int getCurrentIndex() const noexcept { return currentIndex; }
    void setCurrentName (const juce::String& n);

    static juce::File getUserFolder();
    static const juce::StringArray& categories();

    std::function<void()> onPresetLoaded;

private:
    MateoVocalProcessorAudioProcessor& proc;
    std::vector<PresetEntry> entries;
    int currentIndex = -1;
    juce::String currentName { "Init Clean Layers" };

    void applyFactory (int index);
    void applyUser (const juce::File& f);
    void resetAllParameters();
};
