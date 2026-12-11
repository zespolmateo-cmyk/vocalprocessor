#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>

namespace mvp
{
// Layer parameter id: layer 0 = "A_xxx", layer 1 = "B_xxx"
inline juce::String lid (int layer, const char* name)
{
    return juce::String (layer == 0 ? "A_" : "B_") + name;
}

inline const juce::StringArray& modeNames()
{
    static const juce::StringArray s { "Free", "Sync", "Lock 1/16", "Lock 1/8", "Lock 1/4",
                                       "Lock 1/2", "Lock 1 Bar", "Lock 2 Bars" };
    return s;
}

// Length Lock region length in quarter-note beats (0 = not a lock mode)
inline double lockBeats (int mode)
{
    switch (mode)
    {
        case 2: return 0.25;
        case 3: return 0.5;
        case 4: return 1.0;
        case 5: return 2.0;
        case 6: return 4.0;
        case 7: return 8.0;
        default: return 0.0;
    }
}

inline const juce::StringArray& transformNames()
{
    static const juce::StringArray s { "Clean", "Cathedral", "Chamber", "Hall", "Plate",
                                       "Spring", "Cave", "Wood Box", "Metal Pipe", "Glass Bowl",
                                       "Telephone", "Old Radio", "Bottle", "Shimmer Air", "Reverse Swell" };
    return s;
}

inline const juce::StringArray& characterNames()
{
    static const juce::StringArray s { "Neutr", "Silk", "Dark", "Edgy" };
    return s;
}

inline const juce::StringArray& delayRateNames()
{
    static const juce::StringArray s { "1/2", "1/4", "1/4 D", "1/4 T", "1/8", "1/8 D", "1/8 T", "1/16" };
    return s;
}

inline double delayBeats (int i)
{
    static const double b[] { 2.0, 1.0, 1.5, 2.0 / 3.0, 0.5, 0.75, 1.0 / 3.0, 0.25 };
    return b[juce::jlimit (0, 7, i)];
}

inline const juce::StringArray& reverbTypeNames()
{
    static const juce::StringArray s { "Room", "Hall" };
    return s;
}

// Bipolar filter: -1..0 = low-pass (20 kHz -> 40 Hz), 0..1 = high-pass (20 Hz -> 16 kHz)
inline float filterCutoff (float v)
{
    if (v < 0.0f) return 20000.0f * std::pow (40.0f / 20000.0f, -v);
    return 20.0f * std::pow (16000.0f / 20.0f, v);
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
} // namespace mvp
