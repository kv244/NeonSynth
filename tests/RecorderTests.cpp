// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Record what you play (v1.18.2, Standalone only): plugin/Recorder.h and state/TakeFiles.h.

      - the recorder alone: arming allocates; nothing is taken before the first note-on (a
        velocity-0 note-on is a note-off) or the sequencer's start, and the take's sample 0 is
        that event's sample; Stop while armed keeps nothing; the 1:00 limit cuts at exactly 60 s
        of samples; after Stop the tail runs until 100 ms under -80 dBFS, or the limit, and a
        second Stop cuts it; a mono bus records L on both channels;
      - through the processor: only the Standalone has a recorder; the output is bit-identical with
        a take running; the take is exactly the output from the first note (keys) or from the
        sequencer's first step; the audio stopping ends a take;
      - the files: a rendered buffer reaches the WAV bit-exact up to 24-bit quantisation (JUCE's
        float -> int32 rounding, then the top 24 bits), 2 channels at the session rate; the
        preset beside it is the snapshot, by the preset bar's format, and is not made current;
        names (default, legal, free) and a folder that cannot be written; the remembered folder.

    (No allocation on the audio thread while armed, recording and in the tail: RealtimeSafetyTests.)
    Build: cmake --build build --target RecorderTests.
*/
#include "plugin/NeonSynthProcessor.h"
#include "state/TakeFiles.h"
#include "state/UpdateCheck.h"
#include <climits>
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
    int failures = 0;

    void check (bool condition, const juce::String& what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what.toRawUTF8());
        if (! condition)
            ++failures;
    }

    constexpr double rate = 48000.0;
    constexpr int block = 512;
    constexpr size_t blockSize = block;   // for offsets into the sample vectors

    void setParam (NeonSynthProcessor& p, const juce::String& id, float plain)
    {
        auto* param = p.getAPVTS().getParameter (id);
        param->setValueNotifyingHost (param->convertTo0to1 (plain));
    }

    /** Feeds `n` samples of `left`/`right` from `offset` to the recorder, in blocks, with no MIDI. */
    void feed (Recorder& r, const std::vector<float>& left, const std::vector<float>& right, size_t offset, size_t n)
    {
        const juce::MidiBuffer none;
        for (size_t done = 0; done < n; done += block)
        {
            const int count = (int) juce::jmin ((size_t) block, n - done);
            r.process (left.data() + offset + done, right.data() + offset + done, count, none, false);
        }
    }

    std::vector<float> noise (size_t n, int seed, float amplitude)
    {
        juce::Random random (seed);
        std::vector<float> v (n);
        for (auto& x : v)
            x = amplitude * (2.0f * random.nextFloat() - 1.0f);
        return v;
    }

    bool sameSamples (const juce::AudioBuffer<float>& take, int channel, const float* expected, int n)
    {
        return std::equal (expected, expected + n, take.getReadPointer (channel));
    }

    //==============================================================================
    void testRecorderAlone()
    {
        std::printf ("The recorder alone\n");
        check (Recorder::compiledSize() == sizeof (Recorder), "one layout: Recorder.cpp sees " + juce::String ((int) Recorder::compiledSize()) + " bytes, the test " + juce::String ((int) sizeof (Recorder)));
        Recorder r;
        check (! r.arm (0.0) && r.getState() == Recorder::State::idle, "no rate, no arming");
        check (r.arm (rate) && r.getState() == Recorder::State::armed, "Record arms it");
        check (r.getMaxSamples() == 2880000 && Recorder::maxSamplesFor (44100.0) == 2646000, "the buffer holds exactly 1:00 at the rate");
        check (! r.arm (rate), "arming twice does nothing");

        const auto left = noise ((size_t) (rate * 2), 1, 0.5f), right = noise ((size_t) (rate * 2), 2, 0.5f);
        feed (r, left, right, 0, blockSize * 4);
        check (r.getState() == Recorder::State::armed && r.getNumSamples() == 0, "no note yet: nothing is taken (no leading silence)");

        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 0), 10);    // velocity 0: a note-off
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, 64), 20);
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 90), 100);
        midi.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 90), 300);
        r.process (left.data() + blockSize * 4, right.data() + blockSize * 4, block, midi, false);
        check (r.getState() == Recorder::State::recording && r.getNumSamples() == block - 100,
               "the first note-on starts the take at its own sample (a velocity-0 note-on and a CC do not)");
        feed (r, left, right, blockSize * 5, blockSize * 10);
        r.stop();
        r.process (left.data() + blockSize * 15, right.data() + blockSize * 15, block, {}, false);
        check (r.getState() == Recorder::State::tail, "Stop: the tail");
        r.stop();
        const int before = r.getNumSamples();
        r.process (left.data() + blockSize * 16, right.data() + blockSize * 16, block, {}, false);
        check (r.getState() == Recorder::State::take && r.getNumSamples() == before, "Stop again cuts the tail at the next block");
        r.process (left.data(), right.data(), block, {}, false);
        check (r.getNumSamples() == before, "a complete take is not touched again");

        auto take = r.collect();
        check (take != nullptr && r.getState() == Recorder::State::idle && r.collect() == nullptr, "collect hands the take over once, the recorder idle");
        if (take != nullptr)
        {
            check (take->numSamples == before && juce::exactlyEqual (take->sampleRate, rate), "the take's length and rate");
            check (sameSamples (take->audio, 0, left.data() + blockSize * 4 + 100, take->numSamples)
                       && sameSamples (take->audio, 1, right.data() + blockSize * 4 + 100, take->numSamples),
                   "the take is the output from the note's sample on, both channels, bit for bit");
        }

        // Cancel while armed.
        r.arm (rate);
        r.stop();
        check (r.getState() == Recorder::State::idle && r.collect() == nullptr && r.getMaxSamples() == 0,
               "Stop while armed: nothing kept, the buffer freed");

        // The sequencer's start, with no note-on in the block: the block's first sample.
        r.arm (rate);
        r.process (left.data(), right.data(), block, {}, true);
        check (r.getState() == Recorder::State::recording && r.getNumSamples() == block, "the sequencer's start starts the take at the block's start");
        r.stop();
        r.process (left.data(), right.data(), block, {}, false);
        r.stop();
        r.process (left.data(), right.data(), block, {}, false);
        r.collect();

        // A mono bus: the same pointer for both channels.
        r.arm (rate);
        midi.clear();
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 90), 0);
        r.process (left.data(), left.data(), block, midi, false);
        r.audioStopped();
        take = r.collect();
        check (take != nullptr && take->numSamples == block && sameSamples (take->audio, 1, left.data(), block),
               "a mono bus records L on both channels; the audio stopping ends the take");
    }

    void testLimit()
    {
        std::printf ("The 1:00 limit\n");
        Recorder r;
        r.arm (rate);
        const size_t total = (size_t) (61.5 * rate);
        std::vector<float> ramp (total);
        for (size_t i = 0; i < total; ++i)
            ramp[i] = (float) ((int) (i % 1000) - 500) / 1000.0f;
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 90), 37);
        r.process (ramp.data(), ramp.data(), block, midi, false);
        feed (r, ramp, ramp, block, total - block);
        check (r.getState() == Recorder::State::take, "recording stops by itself at the limit");
        auto take = r.collect();
        check (take != nullptr && take->numSamples == 2880000, "cut at exactly 60 s of samples");
        if (take != nullptr)
            check (sameSamples (take->audio, 0, ramp.data() + 37, take->numSamples), "every sample up to the limit, in order");

        // The tail also stops at the limit when the sound never dies away.
        r.arm (rate);
        r.process (ramp.data(), ramp.data(), block, midi, false);
        r.stop();
        feed (r, ramp, ramp, block, total - block);
        check (r.getState() == Recorder::State::take && r.getNumSamples() == 2880000, "a tail that never dies away stops at 1:00");
        r.collect();
    }

    void testTail()
    {
        std::printf ("The release tail\n");
        Recorder r;
        r.arm (rate);
        const size_t total = (size_t) (3.0 * rate);
        std::vector<float> sound (total, 0.0f);
        for (size_t i = 0; i < total; ++i)   // 1 s at 0.5, then an exponential release (tau 50 ms)
        {
            const double t = (double) i / rate;
            const double env = t < 1.0 ? 0.5 : 0.5 * std::exp (-(t - 1.0) / 0.05);
            sound[i] = (float) (env * std::sin (juce::MathConstants<double>::twoPi * 220.0 * t));
        }
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 90), 0);
        r.process (sound.data(), sound.data(), block, midi, false);
        feed (r, sound, sound, block, (size_t) block * 92);   // to about 1 s
        r.stop();
        const int stopAt = r.getNumSamples();
        feed (r, sound, sound, (size_t) stopAt, total - (size_t) stopAt);

        // Where it should end: the first sample at which 100 ms in a row have been under -80 dBFS.
        int run = 0, expected = -1;
        for (size_t i = (size_t) stopAt; i < total; ++i)
        {
            run = std::abs (sound[i]) < Recorder::silenceLevel ? run + 1 : 0;
            if (run >= 4800)
            {
                expected = (int) i + 1;
                break;
            }
        }
        check (r.getState() == Recorder::State::take, "after Stop the tail ends by itself");
        check (expected > stopAt && r.getNumSamples() == expected,
               "it ends after 100 ms under -80 dBFS (" + juce::String (r.getNumSamples()) + " samples, expected " + juce::String (expected) + ")");
        auto take = r.collect();
        if (take != nullptr)
            check (sameSamples (take->audio, 0, sound.data(), take->numSamples), "the tail is kept, sample for sample");
        std::printf ("  (end of the tail test)\n");
    }

    //==============================================================================
    /** Renders `seconds` with a few notes; arms the recorder (if any) first. */
    std::vector<float> renderSession (NeonSynthProcessor& p, double seconds, bool arm, int firstNoteSample, bool stopAfter = false)
    {
        p.setRateAndBufferSizeDetails (rate, block);
        p.prepareToPlay (rate, block);
        if (arm && p.getRecorder() != nullptr)
            p.getRecorder()->arm (rate);
        juce::AudioBuffer<float> buffer (2, block);
        juce::MidiBuffer midi;
        std::vector<float> out;
        const int total = (int) (seconds * rate);
        const int noteOff = firstNoteSample + (int) (0.4 * rate);
        for (int done = 0; done < total; done += block)
        {
            midi.clear();
            if (firstNoteSample >= done && firstNoteSample < done + block)
                for (const int note : { 48, 55, 64 })
                    midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), firstNoteSample - done);
            if (noteOff >= done && noteOff < done + block)
                for (const int note : { 48, 55, 64 })
                    midi.addEvent (juce::MidiMessage::noteOff (1, note), noteOff - done);
            if (stopAfter && done == block * 60 && p.getRecorder() != nullptr)
                p.getRecorder()->stop();
            p.processBlock (buffer, midi);
            for (int ch = 0; ch < 2; ++ch)
                out.insert (out.end(), buffer.getReadPointer (ch), buffer.getReadPointer (ch) + block);
        }
        return out;   // per block: L then R
    }

    float sampleAt (const std::vector<float>& out, int channel, int index)
    {
        return out[(size_t) (index / block) * 2 * block + (size_t) channel * block + (size_t) (index % block)];
    }

    void testThroughProcessor()
    {
        std::printf ("Through the processor\n");
        {
            NeonSynthProcessor plugin;
            check (plugin.getRecorder() == nullptr, "a plug-in has no recorder");
        }

        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Standalone);
        NeonSynthProcessor standalone;
        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
        check (standalone.getRecorder() != nullptr, "the Standalone has one");
        NeonSynthProcessor plugin;
        setParam (standalone, "release", 0.05f);
        setParam (plugin, "release", 0.05f);

        const int firstNote = block * 7 + 123;
        const auto recorded = renderSession (standalone, 1.5, true, firstNote, true);
        const auto plain = renderSession (plugin, 1.5, false, firstNote);
        check (recorded == plain, "the output is bit-identical with a take running");

        auto* rec = standalone.getRecorder();
        check (rec->getState() == Recorder::State::take, "Stop, then the release dies away: the take ends by itself");
        auto take = rec->collect();
        bool same = take != nullptr && take->numSamples > 0;
        for (int i = 0; same && i < take->numSamples; ++i)
            same = juce::exactlyEqual (take->audio.getSample (0, i), sampleAt (plain, 0, firstNote + i))
                && juce::exactlyEqual (take->audio.getSample (1, i), sampleAt (plain, 1, firstNote + i));
        check (same, "the take is exactly the output from the first note's sample on (no leading silence)");
        check (take != nullptr && take->numSamples > block * 60 - firstNote, "the tail after Stop is in the take");
        standalone.releaseResources();

        // The sequencer: armed with it stopped, the take starts with its first step.
        setParam (standalone, "seqOn", 0.0f);
        setParam (standalone, "seqSync", 0.0f);
        standalone.prepareToPlay (rate, block);
        rec->arm (rate);
        juce::AudioBuffer<float> buffer (2, block);
        std::vector<float> out;
        juce::MidiBuffer none;
        int startBlock = 10, blocks = 40;
        for (int b = 0; b < blocks; ++b)
        {
            if (b == startBlock)
                setParam (standalone, "seqOn", 1.0f);
            standalone.processBlock (buffer, none);
            for (int ch = 0; ch < 2; ++ch)
                out.insert (out.end(), buffer.getReadPointer (ch), buffer.getReadPointer (ch) + block);
        }
        check (rec->getState() == Recorder::State::recording, "the sequencer's start starts the take");
        const int start = blocks * block - rec->getNumSamples();
        check (start >= startBlock * block && start < (startBlock + 1) * block, "in the block where it started");
        standalone.releaseResources();
        take = rec->collect();
        same = take != nullptr;
        for (int i = 0; same && i < take->numSamples; ++i)
            same = juce::exactlyEqual (take->audio.getSample (0, i), sampleAt (out, 0, start + i));
        check (same, "releaseResources ends the take; it is the output from the sequencer's start");
    }

    //==============================================================================
    void testFiles()
    {
        std::printf ("The files\n");
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("NeonSynthTakes", "");
        dir.createDirectory();

        for (const double sr : { 48000.0, 44100.0 })
        {
            // Every kind of value: full scale, beyond it, tiny, and noise.
            const int n = 20000;
            juce::AudioBuffer<float> audio (2, n + 100);
            juce::Random random (7);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < n + 100; ++i)
                    audio.setSample (ch, i, 1.3f * (2.0f * random.nextFloat() - 1.0f));
            const float specials[] = { 0.0f, 1.0f, -1.0f, 0.99999994f, -0.99999994f, 1.0e-7f, -1.0e-7f, 0.5f, -0.5f,
                                       1.0f / 8388608.0f, -1.0f / 8388608.0f, 0.75f / 8388608.0f, 2.0f, -2.0f };
            for (int i = 0; i < (int) std::size (specials); ++i)
                audio.setSample (i % 2, i, specials[i]);

            const auto wav = dir.getChildFile ("take " + juce::String (sr) + ".wav");
            const auto result = takes::write (audio, n, sr, wav, nullptr);
            check (result.ok && wav.existsAsFile() && result.preset == juce::File(), "the WAV is written (no preset asked for)");

            juce::WavAudioFormat format;
            std::unique_ptr<juce::AudioFormatReader> reader (format.createReaderFor (wav.createInputStream().release(), true));
            check (reader != nullptr && reader->numChannels == 2 && reader->bitsPerSample == 24 && ! reader->usesFloatingPointData
                       && juce::exactlyEqual (reader->sampleRate, sr) && reader->lengthInSamples == n,
                   "24-bit stereo PCM at the session rate (" + juce::String (sr) + " Hz), its length");
            if (reader == nullptr)
                continue;
            std::vector<int> l ((size_t) n), r ((size_t) n);
            int* dest[] = { l.data(), r.data() };
            reader->read (dest, 2, 0, n, false);
            bool exact = true;
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < n && exact; ++i)
                {
                    // JUCE's float -> int32 (clamped at full scale, rounded), then the top 24 bits.
                    const double x = audio.getSample (ch, i);
                    const int full = x <= -1.0 ? INT_MIN : x >= 1.0 ? INT_MAX : juce::roundToInt ((double) INT_MAX * x);
                    const int expected = full & ~0xff;
                    exact = (ch == 0 ? l : r)[(size_t) i] == expected;
                }
            check (exact, "every sample reaches the WAV bit-exact up to the 24-bit quantisation");
        }

        // The preset beside it: the snapshot, by the preset bar's format, not made current.
        NeonSynthProcessor p;
        setParam (p, "cutoff", 1234.0f);
        const auto snapshot = p.getPresetManager().takeSnapshot();
        setParam (p, "cutoff", 300.0f);   // edits after the take ended are not in its preset
        const auto currentName = p.getPresetManager().getCurrentName();
        juce::AudioBuffer<float> silence (2, 100);
        silence.clear();
        const auto wav = dir.getChildFile ("NeonSynth with preset.wav");
        const auto result = takes::write (silence, 100, rate, wav, &snapshot);
        const auto presetFile = dir.getChildFile ("NeonSynth with preset.neonpreset");
        check (result.ok && result.preset == presetFile && presetFile.existsAsFile(), "with the tick: <name>.neonpreset beside the WAV");
        check (p.getPresetManager().getCurrentName() == currentName, "the take's preset is not made the current preset");
        auto xml = juce::XmlDocument::parse (presetFile);
        check (xml != nullptr && xml->getStringAttribute ("preset") == "NeonSynth with preset" && ! xml->hasAttribute ("program"),
               "named after the file, no host program (as SAVE writes it)");
        NeonSynthProcessor other;
        juce::String error;
        check (other.getPresetManager().loadFile (presetFile, error), "it loads as a preset");
        check (std::abs (other.getAPVTS().getParameter ("cutoff")->convertFrom0to1 (other.getAPVTS().getParameter ("cutoff")->getValue()) - 1234.0f) < 1.0f,
               "it is the sound as it was when the take ended");

        // Names.
        check (takes::defaultName (juce::Time (2026, 11, 20, 14, 3, 22)) == "NeonSynth 2026-12-20 14-03-22",
               "default name: NeonSynth and the local date and time, '-' for ':'");
        check (takes::legalName ("bass: take/1?") == "bass take1", "characters a file name cannot carry are removed");
        dir.getChildFile ("song.wav").create();
        check (takes::freeName (dir, "song") == "song 2", "an existing WAV: saves as \"song 2\"");
        dir.getChildFile ("song 2.neonpreset").create();
        check (takes::freeName (dir, "song") == "song 3", "an existing preset counts too");
        check (takes::freeName (dir, "new") == "new", "a free name stays");
        check (takes::formatMinutes (42.9) == "0:42" && takes::formatMinutes (60.0) == "1:00", "0:42, 1:00");
        check (takes::formatRate (48000.0) == "48 kHz" && takes::formatRate (44100.0) == "44.1 kHz", "48 kHz, 44.1 kHz");

        // A folder that cannot be written: below a file.
        const auto blocked = dir.getChildFile ("song.wav").getChildFile ("x.wav");
        const auto failed = takes::write (silence, 100, rate, blocked, nullptr);
        check (! failed.ok && failed.reason == "folder not writable" && ! blocked.exists(), "a folder that cannot be written: \"folder not writable\"");

        // The remembered folder, in the Standalone's settings file.
        update::Settings settings (dir);
        check (settings.recordingsFolder() == juce::File(), "no folder chosen: none remembered");
        settings.setRecordingsFolder (dir.getChildFile ("Mine"));
        check (update::Settings (dir).recordingsFolder() == dir.getChildFile ("Mine") && update::Settings (dir).checksAtStart(),
               "a chosen folder is remembered beside check-at-start, which keeps its value");
        check (takes::defaultFolder().getFileName() == "Recordings" && takes::defaultFolder().getParentDirectory().getFileName() == "NeonSynth",
               "the default folder is Documents/NeonSynth/Recordings");

        dir.deleteRecursively();
    }
}

#if JUCE_WINDOWS
 #ifndef NOGDI
  #define NOGDI   // wingdi.h's Chord() would clash with plugin/Chord.h's namespace
 #endif
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
namespace
{
    // CI diagnosis (v1.18.2): say which exception ends the program on Windows, and where.
    // cppcheck-suppress constParameterCallback
    LONG WINAPI reportCrash (EXCEPTION_POINTERS* info)
    {
        const auto* record = info->ExceptionRecord;
        HMODULE module = nullptr;
        GetModuleHandleExA (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            static_cast<LPCSTR> (record->ExceptionAddress), &module);
        std::printf ("CRASH: exception 0x%08lx at module offset 0x%llx\n", static_cast<unsigned long> (record->ExceptionCode),
                     static_cast<unsigned long long> (static_cast<const char*> (record->ExceptionAddress) - reinterpret_cast<const char*> (module)));
        return EXCEPTION_CONTINUE_SEARCH;
    }
}
#endif

int main()
{
#if JUCE_WINDOWS
    SetUnhandledExceptionFilter (reportCrash);
    AddVectoredExceptionHandler (1, reportCrash);
#endif
    std::setvbuf (stdout, nullptr, _IONBF, 0);   // a crash on a CI runner still shows the last line printed
    juce::ScopedJuceInitialiser_GUI juceInit;
    testRecorderAlone();
    testLimit();
    testTail();
    testThroughProcessor();
    testFiles();
    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
