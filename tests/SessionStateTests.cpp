// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Session save and restore of the sample (getStateInformation / setStateInformation).

    Embedded sample (the <Sample flac="..."> text, up to about 13 MB):
      - after a session is loaded, the processor's parameter tree (apvts.state) no longer
        holds the Pattern, Chop or Sample child, so the text isn't kept there;
      - saving that session again gives the same bytes, and they restore the same sample
        and parameters;
      - the text is encoded at most once per sample: re-saving a loaded session encodes
        nothing, and saving a file-loaded sample twice encodes it once.

    Sample saved by path (too large to embed): the file at the path is never opened (v1.16.1), so
    the sample shows as missing, the pad plays, and saving keeps the reference.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target SessionStateTests
    Run the resulting SessionStateTests executable; it exits non-zero on failure.
*/
#include "plugin/NeonSynthProcessor.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <functional>

namespace
{
    int failures = 0;

    void check (bool condition, const char* what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what);
        if (! condition)
            ++failures;
    }

    void setParameter (juce::AudioProcessor& p, const juce::String& id, float value)
    {
        for (auto* param : p.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param); ranged != nullptr && ranged->getParameterID() == id)
                ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
    }

    /** Every parameter's normalised value, in layout order. */
    std::vector<float> parameterValues (juce::AudioProcessor& p)
    {
        std::vector<float> values;
        for (auto* param : p.getParameters())
            values.push_back (param->getValue());
        return values;
    }

    /** A mono 24-bit WAV: noise (incompressible, so its FLAC is about as large as it gets) plus a tone. */
    void writeWav (const juce::File& file, double seconds, juce::int64 seed)
    {
        file.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream> (file);
        auto writer = wav.createWriterFor (out, juce::AudioFormatWriterOptions{}.withSampleRate (48000.0).withNumChannels (1).withBitsPerSample (24));

        juce::Random random (seed);
        juce::AudioBuffer<float> b (1, (int) (seconds * 48000.0));
        for (int i = 0; i < b.getNumSamples(); ++i)
            b.setSample (0, i, 0.3f * (random.nextFloat() * 2.0f - 1.0f)
                               + 0.3f * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * i / 48000.0));
        writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    }

    juce::String currentHash (const NeonSynthProcessor& p)
    {
        return p.withCurrentSample ([] (const SampleData* s) { return s != nullptr ? s->getHash() : juce::String(); });
    }

    juce::MemoryBlock save (NeonSynthProcessor& p)
    {
        juce::MemoryBlock block;
        p.getStateInformation (block);
        return block;
    }

    void load (NeonSynthProcessor& p, const juce::MemoryBlock& state)
    {
        p.setStateInformation (state.getData(), (int) state.getSize());
    }

    /** The state with the sample's embedded copy removed: what a session with a sample too large to embed looks like. */
    juce::MemoryBlock withoutEmbeddedCopy (const juce::MemoryBlock& state)
    {
        auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
        if (auto* sample = xml->getChildByName ("Sample"))
            sample->removeAttribute ("flac");
        juce::MemoryBlock out;
        juce::AudioProcessor::copyXmlToBinary (*xml, out);
        return out;
    }

    double millisecondsFor (const std::function<void()>& fn)
    {
        const auto start = juce::Time::getMillisecondCounterHiRes();
        fn();
        return juce::Time::getMillisecondCounterHiRes() - start;
    }

    //==========================================================================
    // Sessions saved by earlier releases (tests/fixtures/state). Each fixture is the XML that
    // release's getStateInformation() wrote; the test wraps it the way JUCE stores it.
    juce::MemoryBlock fixture (const juce::String& name)
    {
        const auto file = juce::File (NEONSYNTH_TESTS_DIR).getChildFile ("fixtures/state").getChildFile (name);
        juce::MemoryBlock block;
        if (auto xml = juce::XmlDocument::parse (file))
            juce::AudioProcessor::copyXmlToBinary (*xml, block);
        return block;
    }

    float plainValue (NeonSynthProcessor& p, const juce::String& id)
    {
        return p.getAPVTS().getRawParameterValue (id)->load();
    }

    /** Renders two seconds of a chord, stereo, and returns it (the fixed note sequence of the checks). */
    juce::AudioBuffer<float> renderChord (NeonSynthProcessor& p)
    {
        p.setRateAndBufferSizeDetails (48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> all (2, 48000 * 2), block (2, 512);
        all.clear();
        for (int start = 0; start + 512 <= all.getNumSamples(); start += 512)
        {
            juce::MidiBuffer midi;
            if (start == 0)
                for (int note : { 48, 55, 64 })
                    midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
            if (start == 512 * 120)
                for (int note : { 48, 55, 64 })
                    midi.addEvent (juce::MidiMessage::noteOff (1, note), 0);
            block.clear();
            p.processBlock (block, midi);
            for (int ch = 0; ch < 2; ++ch)
                all.copyFrom (ch, start, block, ch, 0, 512);
        }
        p.releaseResources();
        return all;
    }

    bool finiteAndAudible (const juce::AudioBuffer<float>& b)
    {
        float peak = 0.0f;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                const float x = b.getSample (ch, i);
                if (! std::isfinite (x))
                    return false;
                peak = juce::jmax (peak, std::abs (x));
            }
        return peak > 0.01f;
    }

    bool identical (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
    {
        for (int ch = 0; ch < 2; ++ch)
            if (std::memcmp (a.getReadPointer (ch), b.getReadPointer (ch), sizeof (float) * (size_t) a.getNumSamples()) != 0)
                return false;
        return true;
    }
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    std::setvbuf (stdout, nullptr, _IONBF, 0);   // a crash still shows the checks before it

    // SessionStateTests --write-fixture FILE: saves the session the fixtures are cut from (see
    // tests/fixtures/state/README.md). Run it only to make a fixture for a new state format.
    if (argc > 2 && juce::String (argv[1]) == "--write-fixture")
    {
        const auto wav = juce::File::createTempFile (".wav");
        writeWav (wav, 0.25, 7);
        NeonSynthProcessor p;
        juce::String error;
        if (! p.loadSampleFile (wav, error))
            return 1;
        setParameter (p, "waveform", 3.0f);      // Sawtooth
        setParameter (p, "cutoff", 900.0f);
        setParameter (p, "filterEnabled", 1.0f);
        setParameter (p, "attack", 0.05f);
        setParameter (p, "release", 0.4f);
        setParameter (p, "gain", -3.0f);
        setParameter (p, "width", 0.2f);
        setParameter (p, "seqTempo", 100.0f);
        setParameter (p, "smpRoot", 57.0f);
        setParameter (p, "chopOvertone", 50.0f);
        for (int i = 0; i < StepSequencer::numSteps; ++i)
            p.setSequencerStep (i, { i % 3 != 2, 45 + i, 60 + 4 * i, i == 3, i == 6 });   // v1.11.0: a tie and a slide
        setParameter (p, "glide", 120.0f);       // v1.11.0's playing and pattern parameters
        setParameter (p, "legato", 1.0f);
        setParameter (p, "seqLength", 12.0f);
        setParameter (p, "seqKey", 9.0f);        // A
        setParameter (p, "seqScale", 10.0f);     // Minor pentatonic
        p.setChopStep (0, true);
        p.setChopStep (1, false);
        const auto state = save (p);
        auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
        wav.deleteFile();
        return xml != nullptr && xml->writeTo (juce::File (argv[2])) ? 0 : 1;
    }

    const auto dir = juce::File::createTempFile ("neonsynth-session");
    dir.createDirectory();
    const auto wavFile = dir.getChildFile ("noise.wav");
    writeWav (wavFile, 20.0, 1);   // about 2.9 MB of FLAC, 3.9 MB of base64

    //==========================================================================
    std::printf ("Embedded sample\n");
    juce::MemoryBlock original;
    juce::String originalHash;
    {
        NeonSynthProcessor p;
        juce::String error;
        check (p.loadSampleFile (wavFile, error), "the test file loads");
        originalHash = currentHash (p);
        setParameter (p, "cutoff", 1234.0f);
        setParameter (p, "source", 1.0f);
        p.setChopStep (3, false);
        p.getAPVTS().state.setProperty ("view", 2, nullptr);   // what the editor keeps there

        original = save (p);
        check (p.getNumEmbeddedSampleEncodes() == 1, "the first save of a file-loaded sample encodes it");
        const auto again = save (p);
        check (p.getNumEmbeddedSampleEncodes() == 1, "a second save of the same sample does not encode it again");
        check (again == original, "and gives the same bytes");

        auto xml = juce::AudioProcessor::getXmlFromBinary (original.getData(), (int) original.getSize());
        check (xml != nullptr && xml->getChildByName ("Sample") != nullptr
                   && xml->getChildByName ("Sample")->getStringAttribute ("flac").length() > 1000000,
               "the saved state embeds the sample");
    }

    std::vector<float> savedParameters;
    juce::MemoryBlock resaved;
    {
        NeonSynthProcessor p;
        load (p, original);
        savedParameters = parameterValues (p);
        check (currentHash (p) == originalHash, "loading the session restores the embedded sample");

        const auto& state = p.getAPVTS().state;
        check (! state.getChildWithName ("Sample").isValid() && ! state.getChildWithName ("Pattern").isValid()
                   && ! state.getChildWithName ("Chop").isValid(),
               "the parameter tree keeps no Sample, Pattern or Chop child after loading");
        check (state.toXmlString().length() < 100000, "so it no longer holds the embedded text (it is a few kB)");
        check ((int) state.getProperty ("view", 0) == 2, "the editor's properties stay in the parameter tree");

        juce::MemoryBlock third;
        const double firstSave  = millisecondsFor ([&] { resaved = save (p); });
        const double secondSave = millisecondsFor ([&] { third = save (p); });
        check (p.getNumEmbeddedSampleEncodes() == 0, "re-saving a loaded session reuses its text: nothing is encoded");
        check (resaved == original, "re-saving an unchanged session gives the same bytes as the session it came from");
        check (third == original, "and so does saving it again");
        std::printf ("        (saves took %.1f ms and %.1f ms)\n", firstSave, secondSave);
    }
    {
        NeonSynthProcessor p;
        load (p, resaved);
        check (currentHash (p) == originalHash, "the re-saved session restores the same sample (hash)");
        check (parameterValues (p) == savedParameters, "and the same parameters");
        check ((p.getChopPattern() & (1u << 3)) == 0, "and the same CHOP pattern (step 4 off)");
        check (p.getSampleStatus().problem.isEmpty(), "with no problem shown");
    }
    {
        // Loading a different sample afterwards drops the kept text: its own text is encoded.
        NeonSynthProcessor p;
        load (p, original);
        p.useDefaultSample();
        const auto padState = save (p);
        auto xml = juce::AudioProcessor::getXmlFromBinary (padState.getData(), (int) padState.getSize());
        check (xml != nullptr && xml->getChildByName ("Sample") != nullptr
                   && xml->getChildByName ("Sample")->getBoolAttribute ("default") && ! xml->getChildByName ("Sample")->hasAttribute ("flac"),
               "after switching to the pad, the session saves the pad, not the old text");
        juce::String error;
        p.loadSampleFile (wavFile, error);
        check (save (p) == original && p.getNumEmbeddedSampleEncodes() == 1, "loading the file again encodes it once and saves the same bytes");
    }

    //==========================================================================
    std::printf ("Sample saved by path\n");
    const auto byPath = withoutEmbeddedCopy (original);
    {
        // v1.16.1: the file at a saved path is not read (the session's text is untrusted), so it is
        // reported missing even though the file is there, and the pad plays.
        NeonSynthProcessor p;
        load (p, byPath);
        check (currentHash (p) != originalHash && p.getSampleStatus().problem == "sample missing: noise.wav",
               "a session saved with only a path reports its sample missing: the file there is not read");
        check (p.getSampleStatus().name == "Default pad", "the pad plays meanwhile");
        check (p.getSampleStatus().path.isEmpty(), "and the status shows no file");
    }

    writeWav (wavFile, 20.0, 2);   // the user edits the file
    {
        NeonSynthProcessor p;
        load (p, byPath);
        check (p.getSampleStatus().problem == "sample missing: noise.wav", "an edited file at the saved path is not read either");

        const auto saved = save (p);   // the reference is kept: saving writes the same path
        auto xml = juce::AudioProcessor::getXmlFromBinary (saved.getData(), (int) saved.getSize());
        check (xml != nullptr && xml->getChildByName ("Sample") != nullptr
                   && xml->getChildByName ("Sample")->getStringAttribute ("path") == wavFile.getFullPathName(),
               "saving keeps the path of the missing sample");

        juce::String error;
        p.loadSampleFile (wavFile, error);
        check (p.getSampleStatus().problem.isEmpty() && p.getSampleStatus().name == "noise.wav", "loading the file by hand clears it");
    }
    {
        // The embedded copy wins over the file: the changed file doesn't matter then.
        NeonSynthProcessor p;
        load (p, original);
        check (currentHash (p) == originalHash && p.getSampleStatus().problem.isEmpty(),
               "a session with the sample embedded ignores the changed file");
    }

    {
        // v1.16.1: a background load that a newer request overtook must not replace that request's
        // sample. The load is queued, then a synchronous load supersedes it; a third request (for a
        // file that does not exist) runs after the stale one on the loader's single thread, so once
        // it has finished the stale job has run too.
        NeonSynthProcessor p;
        juce::String error;
        const auto stale = dir.getChildFile ("stale.wav");
        writeWav (stale, 1.0, 3);
        writeWav (wavFile, 1.0, 4);
        p.loadSampleFileAsync (stale);                       // queued: the loader thread may run it at any time
        check (p.loadSampleFile (wavFile, error), "a newer synchronous load succeeds");
        p.loadSampleFileAsync (dir.getChildFile ("missing.wav"));
        const auto deadline = juce::Time::getMillisecondCounterHiRes() + 10000.0;
        while (p.getSampleStatus().loading && juce::Time::getMillisecondCounterHiRes() < deadline)
            juce::Thread::sleep (1);
        check (! p.getSampleStatus().loading, "the loader has finished");
        check (p.getSampleStatus().name == "noise.wav", "a stale background load cannot replace the newer sample");
        check (p.getSampleStatus().problem == "missing.wav: file not found", "the status is the newest request's");
    }

    {
        // v1.16.1: a background load that a newer request overtook must not replace that request's
        // sample. The load is queued, then a synchronous load supersedes it; a third request (for a
        // file that does not exist) runs after the stale one on the loader's single thread, so once
        // it has finished the stale job has run too.
        NeonSynthProcessor p;
        juce::String error;
        const auto stale = dir.getChildFile ("stale.wav");
        writeWav (stale, 1.0, 3);
        writeWav (wavFile, 1.0, 4);
        p.loadSampleFileAsync (stale);                       // queued: the loader thread may run it at any time
        check (p.loadSampleFile (wavFile, error), "a newer synchronous load succeeds");
        p.loadSampleFileAsync (dir.getChildFile ("missing.wav"));
        const auto deadline = juce::Time::getMillisecondCounterHiRes() + 10000.0;
        while (p.getSampleStatus().loading && juce::Time::getMillisecondCounterHiRes() < deadline)
            juce::Thread::sleep (1);
        check (! p.getSampleStatus().loading, "the loader has finished");
        check (p.getSampleStatus().name == "noise.wav", "a stale background load cannot replace the newer sample");
        check (p.getSampleStatus().problem == "missing.wav: file not found", "the status is the newest request's");
    }

    dir.deleteRecursively();

    //==========================================================================
    std::printf ("\nCHOP depths (v1.13.0)\n");
    {
        const auto chopElement = [] (const juce::MemoryBlock& state)
        {
            auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
            auto* chop = xml != nullptr ? xml->getChildByName (StateFormat::chopId) : nullptr;
            return chop != nullptr ? std::make_unique<juce::XmlElement> (*chop) : std::unique_ptr<juce::XmlElement>();
        };

        // On the heap: a processor is about 400 KB, and three on the stack overflow Windows' 1 MB.
        auto owner = std::make_unique<NeonSynthProcessor>();
        auto& p = *owner;
        p.setChopStep (0, true);
        p.setChopStep (1, false);
        const auto onOff = chopElement (save (p));
        check (onOff != nullptr && onOff->hasAttribute (StateFormat::chopPatternId) && ! onOff->hasAttribute (StateFormat::chopDepthsId),
               "a pattern of whole steps saves only the on/off pattern, as v1.12 did");

        ChopSettings::Depths ramp = 0;
        for (int k = 0; k < 16; ++k)
            ramp = ChopSettings::withDepth (ramp, k, k);
        p.setChopDepths (ramp);
        const auto state = save (p);
        const auto withDepths = chopElement (state);
        check (withDepths != nullptr && withDepths->getStringAttribute (StateFormat::chopDepthsId) == "0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15"
                   && withDepths->getStringAttribute (StateFormat::chopPatternId) == "0000000011111111",
               "partial depths save as depths=\"0 1 .. 15\", with the nearest on/off pattern for older versions");

        auto restored = std::make_unique<NeonSynthProcessor>();
        restored->setStateInformation (state.getData(), (int) state.getSize());
        check (restored->getChopDepths() == ramp, "and load back exactly");

        // A damaged depths attribute falls back to the on/off pattern beside it.
        auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
        xml->getChildByName (StateFormat::chopId)->setAttribute (StateFormat::chopDepthsId, "0 1 2 99");
        juce::MemoryBlock damaged;
        juce::AudioProcessor::copyXmlToBinary (*xml, damaged);
        restored = std::make_unique<NeonSynthProcessor>();
        restored->setStateInformation (damaged.getData(), (int) damaged.getSize());
        check (restored->getChopDepths() == ChopSettings::fromPattern (0xFF00), "a damaged depths list falls back to the on/off pattern");
    }

    std::printf ("\nRestoring a state sets every parameter back (pluginval's state restoration)\n");
    {
        // pluginval: random values, save, other random values, restore, every value as saved.
        // A switch given an in-between raw value (0.44 snaps to off) was not set back before
        // v1.13.0, because the APVTS compares against its snapped copy (found 29 Nov 2026).
        auto owner = std::make_unique<NeonSynthProcessor>();
        auto& p = *owner;
        juce::Random rng (0x6827da6);
        for (auto* q : p.getParameters())
            q->setValueNotifyingHost (rng.nextFloat());
        std::vector<float> saved;
        for (auto* q : p.getParameters())   // what the session holds: switches and choices snap
        {
            const auto* r = dynamic_cast<juce::RangedAudioParameter*> (q);
            saved.push_back (r != nullptr ? r->convertTo0to1 (r->convertFrom0to1 (q->getValue())) : q->getValue());
        }
        const auto state = save (p);
        for (auto* q : p.getParameters())
            q->setValueNotifyingHost (rng.nextFloat());
        load (p, state);
        int wrong = 0;
        for (int i = 0; i < p.getParameters().size(); ++i)
            if (std::abs (p.getParameters()[i]->getValue() - saved[(size_t) i]) > 0.1f)
            {
                ++wrong;
                std::printf ("    %s: %.3f, saved %.3f\n", p.getParameters()[i]->getName (64).toRawUTF8(),
                             (double) p.getParameters()[i]->getValue(), (double) saved[(size_t) i]);
            }
        check (wrong == 0, "every parameter reads its saved value after the restore, switches with in-between raw values included");
    }

    std::printf ("\nSessions saved by earlier releases\n");
    {
        // On the heap: a processor is about 400 KB, and three on the stack at once overflow
        // Windows' 1 MB main-thread stack.
        auto freshProcessor = std::make_unique<NeonSynthProcessor>();   // the defaults: pattern, CHOP, sample
        auto& fresh = *freshProcessor;
        auto patternIs = [] (const NeonSynthProcessor& a, auto&& expected)
        {
            for (int i = 0; i < StepSequencer::numSteps; ++i)
            {
                const auto x = a.getSequencerStep (i), y = expected (i);
                if (! (x == y))   // on, note, velocity, tie, slide, and (v1.16.5) the chance: 100% in every old session
                    return false;
            }
            return true;
        };
        auto defaultPattern = [&fresh] (int i) { return fresh.getSequencerStep (i); };
        auto savedPattern = [] (int i) { return StepSequencer::Step { i % 3 != 2, 45 + i, 60 + 4 * i }; };
        auto savedPatternV111 = [] (int i) { return StepSequencer::Step { i % 3 != 2, 45 + i, 60 + 4 * i, i == 3, i == 6 }; };

        struct Case { const char* file; const char* release; bool hasPattern, hasSample, hasChop, hasV111 = false; };
        for (const auto& c : { Case { "v1.2.0.xml",  "v1.2 (no version, no pattern)",       false, false, false },
                               Case { "v1.4.0.xml",  "v1.4 (stateVersion 2, pattern)",       true,  false, false },
                               Case { "v1.5.0.xml",  "v1.5 (stateVersion 3, embedded sample)", true, true,  false },
                               Case { "v1.10.0.xml", "v1.10 (stateVersion 4, CHOP and all)", true,  true,  true },
                               Case { "v1.11.0.xml", "v1.11 (tie, slide, glide, legato, length, scale)", true, true, true, true } })
        {
            const auto state = fixture (c.file);
            const juce::String name (c.release);
            if (state.getSize() == 0)
            {
                check (false, (name + ": fixture " + c.file + " found and parsed").toRawUTF8());
                continue;
            }

            auto processor = std::make_unique<NeonSynthProcessor>();
            auto& p = *processor;
            load (p, state);
            check (juce::approximatelyEqual (plainValue (p, "cutoff"), 900.0f) && juce::approximatelyEqual (plainValue (p, "release"), 0.4f)
                       && juce::approximatelyEqual (plainValue (p, "gain"), -3.0f) && juce::approximatelyEqual (plainValue (p, "waveform"), 3.0f),
                   (name + ": its parameters load").toRawUTF8());
            check (juce::approximatelyEqual (plainValue (p, "lfoCutoff"), plainValue (fresh, "lfoCutoff"))
                       && juce::approximatelyEqual (plainValue (p, "filterEnvAmt"), plainValue (fresh, "filterEnvAmt")),
                   (name + ": parameters added since keep their neutral defaults").toRawUTF8());
            if (c.hasV111)
                check (juce::approximatelyEqual (plainValue (p, "glide"), 120.0f) && plainValue (p, "legato") > 0.5f
                           && juce::approximatelyEqual (plainValue (p, "seqLength"), 12.0f) && juce::approximatelyEqual (plainValue (p, "seqKey"), 9.0f)
                           && juce::approximatelyEqual (plainValue (p, "seqScale"), 10.0f) && plainValue (p, "hold") < 0.5f,
                       (name + ": its v1.11 parameters load").toRawUTF8());
            else
                check (juce::approximatelyEqual (plainValue (p, "glide"), 0.0f) && plainValue (p, "legato") < 0.5f
                           && juce::approximatelyEqual (plainValue (p, "seqLength"), 16.0f) && plainValue (p, "seqScale") < 0.5f,
                       (name + ": glide, legato, length and scale keep their neutral defaults").toRawUTF8());
            check (c.hasV111 ? patternIs (p, savedPatternV111) : c.hasPattern ? patternIs (p, savedPattern) : patternIs (p, defaultPattern),
                   (name + (c.hasPattern ? ": its pattern loads" : ": the default pattern loads")).toRawUTF8());
            check (c.hasSample ? p.getSampleStatus().name.endsWith (".wav") && p.getSampleStatus().problem.isEmpty()
                               : p.getSampleStatus().name == "Default pad",
                   (name + (c.hasSample ? ": its embedded sample loads" : ": the built-in pad plays")).toRawUTF8());
            check (p.getChopPattern() == (c.hasChop ? (juce::uint16) ((fresh.getChopPattern() | 1u) & ~2u) : fresh.getChopPattern()),
                   (name + (c.hasChop ? ": its CHOP pattern loads" : ": the default CHOP pattern")).toRawUTF8());

            // It plays, and saving and reopening it changes nothing that sounds.
            const auto first = renderChord (p);
            auto reopened = std::make_unique<NeonSynthProcessor>();
            load (*reopened, save (p));
            check (finiteAndAudible (first) && identical (first, renderChord (*reopened)),
                   (name + ": it renders (finite, audible), and saved again it renders the same").toRawUTF8());
        }
    }

    std::printf ("\nStep probability (v1.16.5): prob= in the pattern\n");
    {
        auto source = std::make_unique<NeonSynthProcessor>();
        for (int i = 0; i < StepSequencer::numSteps; ++i)
        {
            auto s = source->getSequencerStep (i);
            s.chance = i % 4 == 0 ? 100 : 100 - 6 * i;   // 100, 94, 88, 82, 100, ... 10
            source->setSequencerStep (i, s);
        }
        const auto state = save (*source);
        auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
        bool writtenOnlyBelow100 = xml != nullptr && xml->getChildByName ("Pattern") != nullptr;
        if (writtenOnlyBelow100)
        {
            int i = 0;
            for (auto* step : xml->getChildByName ("Pattern")->getChildIterator())
            {
                const int chance = source->getSequencerStep (i++).chance;
                writtenOnlyBelow100 = writtenOnlyBelow100 && (chance < 100 ? step->getIntAttribute ("prob", -1) == chance : ! step->hasAttribute ("prob"));
            }
        }
        check (writtenOnlyBelow100, "prob= is written only for the steps below 100%, with their chance");

        auto restored = std::make_unique<NeonSynthProcessor>();
        load (*restored, state);
        bool same = true;
        for (int i = 0; i < StepSequencer::numSteps; ++i)
            same = same && restored->getSequencerStep (i) == source->getSequencerStep (i);
        check (same, "the chances load back exactly");

        // A session at 100% writes no prob= at all: the pattern is saved as v1.16 saved it.
        auto plain = std::make_unique<NeonSynthProcessor>();
        const auto plainState = save (*plain);
        const auto plainXml = juce::AudioProcessor::getXmlFromBinary (plainState.getData(), (int) plainState.getSize());
        check (plainXml != nullptr && ! plainXml->toString().contains ("prob="), "a pattern at 100% writes no prob= (the v1.16 format)");

        // Loading over a pattern with chances: a session without prob= sets every step back to 100%.
        load (*source, plainState);
        bool all100 = true;
        for (int i = 0; i < StepSequencer::numSteps; ++i)
            all100 = all100 && source->getSequencerStep (i).chance == 100;
        check (all100, "a session without prob= (every release before v1.16.5) loads with every step at 100%");

        // Out of range values are clamped.
        if (xml != nullptr)
            if (auto* pattern = xml->getChildByName ("Pattern"))
            {
                pattern->getChildElement (0)->setAttribute ("prob", 250);
                pattern->getChildElement (1)->setAttribute ("prob", -40);
                juce::MemoryBlock damaged;
                juce::AudioProcessor::copyXmlToBinary (*xml, damaged);
                load (*restored, damaged);
                check (restored->getSequencerStep (0).chance == 100 && restored->getSequencerStep (1).chance == 0,
                       "a prob= outside 0..100 is clamped");
            }
    }

    std::printf (failures == 0 ? "All session state tests passed.\n" : "%d session state test(s) FAILED.\n", failures);
    return failures == 0 ? 0 : 1;
}
