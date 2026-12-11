#include "Panels.h"
#include <map>

namespace mvp::ui
{
//==============================================================================
// LayerPanel
//==============================================================================
LayerPanel::LayerPanel (MateoVocalProcessorAudioProcessor& p, int l)
    : proc (p), layer (l), accent (l == 0 ? col::accentA : col::accentB),
      power (p.apvts, lid (l, "on"), l == 0 ? "LAYER A" : "LAYER B"),
      loop (p.apvts, lid (l, "loop"), "LOOP"),
      sampleSel (accent),
      wave (p.apvts, l, accent),
      ssr (p.apvts, lid (l, "ssr"), "SSR"),
      aar (p.apvts, lid (l, "aar"), "AAR"),
      cloud (p.apvts, lid (l, "cloud"), "CLOUD"),
      env (p.apvts, l, accent),
      vol (p.apvts, lid (l, "vol"), "VOLUME", accent),
      tune (p.apvts, lid (l, "tune"), "TUNE", accent, true),
      srcBpm (p.apvts, lid (l, "srcbpm"), "SRC BPM", accent),
      attack (p.apvts, lid (l, "attack"), "ATTACK", accent),
      release (p.apvts, lid (l, "release"), "RELEASE", accent),
      motion1 (p.apvts, lid (l, "motion1"), "MOTION 1", accent),
      motion2 (p.apvts, lid (l, "motion2"), "MOTION 2", accent),
      filter (p.apvts, lid (l, "filter"), "FILTER", accent, true),
      delay (p.apvts, lid (l, "delay"), "DELAY", accent),
      reverb (p.apvts, lid (l, "reverb"), "REVERB", accent)
{
    power.ledColour = accent;
    power.fontSize = 13.0f;

    mode.addItemList (modeNames(), 1);
    mode.setTooltip ("Free = original speed, Sync = time-stretch to host tempo (uses SRC BPM), Lock = region length in bars");
    modeAtt = std::make_unique<APVTS::ComboBoxAttachment> (p.apvts, lid (l, "mode"), mode);

    ssr.setTooltip ("Sample Start Random: shifts the start point by up to +-2.5 % per note");
    aar.setTooltip ("Attack Automation Random: varies the attack by +-30 ms per note");
    cloud.setTooltip ("Cloud: drifting 50-200 ms micro-loop for granular textures");
    loadBtn.setTooltip ("Load an audio file (WAV, AIFF, MP3, FLAC, OGG)");
    loadBtn.fontSize = 16.0f;

    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &power, &mode, &loop, &sampleSel, &loadBtn, &wave, &ssr, &aar, &cloud, &env,
             &vol, &tune, &srcBpm, &attack, &release, &motion1, &motion2, &filter, &delay, &reverb })
        addAndMakeVisible (c);

    sampleSel.onPrev = [this] { proc.stepSample (layer, -1); };
    sampleSel.onNext = [this] { proc.stepSample (layer, 1); };
    sampleSel.onClick = [this] { showSampleMenu(); };
    loadBtn.onClick = [this] { browseForFile(); };
    wave.onFileDropped = [this] (const juce::File& f) { proc.loadSampleFile (layer, f); };

    refreshSample();
}

void LayerPanel::refreshSample()
{
    sampleSel.setText (proc.getSampleName (layer));
    wave.setSample (proc.getSample (layer));
}

void LayerPanel::showSampleMenu()
{
    juce::PopupMenu menu, builtin, folderMenu;
    const auto current = proc.getSampleId (layer);
    const auto& items = proc.getLibrary().getItems();
    for (int i = 0; i < items.size(); ++i)
        builtin.addItem (1 + i, items[i]->name, true, items[i]->id == current);
    menu.addSectionHeader ("SOURCES");
    menu.addSubMenu ("Built-in voices", builtin);

    const auto& files = proc.getFolderFiles();
    const auto root = proc.getSampleFolder();
    if (files.isEmpty())
        folderMenu.addItem (-1, "(no audio files in the sample folder)", false);
    else
    {
        std::map<juce::String, juce::PopupMenu> groups;
        std::vector<juce::String> order;
        for (int i = 0; i < files.size(); ++i)
        {
            const auto parent = files[i].getParentDirectory();
            const juce::String key = parent == root ? juce::String() : parent.getRelativePathFrom (root);
            if (groups.find (key) == groups.end()) order.push_back (key);
            groups[key].addItem (1000 + i, files[i].getFileNameWithoutExtension(), true,
                                 files[i].getFullPathName() == current);
        }
        for (const auto& key : order)
        {
            if (key.isEmpty())
            {
                for (juce::PopupMenu::MenuItemIterator it (groups[key]); it.next();)
                    folderMenu.addItem (it.getItem());
            }
            else
                folderMenu.addSubMenu (key, groups[key]);
        }
    }
    menu.addSubMenu ("Sample folder", folderMenu);
    menu.addSeparator();
    menu.addItem (9001, "Load audio file...");
    menu.addItem (9002, "Open sample folder");
    menu.addItem (9003, "Rescan sample folder");

    juce::Component::SafePointer<LayerPanel> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&sampleSel), [safe] (int r)
    {
        if (safe == nullptr || r <= 0) return;
        auto& pr = safe->proc;
        const int l = safe->layer;
        if (r >= 1 && r < 1000)
        {
            const auto& its = pr.getLibrary().getItems();
            if (r - 1 < its.size()) pr.selectSample (l, its[r - 1]->id);
        }
        else if (r >= 1000 && r < 9000)
        {
            const auto& fs = pr.getFolderFiles();
            if (r - 1000 < fs.size()) pr.loadSampleFile (l, fs[r - 1000]);
        }
        else if (r == 9001) safe->browseForFile();
        else if (r == 9002)
        {
            auto f = pr.getSampleFolder();
            f.createDirectory();
            f.startAsProcess();
        }
        else if (r == 9003) pr.rescanSampleFolder();
    });
}

void LayerPanel::browseForFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Load audio into Layer " + juce::String (layer == 0 ? "A" : "B"),
                                                   proc.getSampleFolder(), "*.wav;*.aif;*.aiff;*.mp3;*.flac;*.ogg");
    juce::Component::SafePointer<LayerPanel> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr) return;
                              const auto f = fc.getResult();
                              if (f.existsAsFile()) safe->proc.loadSampleFile (safe->layer, f);
                          });
}

void LayerPanel::resized()
{
    auto r = getLocalBounds().reduced (12);
    r.removeFromTop (4);

    auto row = r.removeFromTop (28);
    power.setBounds (row.removeFromLeft (112));
    loop.setBounds (row.removeFromRight (76));
    row.removeFromRight (6);
    row.removeFromLeft (8);
    mode.setBounds (row);

    r.removeFromTop (8);
    row = r.removeFromTop (30);
    loadBtn.setBounds (row.removeFromRight (34));
    row.removeFromRight (6);
    sampleSel.setBounds (row);
    r.removeFromTop (8);

    const int knobRowH = 96;
    auto k2 = r.removeFromBottom (knobRowH);
    knobCaption2 = r.removeFromBottom (18);
    r.removeFromBottom (10);
    auto k1 = r.removeFromBottom (knobRowH);
    knobCaption1 = r.removeFromBottom (18);
    r.removeFromBottom (6);
    auto envR = r.removeFromBottom (66);
    envCaption = {};
    r.removeFromBottom (8);
    auto rnd = r.removeFromBottom (28);
    r.removeFromBottom (8);
    wave.setBounds (r);
    env.setBounds (envR);

    const int bw = (rnd.getWidth() - 12) / 3;
    ssr.setBounds (rnd.removeFromLeft (bw));
    rnd.removeFromLeft (6);
    aar.setBounds (rnd.removeFromLeft (bw));
    rnd.removeFromLeft (6);
    cloud.setBounds (rnd);

    const auto placeRow = [] (juce::Rectangle<int> area, std::initializer_list<Knob*> knobs)
    {
        const int w = area.getWidth() / (int) knobs.size();
        for (auto* k : knobs) k->setBounds (area.removeFromLeft (w));
    };
    placeRow (k1, { &vol, &tune, &srcBpm, &attack, &release });
    placeRow (k2, { &motion1, &motion2, &filter, &delay, &reverb });
}

void LayerPanel::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    drawRecess (g, b, 8.0f);
    g.setColour (accent.withAlpha (0.85f));
    g.fillRoundedRectangle (b.reduced (14.0f, 0.0f).withHeight (3.0f).translated (0.0f, 3.0f), 1.5f);

    drawEngraved (g, "SOURCE  /  ENVELOPE", knobCaption1, juce::Justification::centred, 11.0f, col::creamDim);
    drawEngraved (g, "LAYER FX", knobCaption2, juce::Justification::centred, 11.0f, col::creamDim);
    g.setColour (col::cream.withAlpha (0.12f));
    for (auto cap : { knobCaption1, knobCaption2 })
    {
        const int y = cap.getCentreY();
        g.drawHorizontalLine (y, (float) cap.getX() + 4.0f, (float) cap.getCentreX() - 80.0f);
        g.drawHorizontalLine (y, (float) cap.getCentreX() + 80.0f, (float) cap.getRight() - 4.0f);
    }
}

//==============================================================================
// CenterPanel
//==============================================================================
CenterPanel::CenterPanel (MateoVocalProcessorAudioProcessor& p)
    : proc (p),
      orb (p.apvts),
      character (p.apvts, "character", { "NEUTR", "SILK", "DARK", "EDGY" }),
      drive (p.apvts, "drive", "DRIVE", col::accentC),
      bright (p.apvts, "bright", "BRIGHT", col::accentC),
      smooth (p.apvts, "smooth", "SMOOTH", col::accentC),
      chorus (p.apvts, "chorus", "CHORUS", col::accentC),
      output (p.apvts, "output", "OUTPUT", col::accentC)
{
    transformAtt = std::make_unique<juce::ParameterAttachment> (*p.apvts.getParameter ("transform"), [this] (float v)
    {
        transformIndex = juce::jlimit (0, transformNames().size() - 1, juce::roundToInt (v));
        transformSel.setText (transformNames()[transformIndex]);
    });
    transformAtt->sendInitialUpdate();

    const int n = transformNames().size();
    transformSel.onPrev = [this, n] { setTransform ((transformIndex + n - 1) % n); };
    transformSel.onNext = [this, n] { setTransform ((transformIndex + 1) % n); };
    transformSel.onClick = [this]
    {
        juce::PopupMenu m;
        for (int i = 0; i < transformNames().size(); ++i)
            m.addItem (1 + i, transformNames()[i], true, i == transformIndex);
        juce::Component::SafePointer<CenterPanel> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&transformSel), [safe] (int r)
        {
            if (safe != nullptr && r > 0) safe->setTransform (r - 1);
        });
    };

    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &transformSel, &orb, &character, &drive, &bright, &smooth, &chorus, &output, &meter })
        addAndMakeVisible (c);
}

void CenterPanel::setTransform (int idx)
{
    transformAtt->setValueAsCompleteGesture ((float) idx);
}

void CenterPanel::tick()
{
    orb.animate (proc.engine.layerLevel[0].load(), proc.engine.layerLevel[1].load(), proc.engine.blendNow.load());
    meter.setLevels (proc.engine.outLevel[0].load(), proc.engine.outLevel[1].load());
}

void CenterPanel::resized()
{
    auto r = getLocalBounds().reduced (12);
    r.removeFromTop (6);
    capTransform = r.removeFromTop (16);
    r.removeFromTop (4);
    transformSel.setBounds (r.removeFromTop (30).withSizeKeepingCentre (300, 30));
    r.removeFromTop (6);

    meter.setBounds (r.removeFromBottom (16).reduced (20, 0));
    r.removeFromBottom (6);
    auto knobs = r.removeFromBottom (96);
    capMaster = r.removeFromBottom (18);
    r.removeFromBottom (6);
    character.setBounds (r.removeFromBottom (28).reduced (6, 0));
    capCharacter = r.removeFromBottom (20);
    r.removeFromBottom (2);
    orb.setBounds (r);

    const int w = knobs.getWidth() / 5;
    for (auto* k : { &drive, &bright, &smooth, &chorus, &output })
        k->setBounds (knobs.removeFromLeft (w));
}

void CenterPanel::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    drawRecess (g, b, 8.0f);
    g.setColour (col::accentC.withAlpha (0.85f));
    g.fillRoundedRectangle (b.reduced (14.0f, 0.0f).withHeight (3.0f).translated (0.0f, 3.0f), 1.5f);
    drawEngraved (g, "TRANSFORMS", capTransform, juce::Justification::centred, 12.0f);
    drawEngraved (g, "CHARACTER", capCharacter, juce::Justification::centred, 11.0f, col::creamDim);
    drawEngraved (g, "MASTER", capMaster, juce::Justification::centred, 11.0f, col::creamDim);
}

//==============================================================================
// AdvancedPanel
//==============================================================================
AdvancedPanel::AdvancedPanel (MateoVocalProcessorAudioProcessor& p)
    : proc (p),
      wet (p.apvts, "tfwet", "WET", col::accentC),
      dry (p.apvts, "tfdry", "DRY", col::accentC),
      blendMotion (p.apvts, "blendmotion", "BLEND MOTION", col::accentC),
      motionSpeed (p.apvts, "motionspeed", "MOTION SPEED", col::accentC),
      feedback (p.apvts, "feedback", "FEEDBACK", col::accentC),
      revSize (p.apvts, "revsize", "SIZE", col::accentC),
      revDamp (p.apvts, "revdamp", "DAMPING", col::accentC),
      velTone (p.apvts, "veltone", "VELOCITY TONE", col::accentC),
      revType (p.apvts, "revtype", { "ROOM", "HALL" })
{
    delayRate.addItemList (delayRateNames(), 1);
    delayRateAtt = std::make_unique<APVTS::ComboBoxAttachment> (p.apvts, "delayrate", delayRate);

    folderLabel.setFont (font (12.0f, false));
    folderLabel.setColour (juce::Label::textColourId, col::cream);
    folderLabel.setJustificationType (juce::Justification::centredLeft);

    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &wet, &dry, &blendMotion, &motionSpeed, &feedback, &revSize, &revDamp, &velTone, &delayRate, &revType,
             &folderLabel, &changeFolder, &rescan, &openFolder, &close })
        addAndMakeVisible (c);

    close.onClick = [this] { if (onClose) onClose(); };
    rescan.onClick = [this] { proc.rescanSampleFolder(); refreshFolder(); };
    openFolder.onClick = [this]
    {
        auto f = proc.getSampleFolder();
        f.createDirectory();
        f.startAsProcess();
    };
    changeFolder.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Choose the sample folder", proc.getSampleFolder());
        juce::Component::SafePointer<AdvancedPanel> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                              [safe] (const juce::FileChooser& fc)
                              {
                                  if (safe == nullptr) return;
                                  const auto f = fc.getResult();
                                  if (f.isDirectory())
                                  {
                                      safe->proc.setSampleFolder (f);
                                      safe->refreshFolder();
                                  }
                              });
    };
    refreshFolder();
}

void AdvancedPanel::refreshFolder()
{
    folderLabel.setText (proc.getSampleFolder().getFullPathName() + "   (" + juce::String (proc.getFolderFiles().size())
                             + " files)", juce::dontSendNotification);
}

void AdvancedPanel::mouseUp (const juce::MouseEvent& e)
{
    if (! panel.contains (e.getPosition()) && onClose) onClose();
}

void AdvancedPanel::resized()
{
    panel = getLocalBounds().withSizeKeepingCentre (900, 420);
    auto r = panel.reduced (20);
    auto title = r.removeFromTop (32);
    close.setBounds (title.removeFromRight (90).reduced (0, 2));
    r.removeFromTop (10);

    auto take = [] (juce::Rectangle<int>& row, int w)
    {
        auto s = row.removeFromLeft (w);
        row.removeFromLeft (12);
        return s;
    };
    auto content = [] (juce::Rectangle<int> sec) { return sec.withTrimmedTop (24).reduced (8, 4); };

    auto row1 = r.removeFromTop (160);
    secTransformer = take (row1, 196);
    secMotion = take (row1, 196);
    secDelay = take (row1, 196);
    secReverb = row1;

    auto c = content (secTransformer);
    wet.setBounds (c.removeFromLeft (c.getWidth() / 2));
    dry.setBounds (c);
    c = content (secMotion);
    blendMotion.setBounds (c.removeFromLeft (c.getWidth() / 2));
    motionSpeed.setBounds (c);
    c = content (secDelay);
    delayRate.setBounds (c.removeFromLeft (c.getWidth() / 2).withSizeKeepingCentre (80, 28));
    feedback.setBounds (c);
    c = content (secReverb);
    revType.setBounds (c.removeFromTop (28).reduced (6, 0));
    c.removeFromTop (4);
    revSize.setBounds (c.removeFromLeft (c.getWidth() / 2));
    revDamp.setBounds (c);

    r.removeFromTop (14);
    auto row2 = r.removeFromTop (140);
    secPlay = take (row2, 196);
    secSamples = row2;
    velTone.setBounds (content (secPlay).withSizeKeepingCentre (110, 110));

    c = content (secSamples);
    c.removeFromTop (6);
    folderLabel.setBounds (c.removeFromTop (26));
    c.removeFromTop (8);
    auto btns = c.removeFromTop (30);
    changeFolder.setBounds (btns.removeFromLeft (120));
    btns.removeFromLeft (8);
    rescan.setBounds (btns.removeFromLeft (100));
    btns.removeFromLeft (8);
    openFolder.setBounds (btns.removeFromLeft (90));
}

void AdvancedPanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.62f));
    const auto pb = panel.toFloat();
    for (int i = 10; i > 0; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.06f));
        g.fillRoundedRectangle (pb.expanded ((float) i).translated (0.0f, 4.0f), 12.0f);
    }
    g.setGradientFill (juce::ColourGradient (col::redTop, pb.getX(), pb.getY(), col::redBottom, pb.getX(), pb.getBottom(), false));
    g.fillRoundedRectangle (pb, 10.0f);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawRoundedRectangle (pb, 10.0f, 1.5f);

    drawEngraved (g, "ADVANCED SETTINGS", panel.reduced (24, 20).withHeight (32), juce::Justification::centredLeft, 17.0f);

    const auto section = [&] (juce::Rectangle<int> s, const juce::String& title)
    {
        drawRecess (g, s.toFloat(), 6.0f);
        drawEngraved (g, title, s.withHeight (24), juce::Justification::centred, 11.5f, col::creamDim);
    };
    section (secTransformer, "TRANSFORMER");
    section (secMotion, "MOTION");
    section (secDelay, "DELAY (BPM SYNC)");
    section (secReverb, "GLOBAL REVERB");
    section (secPlay, "PLAYING");
    section (secSamples, "SAMPLE FOLDER");

    g.setFont (font (11.0f, false));
    g.setColour (col::creamDim.withAlpha (0.8f));
    g.drawText ("Put WAV / AIFF / MP3 / FLAC / OGG files (sub-folders too) here - the < > arrows on each layer step through them.",
                secSamples.reduced (14, 10).removeFromBottom (18), juce::Justification::centredLeft, true);
}

//==============================================================================
// PresetBrowser
//==============================================================================
PresetBrowser::PresetBrowser (MateoVocalProcessorAudioProcessor& p) : proc (p)
{
    addAndMakeVisible (factoryTab);
    addAndMakeVisible (userTab);
    factoryTab.onClick = [this] { showFactory = true; category = "All"; rebuild(); };
    userTab.onClick = [this] { showFactory = false; category = "All"; proc.presets.refresh(); rebuild(); };

    juce::StringArray cats { "All" };
    cats.addArray (PresetManager::categories());
    for (const auto& c : cats)
    {
        auto* b = catButtons.add (new LedButton (c.toUpperCase()));
        b->getProperties().set ("category", c);
        b->onClick = [this, c] { category = c; rebuild(); };
        addAndMakeVisible (b);
    }

    list.setModel (this);
    list.setRowHeight (28);
    list.setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (list);

    nameEditor.setFont (font (14.0f, false));
    nameEditor.setTextToShowWhenEmpty ("New preset name", col::creamDim.withAlpha (0.6f));
    nameEditor.setIndents (8, 6);
    nameEditor.onReturnKey = [this] { saveBtn.triggerClick(); };
    addAndMakeVisible (nameEditor);

    categoryBox.addItemList (PresetManager::categories(), 1);
    categoryBox.setSelectedId (1, juce::dontSendNotification);
    addAndMakeVisible (categoryBox);

    for (auto* b : { &saveBtn, &loadBtn, &deleteBtn, &closeBtn })
        addAndMakeVisible (b);

    saveBtn.onClick = [this]
    {
        const auto name = nameEditor.getText().trim();
        if (name.isEmpty()) { nameEditor.grabKeyboardFocus(); return; }
        if (proc.presets.saveUser (name, categoryBox.getText()))
        {
            showFactory = false;
            category = "All";
            rebuild();
            if (onLoaded) onLoaded();
        }
    };
    loadBtn.onClick = [this] { loadSelected(); };
    deleteBtn.onClick = [this]
    {
        const int row = list.getSelectedRow();
        if (! juce::isPositiveAndBelow (row, (int) visible.size())) return;
        const int idx = visible[(size_t) row];
        const auto name = proc.presets.getEntries()[(size_t) idx].name;
        juce::Component::SafePointer<PresetBrowser> safe (this);
        juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                          .withIconType (juce::MessageBoxIconType::QuestionIcon)
                                          .withTitle ("Delete preset")
                                          .withMessage ("Delete \"" + name + "\"?")
                                          .withButton ("Delete")
                                          .withButton ("Cancel")
                                          .withAssociatedComponent (this),
                                      [safe, idx] (int result)
                                      {
                                          if (safe == nullptr || result != 1) return;
                                          safe->proc.presets.deleteUser (idx);
                                          safe->rebuild();
                                      });
    };
    closeBtn.onClick = [this] { if (onClose) onClose(); };
}

void PresetBrowser::open (bool focusSave)
{
    proc.presets.refresh();
    const int cur = proc.presets.getCurrentIndex();
    if (juce::isPositiveAndBelow (cur, (int) proc.presets.getEntries().size()))
        showFactory = proc.presets.getEntries()[(size_t) cur].factory;
    category = "All";
    rebuild();
    setVisible (true);
    toFront (true);
    if (focusSave)
    {
        nameEditor.setText (proc.presets.getCurrentName(), false);
        nameEditor.selectAll();
        nameEditor.grabKeyboardFocus();
    }
}

void PresetBrowser::rebuild()
{
    visible.clear();
    const auto& e = proc.presets.getEntries();
    for (int i = 0; i < (int) e.size(); ++i)
        if (e[(size_t) i].factory == showFactory && (category == "All" || e[(size_t) i].category == category))
            visible.push_back (i);

    factoryTab.setToggleState (showFactory, juce::dontSendNotification);
    userTab.setToggleState (! showFactory, juce::dontSendNotification);
    for (auto* b : catButtons)
        b->setToggleState (b->getProperties()["category"].toString() == category, juce::dontSendNotification);
    deleteBtn.setEnabled (! showFactory);
    deleteBtn.setAlpha (showFactory ? 0.4f : 1.0f);

    list.updateContent();
    list.deselectAllRows();
    const int cur = proc.presets.getCurrentIndex();
    for (int r = 0; r < (int) visible.size(); ++r)
        if (visible[(size_t) r] == cur)
        {
            list.selectRow (r, false, true);
            list.scrollToEnsureRowIsOnscreen (r);
        }
    repaint();
}

void PresetBrowser::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (! juce::isPositiveAndBelow (row, (int) visible.size())) return;
    const int idx = visible[(size_t) row];
    const auto& e = proc.presets.getEntries()[(size_t) idx];
    const auto r = juce::Rectangle<int> (0, 0, w, h).reduced (2, 1);

    if (selected)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xFFB3232D), 0, 0, juce::Colour (0xFF6A0C13), 0, (float) h, false));
        g.fillRoundedRectangle (r.toFloat(), 4.0f);
    }
    else if (row % 2 == 0)
    {
        g.setColour (juce::Colours::white.withAlpha (0.03f));
        g.fillRoundedRectangle (r.toFloat(), 4.0f);
    }

    const bool current = idx == proc.presets.getCurrentIndex();
    if (current)
    {
        g.setColour (col::ledOn);
        g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ 14.0f, (float) h * 0.5f }));
    }
    g.setFont (font (14.0f, current));
    g.setColour (col::cream);
    g.drawText (e.name, r.withTrimmedLeft (24), juce::Justification::centredLeft, true);
    g.setFont (font (11.0f, false));
    g.setColour (col::creamDim.withAlpha (0.8f));
    g.drawText (e.category.toUpperCase(), r.withTrimmedRight (10), juce::Justification::centredRight, false);
}

void PresetBrowser::listBoxItemDoubleClicked (int, const juce::MouseEvent&)
{
    loadSelected();
}

void PresetBrowser::selectedRowsChanged (int) {}

void PresetBrowser::loadSelected()
{
    const int row = list.getSelectedRow();
    if (! juce::isPositiveAndBelow (row, (int) visible.size())) return;
    proc.presets.load (visible[(size_t) row]);
    list.repaint();
    if (onLoaded) onLoaded();
}

void PresetBrowser::mouseUp (const juce::MouseEvent& e)
{
    if (! panel.contains (e.getPosition()) && onClose) onClose();
}

void PresetBrowser::resized()
{
    panel = getLocalBounds().withSizeKeepingCentre (780, 560);
    auto r = panel.reduced (20);
    auto title = r.removeFromTop (32);
    closeBtn.setBounds (title.removeFromRight (90).reduced (0, 2));
    r.removeFromTop (10);

    auto tabs = r.removeFromTop (30);
    factoryTab.setBounds (tabs.removeFromLeft (130));
    tabs.removeFromLeft (8);
    userTab.setBounds (tabs.removeFromLeft (130));
    r.removeFromTop (8);

    auto cats = r.removeFromTop (28);
    const int cw = (cats.getWidth() - 4 * 6) / juce::jmax (1, catButtons.size());
    for (auto* b : catButtons)
    {
        b->setBounds (cats.removeFromLeft (cw));
        cats.removeFromLeft (6);
    }
    r.removeFromTop (10);

    auto bottom2 = r.removeFromBottom (32);
    r.removeFromBottom (8);
    auto bottom1 = r.removeFromBottom (32);
    r.removeFromBottom (10);
    list.setBounds (r.reduced (4));

    saveBtn.setBounds (bottom1.removeFromRight (110));
    bottom1.removeFromRight (8);
    categoryBox.setBounds (bottom1.removeFromRight (150));
    bottom1.removeFromRight (8);
    nameEditor.setBounds (bottom1);

    loadBtn.setBounds (bottom2.removeFromLeft (110));
    bottom2.removeFromLeft (8);
    deleteBtn.setBounds (bottom2.removeFromLeft (110));
}

void PresetBrowser::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.62f));
    const auto pb = panel.toFloat();
    for (int i = 10; i > 0; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.06f));
        g.fillRoundedRectangle (pb.expanded ((float) i).translated (0.0f, 4.0f), 12.0f);
    }
    g.setGradientFill (juce::ColourGradient (col::redTop, pb.getX(), pb.getY(), col::redBottom, pb.getX(), pb.getBottom(), false));
    g.fillRoundedRectangle (pb, 10.0f);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawRoundedRectangle (pb, 10.0f, 1.5f);
    drawEngraved (g, "PRESETS", panel.reduced (24, 20).withHeight (32), juce::Justification::centredLeft, 17.0f);
    drawGlass (g, list.getBounds().toFloat().expanded (4.0f), 6.0f);
}
} // namespace mvp::ui
