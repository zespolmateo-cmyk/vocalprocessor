#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

namespace mvp
{
// One playable source: stereo audio + overview peaks for the waveform display
struct SampleData : public juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<SampleData>;

    juce::String id;    // "builtin:<name>" or an absolute file path
    juce::String name;  // display name
    juce::AudioBuffer<float> audio;
    double sampleRate = 48000.0;
    double rootNote   = 60.0;   // MIDI note that plays the source at its original pitch
    std::vector<float> peaks;   // 0..1 per display bin
    std::vector<float> mono;    // L+R downmix used for grain alignment

    int length() const noexcept { return audio.getNumSamples(); }
    void computePeaks (int bins = 512);
};

inline juce::String builtinId (const juce::String& name) { return "builtin:" + name; }
inline bool isBuiltinId (const juce::String& id)          { return id.startsWith ("builtin:"); }

// Royalty-free sources synthesised at start-up (formant voices), shared by all plugin instances
class BuiltinLibrary
{
public:
    BuiltinLibrary();
    const juce::ReferenceCountedArray<SampleData>& getItems() const noexcept { return items; }
    SampleData::Ptr find (const juce::String& id) const;

private:
    juce::ReferenceCountedArray<SampleData> items;
};

bool isSupportedAudioFile (const juce::File& f);
SampleData::Ptr loadSampleFile (const juce::File& f, juce::String& error);
} // namespace mvp
