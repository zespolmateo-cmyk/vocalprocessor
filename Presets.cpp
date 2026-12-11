#include "Presets.h"
#include "PluginProcessor.h"
#include <map>

namespace
{
struct FactoryPreset
{
    const char* name;
    const char* category;
    const char* sampleA;
    const char* sampleB;
    std::vector<std::pair<const char*, float>> values;
};

// Built-in sources
constexpr const char* CA = "Choir Aah";
constexpr const char* CO = "Choir Ooh";
constexpr const char* SE = "Solo Eeh";
constexpr const char* HM = "Hum Mmm";
constexpr const char* BA = "Breath Air";
constexpr const char* VD = "Vowel Drift";
constexpr const char* CP = "Chant Pulse";
constexpr const char* TD = "Throat Drone";

// Transform indices
enum { tClean, tCathedral, tChamber, tHall, tPlate, tSpring, tCave, tWoodBox, tMetalPipe, tGlassBowl,
       tTelephone, tOldRadio, tBottle, tShimmer, tReverse };
// Character
enum { cNeutr, cSilk, cDark, cEdgy };
// Delay rates: 1/2, 1/4, 1/4D, 1/4T, 1/8, 1/8D, 1/8T, 1/16
enum { d2, d4, d4D, d4T, d8, d8D, d8T, d16 };
// BPM modes
enum { mFree, mSync, mL16, mL8, mL4, mL2, mL1Bar, mL2Bar };

const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> list {
        // ------------------------------------------------------------------ Ambient
        { "Init Clean Layers", "Ambient", CA, CO, {} },
        { "Silk Choir Pad", "Ambient", CA, CO,
          { { "A_attack", 0.8f }, { "B_attack", 1.0f }, { "A_release", 3.0f }, { "B_release", 3.0f },
            { "transform", tChamber }, { "tfwet", 0.6f }, { "tfdry", 0.7f }, { "character", cSilk },
            { "A_reverb", 0.45f }, { "B_reverb", 0.45f }, { "revsize", 0.75f }, { "chorus", 0.35f },
            { "blend", 0.45f }, { "A_motion1", 0.25f }, { "motionspeed", 0.15f } } },
        { "Breathing Space", "Ambient", BA, CO,
          { { "A_attack", 1.2f }, { "B_attack", 1.5f }, { "A_release", 4.0f }, { "B_release", 4.0f },
            { "A_cloud", 1 }, { "transform", tShimmer }, { "tfwet", 0.5f }, { "tfdry", 0.8f },
            { "A_reverb", 0.5f }, { "B_reverb", 0.5f }, { "A_delay", 0.2f }, { "B_delay", 0.2f },
            { "delayrate", d4D }, { "feedback", 0.45f }, { "bright", 0.3f }, { "character", cSilk } } },
        { "Hum Horizon", "Ambient", HM, VD,
          { { "morph", 0.35f }, { "A_attack", 0.5f }, { "B_attack", 0.5f }, { "A_release", 3.5f }, { "B_release", 3.5f },
            { "transform", tHall }, { "tfwet", 0.45f }, { "tfdry", 0.8f }, { "smooth", 0.3f },
            { "A_motion2", 0.3f }, { "B_motion2", 0.3f }, { "blendmotion", 0.4f }, { "motionspeed", 0.1f } } },
        { "Glass Choir", "Ambient", CO, SE,
          { { "transform", tGlassBowl }, { "tfwet", 0.35f }, { "tfdry", 0.85f }, { "A_attack", 0.6f }, { "B_attack", 0.6f },
            { "A_release", 3.0f }, { "B_release", 3.0f }, { "chorus", 0.4f }, { "A_reverb", 0.4f }, { "B_reverb", 0.4f },
            { "bright", 0.25f } } },
        { "Cloud Drift", "Ambient", VD, BA,
          { { "A_cloud", 1 }, { "B_cloud", 1 }, { "A_ssr", 1 }, { "B_ssr", 1 }, { "A_aar", 1 }, { "B_aar", 1 },
            { "A_attack", 1.0f }, { "B_attack", 1.0f }, { "A_release", 4.0f }, { "B_release", 4.0f },
            { "A_reverb", 0.55f }, { "B_reverb", 0.55f }, { "A_delay", 0.25f }, { "B_delay", 0.25f },
            { "transform", tCathedral }, { "tfwet", 0.4f }, { "tfdry", 0.7f }, { "blendmotion", 0.6f } } },
        { "Soft Ooh Bed", "Ambient", CO, HM,
          { { "blend", 0.35f }, { "A_attack", 0.7f }, { "B_attack", 0.7f }, { "A_release", 2.5f }, { "B_release", 2.5f },
            { "character", cDark }, { "smooth", 0.25f }, { "A_reverb", 0.35f }, { "B_reverb", 0.35f },
            { "transform", tChamber }, { "tfwet", 0.4f }, { "tfdry", 0.8f } } },
        { "Morning Mist", "Ambient", SE, BA,
          { { "morph", 0.25f }, { "A_filter", -0.25f }, { "B_filter", 0.3f }, { "A_attack", 1.0f }, { "B_attack", 1.0f },
            { "A_release", 3.0f }, { "B_release", 3.0f }, { "A_delay", 0.3f }, { "B_delay", 0.3f }, { "delayrate", d8D },
            { "feedback", 0.5f }, { "A_reverb", 0.4f }, { "B_reverb", 0.4f }, { "chorus", 0.3f } } },

        // ------------------------------------------------------------------ Cinematic
        { "Cathedral Voices", "Cinematic", CA, CO,
          { { "transform", tCathedral }, { "tfwet", 0.7f }, { "tfdry", 0.5f }, { "A_attack", 0.9f }, { "B_attack", 0.9f },
            { "A_release", 4.0f }, { "B_release", 4.0f }, { "A_reverb", 0.3f }, { "B_reverb", 0.3f }, { "revsize", 0.9f },
            { "character", cSilk }, { "drive", 0.1f } } },
        { "Epic Aah Swell", "Cinematic", CA, TD,
          { { "blend", 0.35f }, { "A_attack", 1.6f }, { "B_attack", 1.6f }, { "A_release", 3.0f }, { "B_release", 3.0f },
            { "transform", tHall }, { "tfwet", 0.5f }, { "tfdry", 0.7f }, { "drive", 0.2f }, { "bright", 0.2f },
            { "A_motion1", 0.3f }, { "motionspeed", 0.08f } } },
        { "Dark Ritual Drone", "Cinematic", TD, HM,
          { { "character", cDark }, { "transform", tCave }, { "tfwet", 0.55f }, { "tfdry", 0.6f },
            { "A_attack", 0.8f }, { "B_attack", 0.8f }, { "A_release", 4.0f }, { "B_release", 4.0f },
            { "A_filter", -0.3f }, { "A_reverb", 0.35f }, { "B_reverb", 0.35f }, { "drive", 0.25f } } },
        { "Desert Chant", "Cinematic", CP, CA,
          { { "A_mode", mSync }, { "blend", 0.3f }, { "transform", tChamber }, { "tfwet", 0.35f }, { "tfdry", 0.8f },
            { "A_delay", 0.3f }, { "delayrate", d4D }, { "A_reverb", 0.3f }, { "B_reverb", 0.3f },
            { "B_attack", 0.6f }, { "B_release", 2.0f } } },
        { "Reverse Prayer", "Cinematic", SE, CO,
          { { "transform", tReverse }, { "tfwet", 0.7f }, { "tfdry", 0.4f }, { "A_attack", 0.3f }, { "B_attack", 0.3f },
            { "A_release", 3.0f }, { "B_release", 3.0f }, { "A_reverb", 0.4f }, { "B_reverb", 0.4f } } },
        { "Tension Morph", "Cinematic", CA, TD,
          { { "morph", 0.7f }, { "blend", 0.5f }, { "blendmotion", 0.5f }, { "motionspeed", 0.07f },
            { "character", cEdgy }, { "transform", tHall }, { "tfwet", 0.4f }, { "tfdry", 0.7f },
            { "A_release", 2.5f }, { "B_release", 2.5f }, { "A_attack", 0.5f }, { "B_attack", 0.5f } } },
        { "Ancient Hall", "Cinematic", VD, CO,
          { { "transform", tHall }, { "tfwet", 0.6f }, { "tfdry", 0.6f }, { "character", cDark },
            { "A_attack", 1.0f }, { "B_attack", 1.0f }, { "A_release", 3.5f }, { "B_release", 3.5f }, { "chorus", 0.2f } } },
        { "Heroic Unison", "Cinematic", CA, SE,
          { { "blend", 0.4f }, { "drive", 0.3f }, { "bright", 0.3f }, { "character", cEdgy },
            { "transform", tPlate }, { "tfwet", 0.3f }, { "tfdry", 0.9f }, { "A_attack", 0.25f }, { "B_attack", 0.25f },
            { "A_release", 1.5f }, { "B_release", 1.5f } } },

        // ------------------------------------------------------------------ Electronic
        { "Chant Chopper", "Electronic", CP, HM,
          { { "A_mode", mL8 }, { "A_ssr", 1 }, { "A_attack", 0.005f }, { "A_release", 0.15f }, { "B_on", 0 },
            { "A_delay", 0.25f }, { "delayrate", d8D }, { "feedback", 0.35f }, { "character", cEdgy }, { "drive", 0.2f },
            { "blend", 0.0f } } },
        { "Sync Phrase", "Electronic", CP, HM,
          { { "A_mode", mSync }, { "blend", 0.25f }, { "A_delay", 0.2f }, { "delayrate", d4D }, { "B_attack", 0.4f },
            { "B_release", 1.5f }, { "A_reverb", 0.2f } } },
        { "Vocal Pluck", "Electronic", SE, CA,
          { { "A_attack", 0.002f }, { "B_attack", 0.002f }, { "A_release", 0.35f }, { "B_release", 0.35f },
            { "A_loop", 0 }, { "B_loop", 0 }, { "A_end", 0.25f }, { "B_end", 0.25f },
            { "transform", tWoodBox }, { "tfwet", 0.5f }, { "tfdry", 0.7f },
            { "A_delay", 0.3f }, { "B_delay", 0.3f }, { "delayrate", d8 }, { "feedback", 0.4f },
            { "A_reverb", 0.2f }, { "B_reverb", 0.2f } } },
        { "Telephone Hook", "Electronic", CP, CA,
          { { "A_mode", mSync }, { "transform", tTelephone }, { "tfwet", 1.0f }, { "tfdry", 0.0f }, { "B_on", 0 },
            { "blend", 0.0f }, { "A_delay", 0.2f }, { "drive", 0.15f } } },
        { "Radio Ghost", "Electronic", SE, BA,
          { { "transform", tOldRadio }, { "tfwet", 0.9f }, { "tfdry", 0.1f }, { "character", cDark }, { "chorus", 0.3f },
            { "A_delay", 0.3f }, { "B_delay", 0.3f }, { "delayrate", d4D }, { "feedback", 0.55f },
            { "A_reverb", 0.3f }, { "B_reverb", 0.3f } } },
        { "Stutter 1/16", "Electronic", CP, HM,
          { { "A_mode", mL16 }, { "A_aar", 1 }, { "A_ssr", 1 }, { "A_attack", 0.001f }, { "A_release", 0.08f },
            { "B_mode", mL8 }, { "blend", 0.3f }, { "character", cEdgy }, { "A_delay", 0.15f } } },
        { "Pumping Ooh", "Electronic", CO, HM,
          { { "blendmotion", 0.8f }, { "motionspeed", 1.0f }, { "A_motion1", 0.5f }, { "B_motion1", 0.5f },
            { "character", cSilk }, { "A_delay", 0.2f }, { "B_delay", 0.2f }, { "delayrate", d8 } } },
        { "Neon Choir", "Electronic", CA, CO,
          { { "chorus", 0.6f }, { "bright", 0.35f }, { "drive", 0.2f }, { "transform", tPlate }, { "tfwet", 0.35f },
            { "tfdry", 0.8f }, { "A_attack", 0.2f }, { "B_attack", 0.2f }, { "A_release", 1.2f }, { "B_release", 1.2f },
            { "A_delay", 0.25f }, { "B_delay", 0.25f }, { "delayrate", d4D } } },

        // ------------------------------------------------------------------ Experimental
        { "Metal Throat", "Experimental", TD, SE,
          { { "transform", tMetalPipe }, { "tfwet", 0.7f }, { "tfdry", 0.4f }, { "morph", 0.45f }, { "character", cEdgy },
            { "A_release", 2.0f }, { "B_release", 2.0f } } },
        { "Bottle Spirits", "Experimental", BA, HM,
          { { "transform", tBottle }, { "tfwet", 0.8f }, { "tfdry", 0.3f }, { "A_cloud", 1 }, { "morph", 0.5f },
            { "A_release", 2.5f }, { "B_release", 2.5f } } },
        { "Spring Chant", "Experimental", CP, CA,
          { { "transform", tSpring }, { "tfwet", 0.6f }, { "tfdry", 0.6f }, { "blend", 0.3f }, { "A_delay", 0.2f } } },
        { "Granular Fog", "Experimental", VD, CA,
          { { "A_cloud", 1 }, { "B_cloud", 1 }, { "A_ssr", 1 }, { "B_ssr", 1 }, { "A_aar", 1 }, { "B_aar", 1 },
            { "morph", 0.6f }, { "transform", tShimmer }, { "tfwet", 0.5f }, { "tfdry", 0.6f },
            { "A_reverb", 0.5f }, { "B_reverb", 0.5f }, { "A_release", 5.0f }, { "B_release", 5.0f },
            { "A_attack", 0.8f }, { "B_attack", 0.8f } } },
        { "Spectral Hybrid", "Experimental", CA, TD,
          { { "morph", 1.0f }, { "blend", 0.5f }, { "A_attack", 0.5f }, { "B_attack", 0.5f },
            { "A_release", 2.5f }, { "B_release", 2.5f }, { "smooth", 0.2f } } },
        { "Alien Radio", "Experimental", CP, TD,
          { { "A_mode", mSync }, { "morph", 0.55f }, { "transform", tOldRadio }, { "tfwet", 0.7f }, { "tfdry", 0.3f },
            { "A_motion2", 0.7f }, { "B_motion2", 0.7f }, { "motionspeed", 2.0f }, { "character", cEdgy } } },
        { "Wood Box Whisper", "Experimental", BA, SE,
          { { "transform", tWoodBox }, { "tfwet", 0.7f }, { "tfdry", 0.4f }, { "blend", 0.6f }, { "A_filter", 0.25f },
            { "A_release", 1.5f }, { "B_release", 1.5f } } },
        { "Reverse Cloud", "Experimental", VD, CO,
          { { "A_cloud", 1 }, { "B_cloud", 1 }, { "transform", tReverse }, { "tfwet", 0.6f }, { "tfdry", 0.5f },
            { "A_delay", 0.3f }, { "B_delay", 0.3f }, { "feedback", 0.6f }, { "A_reverb", 0.5f }, { "B_reverb", 0.5f },
            { "A_release", 3.0f }, { "B_release", 3.0f } } },
    };
    return list;
}

// Output trims (dB) so factory presets play at a similar loudness (measured on a 3-note chord)
float factoryTrim (const juce::String& name)
{
    static const std::map<juce::String, float> trims {
        { "Silk Choir Pad", -1.5f },
        { "Breathing Space", 2.5f },
        { "Hum Horizon", -1.0f },
        { "Glass Choir", -3.0f },
        { "Cloud Drift", 6.0f },
        { "Soft Ooh Bed", -1.0f },
        { "Morning Mist", -4.0f },
        { "Epic Aah Swell", 3.0f },
        { "Desert Chant", 1.0f },
        { "Reverse Prayer", -6.5f },
        { "Tension Morph", 3.5f },
        { "Ancient Hall", 3.0f },
        { "Heroic Unison", 1.5f },
        { "Chant Chopper", 2.5f },
        { "Vocal Pluck", -10.5f },
        { "Telephone Hook", 1.0f },
        { "Radio Ghost", -2.5f },
        { "Stutter 1/16", 1.0f },
        { "Pumping Ooh", -3.5f },
        { "Neon Choir", 3.0f },
        { "Metal Throat", -1.0f },
        { "Bottle Spirits", 2.5f },
        { "Spring Chant", -4.5f },
        { "Granular Fog", 6.0f },
        { "Spectral Hybrid", 1.5f },
        { "Alien Radio", -7.0f },
        { "Wood Box Whisper", -14.5f },
        { "Reverse Cloud", 6.0f },
    };
    const auto it = trims.find (name);
    return it != trims.end() ? it->second : 0.0f;
}
} // namespace

//==============================================================================
PresetManager::PresetManager (MateoVocalProcessorAudioProcessor& p) : proc (p) {}

const juce::StringArray& PresetManager::categories()
{
    static const juce::StringArray c { "Ambient", "Cinematic", "Electronic", "Experimental" };
    return c;
}

juce::File PresetManager::getUserFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
        .getChildFile ("Mateo").getChildFile ("Vocal Processor").getChildFile ("Presets");
}

void PresetManager::refresh()
{
    entries.clear();
    const auto& f = factoryPresets();
    for (int i = 0; i < (int) f.size(); ++i)
        entries.push_back ({ f[(size_t) i].name, f[(size_t) i].category, true, i, {} });

    const auto folder = getUserFolder();
    if (folder.isDirectory())
    {
        auto files = folder.findChildFiles (juce::File::findFiles, false, "*.xml");
        files.sort();
        for (const auto& file : files)
        {
            juce::String cat = "User";
            if (auto xml = juce::XmlDocument::parse (file))
                cat = xml->getStringAttribute ("category", "User");
            entries.push_back ({ file.getFileNameWithoutExtension(), cat, false, -1, file });
        }
    }

    currentIndex = -1;
    for (int i = 0; i < (int) entries.size(); ++i)
        if (entries[(size_t) i].name == currentName) { currentIndex = i; break; }
}

void PresetManager::setCurrentName (const juce::String& n)
{
    currentName = n;
    refresh();
}

void PresetManager::resetAllParameters()
{
    for (auto* param : proc.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());
}

void PresetManager::applyFactory (int index)
{
    const auto& fp = factoryPresets()[(size_t) index];
    resetAllParameters();
    if (auto* out = proc.apvts.getParameter ("output"))
        out->setValueNotifyingHost (out->convertTo0to1 (factoryTrim (fp.name)));
    for (const auto& [id, value] : fp.values)
        if (auto* rp = proc.apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
    proc.selectSample (0, mvp::builtinId (fp.sampleA));
    proc.selectSample (1, mvp::builtinId (fp.sampleB));
}

void PresetManager::applyUser (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr) return;
    if (auto* stateXml = xml->getChildByName (proc.apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*stateXml);
        proc.apvts.replaceState (tree);
    }
    proc.selectSample (0, xml->getStringAttribute ("sampleA", mvp::builtinId ("Choir Aah")));
    proc.selectSample (1, xml->getStringAttribute ("sampleB", mvp::builtinId ("Choir Ooh")));
}

void PresetManager::load (int entryIndex)
{
    if (! juce::isPositiveAndBelow (entryIndex, (int) entries.size())) return;
    const auto e = entries[(size_t) entryIndex];
    if (e.factory) applyFactory (e.factoryIndex);
    else           applyUser (e.file);
    currentIndex = entryIndex;
    currentName = e.name;
    if (onPresetLoaded) onPresetLoaded();
}

void PresetManager::step (int direction)
{
    if (entries.empty()) refresh();
    if (entries.empty()) return;
    const int n = (int) entries.size();
    const int next = currentIndex < 0 ? 0 : ((currentIndex + direction) % n + n) % n;
    load (next);
}

bool PresetManager::saveUser (const juce::String& name, const juce::String& category)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;

    auto folder = getUserFolder();
    if (! folder.createDirectory()) return false;

    juce::XmlElement root ("MateoVocalProcessorPreset");
    root.setAttribute ("name", name.trim());
    root.setAttribute ("category", category);
    root.setAttribute ("sampleA", proc.getSampleId (0));
    root.setAttribute ("sampleB", proc.getSampleId (1));
    if (auto stateXml = proc.apvts.copyState().createXml())
        root.addChildElement (stateXml.release());

    const auto file = folder.getChildFile (clean + ".xml");
    if (! root.writeTo (file)) return false;

    currentName = clean;
    refresh();
    return true;
}

bool PresetManager::deleteUser (int entryIndex)
{
    if (! juce::isPositiveAndBelow (entryIndex, (int) entries.size())) return false;
    const auto e = entries[(size_t) entryIndex];
    if (e.factory) return false;
    const bool ok = e.file.deleteFile();
    refresh();
    return ok;
}
