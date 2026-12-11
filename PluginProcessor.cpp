#include "PluginProcessor.h"
#include "PluginEditor.h"

MateoVocalProcessorAudioProcessor::MateoVocalProcessorAudioProcessor()
   : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MateoVocalProcessor", mvp::createParameterLayout()),
      presets (*this)
{
    juce::PropertiesFile::Options opts;
    opts.applicationName = "Mateo Vocal Processor";
    opts.filenameSuffix = ".settings";
    opts.folderName = "Mateo";
    opts.osxLibrarySubFolder = "Application Support";
    settings = std::make_unique<juce::PropertiesFile> (opts);

    auto raw = [this] (const juce::String& id) { return apvts.getRawParameterValue (id); };
    for (int l = 0; l < 2; ++l)
    {
        auto r = [&] (const char* n) { return raw (mvp::lid (l, n)); };
        lp[l] = { r ("on"), r ("vol"), r ("mode"), r ("srcbpm"), r ("loop"), r ("start"), r ("end"), r ("ssr"),
                  r ("aar"), r ("cloud"), r ("attack"), r ("release"), r ("motion1"), r ("motion2"), r ("filter"),
                  r ("delay"), r ("reverb"), r ("tune") };
    }
    transform = raw ("transform");   blend = raw ("blend");         morph = raw ("morph");
    character = raw ("character");   drive = raw ("drive");         bright = raw ("bright");
    smooth = raw ("smooth");         chorus = raw ("chorus");       output = raw ("output");
    tfwet = raw ("tfwet");           tfdry = raw ("tfdry");         blendmotion = raw ("blendmotion");
    motionspeed = raw ("motionspeed"); delayrate = raw ("delayrate"); feedback = raw ("feedback");
    revtype = raw ("revtype");       revsize = raw ("revsize");     revdamp = raw ("revdamp");
    veltone = raw ("veltone");

    apvts.addParameterListener ("transform", this);

    rescanSampleFolder();
    selectSample (0, mvp::builtinId ("Choir Aah"));
    selectSample (1, mvp::builtinId ("Choir Ooh"));
    presets.refresh();
    startTimer (100);
}

MateoVocalProcessorAudioProcessor::~MateoVocalProcessorAudioProcessor()
{
    stopTimer();
    apvts.removeParameterListener ("transform", this);
}

//==============================================================================
void MateoVocalProcessorAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (engine.getLatency());
    for (int l = 0; l < 2; ++l)
        engine.setSample (l, layerSample[l]);
    {
        const juce::SpinLock::ScopedLockType sl (sampleLock);
        pendingDirty[0] = pendingDirty[1] = false;
    }
    engine.loadTransform (juce::roundToInt (transform->load()));
    transformDirty = false;
    prepared = true;
}

void MateoVocalProcessorAudioProcessor::releaseResources()
{
    engine.reset();
}

bool MateoVocalProcessorAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;

    return in == out;
}
Wysłano
Napisz wiadomość
Napisz wiadomość

    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void MateoVocalProcessorAudioProcessor::readParams (mvp::EngineParams& p) const noexcept
{
    auto b = [] (std::atomic<float>* a) { return a->load() > 0.5f; };
    auto i = [] (std::atomic<float>* a) { return juce::roundToInt (a->load()); };

    for (int l = 0; l < 2; ++l)
    {
        auto& d = p.layer[l];
        const auto& s = lp[l];
        d.on = b (s.on);            d.vol = s.vol->load();       d.mode = i (s.mode);
        d.srcBpm = s.srcbpm->load(); d.loop = b (s.loop);        d.start = s.start->load();
        d.end = s.end->load();      d.ssr = b (s.ssr);           d.aar = b (s.aar);
        d.cloud = b (s.cloud);      d.attack = s.attack->load(); d.release = s.release->load();
        d.motion1 = s.motion1->load(); d.motion2 = s.motion2->load(); d.filter = s.filter->load();
        d.delaySend = s.delay->load(); d.reverbSend = s.reverb->load(); d.tune = s.tune->load();
    }
    p.transform = i (transform);     p.blend = blend->load();      p.morph = morph->load();
    p.character = i (character);     p.drive = drive->load();      p.bright = bright->load();
    p.smooth = smooth->load();       p.chorus = chorus->load();    p.outputDb = output->load();
    p.tfWet = tfwet->load();         p.tfDry = tfdry->load();      p.blendMotion = blendmotion->load();
    p.motionSpeed = motionspeed->load(); p.delayRate = i (delayrate); p.feedback = feedback->load();
    p.revType = i (revtype);         p.revSize = revsize->load();  p.revDamp = revdamp->load();
    p.velTone = veltone->load();
}

void MateoVocalProcessorAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    {
        const juce::SpinLock::ScopedTryLockType tl (sampleLock);
        if (tl.isLocked())
            for (int l = 0; l < 2; ++l)
                if (pendingDirty[l])
                {
                    engine.setSample (l, pending[l]);
                    pendingDirty[l] = false;
                }
    }

    mvp::EngineParams p;
    readParams (p);
    p.bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                if (*bpm > 1.0) p.bpm = *bpm;

    engine.process (buffer, midi, p);
}

//==============================================================================
juce::AudioProcessorEditor* MateoVocalProcessorAudioProcessor::createEditor()
{
    return new MateoVocalProcessorAudioProcessorEditor (*this);
}

void MateoVocalProcessorAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("sampleA", getSampleId (0), nullptr);
    state.setProperty ("sampleB", getSampleId (1), nullptr);
    state.setProperty ("presetName", presets.getCurrentName(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void MateoVocalProcessorAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;

    auto tree = juce::ValueTree::fromXml (*xml);
    const auto a = tree.getProperty ("sampleA", mvp::builtinId ("Choir Aah")).toString();
    const auto b = tree.getProperty ("sampleB", mvp::builtinId ("Choir Ooh")).toString();
    const auto name = tree.getProperty ("presetName", "Init Clean Layers").toString();
    apvts.replaceState (tree);

    if (! selectSample (0, a)) selectSample (0, mvp::builtinId ("Choir Aah"));
    if (! selectSample (1, b)) selectSample (1, mvp::builtinId ("Choir Ooh"));
    presets.setCurrentName (name);
    transformDirty = true;
}

//==============================================================================
juce::StringArray MateoVocalProcessorAudioProcessor::getSampleIds() const
{
    juce::StringArray ids;
    for (auto* s : library->getItems()) ids.add (s->id);
    for (const auto& f : folderFiles) ids.add (f.getFullPathName());
    return ids;
}

juce::String MateoVocalProcessorAudioProcessor::getSampleId (int layer) const
{
    return layerSample[layer] != nullptr ? layerSample[layer]->id : juce::String();
}

juce::String MateoVocalProcessorAudioProcessor::getSampleName (int layer) const
{
    return layerSample[layer] != nullptr ? layerSample[layer]->name : juce::String ("(empty)");
}

void MateoVocalProcessorAudioProcessor::setLayerSample (int layer, mvp::SampleData::Ptr s)
{
    layerSample[layer] = s;
    pool.addIfNotAlreadyThere (s.get());
    {
        const juce::SpinLock::ScopedLockType sl (sampleLock);
        pending[layer] = s;
        pendingDirty[layer] = true;
    }
    ++sampleVersion;
}

bool MateoVocalProcessorAudioProcessor::selectSample (int layer, const juce::String& id)
{
    if (mvp::isBuiltinId (id))
    {
        if (auto s = library->find (id))
        {
            setLayerSample (layer, s);
            return true;
        }
        return false;
    }

    if (layerSample[1 - layer] != nullptr && layerSample[1 - layer]->id == id)
    {
        setLayerSample (layer, layerSample[1 - layer]);
        return true;
    }
    return loadSampleFile (layer, juce::File (id));
}

bool MateoVocalProcessorAudioProcessor::loadSampleFile (int layer, const juce::File& f)
{
    juce::String err;
    auto s = mvp::loadSampleFile (f, err);
    if (s == nullptr)
    {
        lastError = err;
        ++sampleVersion;
        return false;
    }
    lastError.clear();
    setLayerSample (layer, s);
    return true;
}

void MateoVocalProcessorAudioProcessor::stepSample (int layer, int direction)
{
    const auto ids = getSampleIds();
    if (ids.isEmpty()) return;
    int idx = ids.indexOf (getSampleId (layer));
    idx = idx < 0 ? 0 : ((idx + direction) % ids.size() + ids.size()) % ids.size();
    if (! selectSample (layer, ids[idx]))
        rescanSampleFolder();
}

juce::File MateoVocalProcessorAudioProcessor::getSampleFolder() const
{
    const auto def = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                         .getChildFile ("Mateo").getChildFile ("Vocal Processor").getChildFile ("Samples");
    return juce::File (settings->getValue ("sampleFolder", def.getFullPathName()));
}

void MateoVocalProcessorAudioProcessor::setSampleFolder (const juce::File& folder)
{
    settings->setValue ("sampleFolder", folder.getFullPathName());
    settings->saveIfNeeded();
    rescanSampleFolder();
}

void MateoVocalProcessorAudioProcessor::rescanSampleFolder()
{
    folderFiles.clear();
    const auto folder = getSampleFolder();
    if (! folder.isDirectory()) return;

    for (const auto& entry : juce::RangedDirectoryIterator (folder, true, "*", juce::File::findFiles))
    {
        const auto f = entry.getFile();
        if (mvp::isSupportedAudioFile (f))
            folderFiles.add (f);
        if (folderFiles.size() >= 2000) break;
    }
    struct Sorter
    {
        static int compareElements (const juce::File& a, const juce::File& b)
        {
            return a.getFullPathName().compareNatural (b.getFullPathName());
        }
    } sorter;
    folderFiles.sort (sorter);
    ++sampleVersion;
}

//==============================================================================
void MateoVocalProcessorAudioProcessor::parameterChanged (const juce::String& id, float)
{
    if (id == "transform")
        transformDirty = true;
}

void MateoVocalProcessorAudioProcessor::timerCallback()
{
    if (prepared && transformDirty.exchange (false))
        engine.loadTransform (juce::roundToInt (transform->load()));

    // free samples no longer used by any layer or voice
    for (int i = pool.size(); --i >= 0;)
        if (pool.getObjectPointerUnchecked (i)->getReferenceCount() == 1)
            pool.remove (i);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MateoVocalProcessorAudioProcessor();
}
