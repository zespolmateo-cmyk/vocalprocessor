// Offline checks: spectral mixer identity/latency, every factory preset rendered to WAV,
// transform IR sanity, and PNG snapshots of the editor.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/Transforms.h"

static void writeWav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream());
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), sr, 2, 24, {}, 0));
    if (w) { os.release(); w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
}

static void savePng (juce::Component& c, const juce::File& f)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
    f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat png;
    png.writeImageToStream (img, os);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? argv[1] : "/home/claude/test_out");
    outDir.createDirectory();
    const double sr = 48000.0;
    const int block = 512;
    int failures = 0;

    // ---------------------------------------------------------------- 1) spectral mixer
    {
        mvp::SpectralMixer mx;
        const int n = 8192;
        std::vector<float> a (n), b (n, 0.0f), oL (n), oR (n);
        juce::Random r (3);
        for (auto& x : a) x = r.nextFloat() * 2.0f - 1.0f;
        double ph = 0.0;
        mx.process (a.data(), a.data(), b.data(), b.data(), oL.data(), oR.data(), n, 0.0f, 0.0f, 0.0f, ph, 0.0);
        const int lat = mx.getLatency();
        double err = 0.0, ref = 0.0;
        for (int i = lat + 2048; i < n; ++i) { err += std::pow (oL[i] - a[i - lat], 2.0); ref += a[i - lat] * a[i - lat]; }
        const double snr = 10.0 * std::log10 (ref / juce::jmax (1e-20, err));
        std::printf ("SpectralMixer identity SNR (blend 0, morph 0, latency %d): %.1f dB\n", lat, snr);
        if (snr < 60.0) { std::printf ("  FAIL: mixer does not reconstruct\n"); ++failures; }
    }

    // ---------------------------------------------------------------- 2) transform IRs
    for (int t = 0; t < mvp::transformNames().size(); ++t)
    {
        auto ir = mvp::makeTransformIR (t, sr);
        bool finite = true;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < ir.getNumSamples(); ++i)
                if (! std::isfinite (ir.getSample (ch, i))) finite = false;
        std::printf ("IR %-14s len %6.2f s  peak %.3f  %s\n", mvp::transformNames()[t].toRawUTF8(),
                     ir.getNumSamples() / sr, ir.getMagnitude (0, ir.getNumSamples()), finite ? "ok" : "NaN!");
        if (! finite) ++failures;
    }

    // ---------------------------------------------------------------- 3) every preset
    MateoVocalProcessorAudioProcessor proc;
    proc.setPlayConfigDetails (0, 2, sr, block);
    proc.prepareToPlay (sr, block);
    proc.presets.refresh();

    const auto& entries = proc.presets.getEntries();
    std::printf ("\n%d presets\n", (int) entries.size());
    for (int e = 0; e < (int) entries.size(); ++e)
    {
        proc.presets.load (e);
        proc.engine.loadTransform (juce::roundToInt (proc.apvts.getRawParameterValue ("transform")->load()));
        proc.releaseResources();
        proc.prepareToPlay (sr, block);
        juce::Thread::sleep (60);   // let the convolution engine load the IR

        const int total = (int) (sr * 4.5);
        juce::AudioBuffer<float> out (2, total), buf (2, block);
        out.clear();
        for (int pos = 0; pos < total; pos += block)
        {
            const int n = juce::jmin (block, total - pos);
            buf.setSize (2, n, false, false, true);
            juce::MidiBuffer midi;
            if (pos == 0)
            {
                midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 10);
                midi.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 90), 12);
                midi.addEvent (juce::MidiMessage::noteOn (1, 67, (juce::uint8) 80), 14);
            }
            const int offAt = (int) (sr * 2.5);
            if (offAt >= pos && offAt < pos + n)
                for (int nn : { 60, 64, 67 })
                    midi.addEvent (juce::MidiMessage::noteOff (1, nn), offAt - pos);
            proc.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, buf, ch, 0, n);
        }

        bool finite = true;
        double sum = 0.0;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < total; ++i)
            {
                const float x = out.getSample (ch, i);
                if (! std::isfinite (x)) finite = false;
                sum += x * x;
            }
        const float peak = out.getMagnitude (0, total);
        const double rmsDb = 10.0 * std::log10 (sum / (2.0 * total) + 1e-20);
        const bool silent = peak < 1.0e-3f;
        std::printf ("%-2d %-22s %-12s peak %6.3f (%6.1f dBFS)  rms %6.1f dB  %s%s\n", e, entries[(size_t) e].name.toRawUTF8(),
                     entries[(size_t) e].category.toRawUTF8(), peak, juce::Decibels::gainToDecibels (peak, -120.0f), rmsDb,
                     finite ? "" : "NaN! ", silent ? "SILENT!" : "");
        if (! finite || silent) ++failures;
        writeWav (outDir.getChildFile (juce::String (e).paddedLeft ('0', 2) + "_" + entries[(size_t) e].name.replaceCharacter (' ', '_') + ".wav"), out, sr);
    }

    // ---------------------------------------------------------------- single notes for pitch check
    for (const int note : { 48, 60, 72 })
    {
        proc.presets.load (0);
        proc.releaseResources();
        proc.prepareToPlay (sr, block);
        const int total = (int) (sr * 2.0);
        juce::AudioBuffer<float> out (2, total), buf (2, block);
        for (int pos = 0; pos < total; pos += block)
        {
            const int n = juce::jmin (block, total - pos);
            buf.setSize (2, n, false, false, true);
            juce::MidiBuffer midi;
            if (pos == 0) midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
            proc.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, buf, ch, 0, n);
        }
        writeWav (outDir.getChildFile ("note_" + juce::String (note) + ".wav"), out, sr);
    }

    // ---------------------------------------------------------------- CPU: 16 notes, both layers
    for (const int cpuPreset : { 8, 0, -1 })
    {
        proc.presets.load (cpuPreset < 0 ? 0 : cpuPreset);
        const int notes = cpuPreset < 0 ? 0 : 16;
        proc.releaseResources();
        proc.prepareToPlay (sr, block);
        juce::Thread::sleep (100);
        juce::AudioBuffer<float> buf (2, block);
        const int blocks = (int) (sr * 10.0 / block);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < blocks; ++i)
        {
            juce::MidiBuffer midi;
            if (i == 0)
                for (int nn = 0; nn < notes; ++nn)
                    midi.addEvent (juce::MidiMessage::noteOn (1, 48 + nn * 2, (juce::uint8) 100), nn);
            proc.processBlock (buf, midi);
        }
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        std::printf ("CPU: preset %-18s %2d notes: %.1f %% of one core\n",
                     proc.presets.getCurrentName().toRawUTF8(), notes, ms / 100.0);
    }

    // ---------------------------------------------------------------- state save / restore + stress
    {
        proc.presets.load (17);   // Sync Phrase
        juce::MemoryBlock state;
        proc.getStateInformation (state);
        const auto refMode = proc.apvts.getRawParameterValue ("A_mode")->load();
        const auto refName = proc.presets.getCurrentName();
        proc.presets.load (3);
        proc.setStateInformation (state.getData(), (int) state.getSize());
        const bool ok = proc.apvts.getRawParameterValue ("A_mode")->load() == refMode
                        && proc.presets.getCurrentName() == refName
                        && proc.getSampleName (0) == "Chant Pulse";
        std::printf ("\nState save/restore: %s (%d bytes)\n", ok ? "ok" : "FAIL", (int) state.getSize());
        if (! ok) ++failures;

        // play while switching presets, samples and random parameter values every block
        juce::Random rr (99);
        juce::AudioBuffer<float> buf (2, block);
        bool finite = true;
        for (int i = 0; i < 1500; ++i)
        {
            juce::MidiBuffer midi;
            if (i % 7 == 0)  midi.addEvent (juce::MidiMessage::noteOn (1, 36 + rr.nextInt (60), (juce::uint8) (1 + rr.nextInt (127))), rr.nextInt (block));
            if (i % 11 == 0) midi.addEvent (juce::MidiMessage::noteOff (1, 36 + rr.nextInt (60)), rr.nextInt (block));
            if (i % 97 == 0) midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, rr.nextBool() ? 127 : 0), 0);
            if (i % 50 == 0) proc.presets.load (rr.nextInt ((int) proc.presets.getEntries().size()));
            if (i % 37 == 0) proc.stepSample (rr.nextInt (2), 1);
            if (i % 3 == 0)
            {
                auto params = proc.getParameters();
                auto* prm = params[rr.nextInt (params.size())];
                prm->setValueNotifyingHost (rr.nextFloat());
            }
            const int n = 32 + rr.nextInt (block - 32);
            buf.setSize (2, n, false, false, true);
            proc.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch)
                for (int k = 0; k < n; ++k)
                    if (! std::isfinite (buf.getSample (ch, k))) finite = false;
        }
        std::printf ("Stress (random params / presets / samples / sustain): %s\n", finite ? "ok" : "NaN!");
        if (! finite) ++failures;
        proc.releaseResources();
        proc.prepareToPlay (sr, block);
    }

    // ---------------------------------------------------------------- 4) UI snapshots
    proc.presets.load (1);
    {
        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        for (int i = 0; i < 60; ++i) { proc.processBlock (buf, midi); midi.clear(); }
    }
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    auto* editor = dynamic_cast<MateoVocalProcessorAudioProcessorEditor*> (ed.get());
    editor->showOverlay (0);
    savePng (*editor, outDir.getChildFile ("ui_main.png"));
    editor->showOverlay (1);
    savePng (*editor, outDir.getChildFile ("ui_advanced.png"));
    editor->showOverlay (2);
    savePng (*editor, outDir.getChildFile ("ui_presets.png"));
    ed.reset();

    std::printf ("\n%s (%d failures)\n", failures == 0 ? "ALL OK" : "PROBLEMS", failures);
    return failures == 0 ? 0 : 1;
}
