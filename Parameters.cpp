#include "Parameters.h"

namespace mvp
{
namespace
{
using ToText = std::function<juce::String (float, int)>;

juce::NormalisableRange<float> skewed (float lo, float hi, float centre, float step = 0.0f)
{
    juce::NormalisableRange<float> r (lo, hi, step);
    r.setSkewForCentre (centre);
    return r;
}

std::unique_ptr<juce::AudioParameterFloat> fl (const juce::String& id, const juce::String& name,
                                               juce::NormalisableRange<float> range, float def, ToText toText)
{
    auto attrs = juce::AudioParameterFloatAttributes().withStringFromValueFunction (std::move (toText));
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def, attrs);
}

std::unique_ptr<juce::AudioParameterBool> bo (const juce::String& id, const juce::String& name, bool def)
{
    return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def);
}

std::unique_ptr<juce::AudioParameterChoice> ch (const juce::String& id, const juce::String& name,
                                                const juce::StringArray& choices, int def)
{
    return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, choices, def);
}

juce::String pct (float v, int)       { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }
juce::String secs (float v, int)
{
    if (v < 1.0f) return juce::String (juce::roundToInt (v * 1000.0f)) + " ms";
    return juce::String (v, 2) + " s";
}
juce::String hz (float v, int)        { return juce::String (v, v < 1.0f ? 2 : 1) + " Hz"; }
juce::String db (float v, int)        { return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB"; }
juce::String semis (float v, int)     { const int s = juce::roundToInt (v); return (s > 0 ? "+" : "") + juce::String (s) + " st"; }
juce::String bpm (float v, int)       { return juce::String (v, 1) + " BPM"; }
juce::String filt (float v, int)
{
    if (std::abs (v) < 0.01f) return "Off";
    const float f = filterCutoff (v);
    const juce::String fs = f >= 1000.0f ? juce::String (f / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (f)) + " Hz";
    return (v < 0 ? "LP " : "HP ") + fs;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (int l = 0; l < 2; ++l)
    {
        const juce::String P = l == 0 ? "A " : "B ";
        auto g = std::make_unique<juce::AudioProcessorParameterGroup> (l == 0 ? "layerA" : "layerB",
                                                                       l == 0 ? "Layer A" : "Layer B", "|");
        g->addChild (bo (lid (l, "on"), P + "On", true));
        g->addChild (fl (lid (l, "vol"), P + "Volume", { 0.0f, 1.0f }, l == 0 ? 0.8f : 0.7f, pct));
        g->addChild (ch (lid (l, "mode"), P + "BPM Mode", modeNames(), 0));
        g->addChild (fl (lid (l, "srcbpm"), P + "Source BPM", { 60.0f, 200.0f, 0.1f }, 120.0f, bpm));
        g->addChild (bo (lid (l, "loop"), P + "Loop", true));
        g->addChild (fl (lid (l, "start"), P + "Start", { 0.0f, 1.0f }, 0.0f, pct));
        g->addChild (fl (lid (l, "end"), P + "End", { 0.0f, 1.0f }, 1.0f, pct));
        g->addChild (bo (lid (l, "ssr"), P + "SSR", false));
        g->addChild (bo (lid (l, "aar"), P + "AAR", false));
        g->addChild (bo (lid (l, "cloud"), P + "Cloud", false));
        g->addChild (fl (lid (l, "attack"), P + "Attack", skewed (0.0f, 2.0f, 0.25f), 0.01f, secs));
        g->addChild (fl (lid (l, "release"), P + "Release", skewed (0.04f, 5.0f, 0.6f), 0.5f, secs));
        g->addChild (fl (lid (l, "motion1"), P + "Motion 1", { 0.0f, 1.0f }, 0.0f, pct));
        g->addChild (fl (lid (l, "motion2"), P + "Motion 2", { 0.0f, 1.0f }, 0.0f, pct));
        g->addChild (fl (lid (l, "filter"), P + "Filter", { -1.0f, 1.0f }, 0.0f, filt));
        g->addChild (fl (lid (l, "delay"), P + "Delay Send", { 0.0f, 1.0f }, 0.0f, pct));
        g->addChild (fl (lid (l, "reverb"), P + "Reverb Send", { 0.0f, 1.0f }, 0.15f, pct));
        g->addChild (fl (lid (l, "tune"), P + "Tune", { -24.0f, 24.0f, 1.0f }, 0.0f, semis));
        layout.add (std::move (g));
    }

    auto c = std::make_unique<juce::AudioProcessorParameterGroup> ("centre", "Centre", "|");
    c->addChild (ch ("transform", "Transform", transformNames(), 0));
    c->addChild (fl ("blend", "Blend", { 0.0f, 1.0f }, 0.5f, pct));
    c->addChild (fl ("morph", "Morph", { 0.0f, 1.0f }, 0.0f, pct));
    c->addChild (ch ("character", "Character", characterNames(), 0));
    c->addChild (fl ("drive", "Drive", { 0.0f, 1.0f }, 0.0f, pct));
    c->addChild (fl ("bright", "Bright", { 0.0f, 1.0f }, 0.0f, pct));
    c->addChild (fl ("smooth", "Smooth", { 0.0f, 1.0f }, 0.0f, pct));
    c->addChild (fl ("chorus", "Chorus", { 0.0f, 1.0f }, 0.0f, pct));
    c->addChild (fl ("output", "Output", { -24.0f, 6.0f, 0.1f }, 0.0f, db));
    layout.add (std::move (c));

    auto a = std::make_unique<juce::AudioProcessorParameterGroup> ("advanced", "Advanced", "|");
    a->addChild (fl ("tfwet", "Transform Wet", { 0.0f, 1.0f }, 1.0f, pct));
    a->addChild (fl ("tfdry", "Transform Dry", { 0.0f, 1.0f }, 0.0f, pct));
    a->addChild (fl ("blendmotion", "Blend Motion", { 0.0f, 1.0f }, 0.0f, pct));
    a->addChild (fl ("motionspeed", "Motion Speed", skewed (0.02f, 4.0f, 0.4f), 0.25f, hz));
    a->addChild (ch ("delayrate", "Delay Rate", delayRateNames(), 2));
    a->addChild (fl ("feedback", "Delay Feedback", { 0.0f, 0.95f }, 0.35f, pct));
    a->addChild (ch ("revtype", "Reverb Type", reverbTypeNames(), 1));
    a->addChild (fl ("revsize", "Reverb Size", { 0.0f, 1.0f }, 0.6f, pct));
    a->addChild (fl ("revdamp", "Reverb Damping", { 0.0f, 1.0f }, 0.4f, pct));
    a->addChild (fl ("veltone", "Velocity Tone", { 0.0f, 1.0f }, 0.3f, pct));
    layout.add (std::move (a));

    return layout;
}
} // namespace mvp
