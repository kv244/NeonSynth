// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Real-time safety: fails if NeonSynthProcessor::processBlock allocates.

    Global operator new/delete are replaced with versions that count calls
    made while the calling thread is inside processBlock. The processor then
    renders a busy session - chords, the sequencer at 1/32, every waveform,
    every source and loop mode, parameter changes, CUSTOM and NAIVE (v1.12.0) - while a second
    thread keeps replacing the sample (file loads, the default pad, embedded FLAC via state) and
    publishing new CUSTOM spectra, as the GUI or a host would. Any allocation or free on the audio thread is a failure.
    v1.18.3: the arpeggiator in every order, with HOLD, CHORD, RUN and ENTER moving under it.
    v1.18.2: the Standalone's recorder too, armed, recording, in the tail and at the 1:00 limit.

    It also holds the processor-level check of the filter envelope (v1.8.0),
    since this is the program that already renders the whole processor: a
    note gets brighter during the envelope's attack and decay than at sustain,
    and at amount 0 the envelope's times change nothing, bit for bit.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target RealtimeSafetyTests
    Run the resulting RealtimeSafetyTests executable; it exits non-zero on failure.
*/
#include "plugin/NeonSynthProcessor.h"
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <new>
#include <thread>
#include <vector>

//==============================================================================
// Allocation hooks

namespace
{
    thread_local bool inAudioCallback = false;
    std::atomic<long> audioThreadAllocations { 0 };
    std::atomic<long> audioThreadFrees { 0 };

    void* allocate (std::size_t size)
    {
        if (inAudioCallback)
            ++audioThreadAllocations;
        if (void* p = std::malloc (size == 0 ? 1 : size))
            return p;
        throw std::bad_alloc();
    }

    void* allocateAligned (std::size_t size, std::align_val_t alignment)
    {
        if (inAudioCallback)
            ++audioThreadAllocations;
       #if defined (_MSC_VER)
        if (void* p = _aligned_malloc (size == 0 ? 1 : size, (std::size_t) alignment))
            return p;
       #else
        const auto a = (std::size_t) alignment;
        if (void* p = std::aligned_alloc (a, ((size == 0 ? 1 : size) + a - 1) / a * a))
            return p;
       #endif
        throw std::bad_alloc();
    }

    void release (void* p) noexcept
    {
        if (p != nullptr && inAudioCallback)
            ++audioThreadFrees;
        std::free (p);
    }

    void releaseAligned (void* p) noexcept
    {
        if (p != nullptr && inAudioCallback)
            ++audioThreadFrees;
       #if defined (_MSC_VER)
        _aligned_free (p);
       #else
        std::free (p);
       #endif
    }
}

void* operator new   (std::size_t size)                                   { return allocate (size); }
void* operator new[] (std::size_t size)                                   { return allocate (size); }
void* operator new   (std::size_t size, const std::nothrow_t&) noexcept   { try { return allocate (size); } catch (...) { return nullptr; } }
void* operator new[] (std::size_t size, const std::nothrow_t&) noexcept   { try { return allocate (size); } catch (...) { return nullptr; } }
void* operator new   (std::size_t size, std::align_val_t a)               { return allocateAligned (size, a); }
void* operator new[] (std::size_t size, std::align_val_t a)               { return allocateAligned (size, a); }
void  operator delete   (void* p) noexcept                                { release (p); }
void  operator delete[] (void* p) noexcept                                { release (p); }
// Clang does not declare the sized forms unless sized deallocation is on, so it would flag these
// replacements as functions without a prototype (the integrity job's -Wmissing-prototypes).
#if defined (__clang__)
 #pragma clang diagnostic push
 #pragma clang diagnostic ignored "-Wmissing-prototypes"
#endif
void  operator delete   (void* p, std::size_t) noexcept                   { release (p); }
void  operator delete[] (void* p, std::size_t) noexcept                   { release (p); }
void  operator delete   (void* p, std::align_val_t) noexcept              { releaseAligned (p); }
void  operator delete[] (void* p, std::align_val_t) noexcept              { releaseAligned (p); }
void  operator delete   (void* p, std::size_t, std::align_val_t) noexcept { releaseAligned (p); }
void  operator delete[] (void* p, std::size_t, std::align_val_t) noexcept { releaseAligned (p); }
#if defined (__clang__)
 #pragma clang diagnostic pop
#endif

//==============================================================================
namespace
{
    int failures = 0;

    void check (bool condition, const char* what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what);
        if (! condition)
            ++failures;
    }

    constexpr double testRate = 48000.0;
    constexpr int    testBlockSize  = 256;

    void setParameter (juce::AudioProcessor& p, const juce::String& id, float value)
    {
        for (auto* param : p.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param); ranged != nullptr && ranged->getParameterID() == id)
                ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
    }

    juce::File writeTestWav()
    {
        const auto file = juce::File::createTempFile (".wav");
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream> (file);
        auto writer = wav.createWriterFor (out, juce::AudioFormatWriterOptions{}.withSampleRate (44100.0).withNumChannels (1).withBitsPerSample (24));

        juce::AudioBuffer<float> b (1, 22050);
        for (int i = 0; i < b.getNumSamples(); ++i)
            b.setSample (0, i, 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * 330.0 * i / 44100.0));
        writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
        return file;
    }

    /** Renders one sawtooth note (C3, velocity 100, held 0.6 s) through a fresh processor
        and returns the left channel. `configure` sets the parameters first. */
    std::vector<float> renderNote (const std::function<void (juce::AudioProcessor&)>& configure, double seconds)
    {
        NeonSynthProcessor p;
        setParameter (p, "waveform", 3.0f);   // sawtooth: plenty of harmonics for the filter to open up
        setParameter (p, "cutoff", 200.0f);
        configure (p);
        p.setRateAndBufferSizeDetails (testRate, testBlockSize);
        p.prepareToPlay (testRate, testBlockSize);

        juce::AudioBuffer<float> buffer (2, testBlockSize);
        juce::MidiBuffer midi;
        std::vector<float> out;
        const auto noteOff = (juce::int64) (0.6 * testRate);
        for (juce::int64 start = 0; start < (juce::int64) (seconds * testRate); start += testBlockSize)
        {
            midi.clear();
            if (start == 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100), 0);
            if (noteOff >= start && noteOff < start + testBlockSize)
                midi.addEvent (juce::MidiMessage::noteOff (1, 48), (int) (noteOff - start));
            p.processBlock (buffer, midi);
            out.insert (out.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + testBlockSize);
        }
        p.releaseResources();
        return out;
    }

    /** Brightness of a 20 ms window: energy of the first difference over the energy of the
        signal (a high-pass weighting, independent of the level). */
    double brightness (const std::vector<float>& x, double fromSeconds)
    {
        const auto first = (size_t) (fromSeconds * testRate), count = (size_t) (0.020 * testRate);
        double diff = 0.0, total = 1.0e-30;
        for (size_t i = first + 1; i < first + count; ++i)
        {
            diff  += (double) (x[i] - x[i - 1]) * (double) (x[i] - x[i - 1]);
            total += (double) x[i] * (double) x[i];
        }
        return diff / total;
    }
}

int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);   // a crash on a CI runner still shows the last line printed
    juce::ScopedJuceInitialiser_GUI juceInit;   // the processor's editor code needs the message manager

    // The hooks must see an allocation made on the "audio" thread, or a pass below would mean nothing.
    {
        inAudioCallback = true;
        auto probe = std::make_unique<int> (1);
        probe.reset();
        inAudioCallback = false;
        check (audioThreadAllocations.exchange (0) == 1 && audioThreadFrees.exchange (0) == 1,
               "the allocation hooks count an allocation and a free made inside the callback");
    }

    NeonSynthProcessor processor;
    setParameter (processor, "seqOn", 1.0f);
    setParameter (processor, "seqSync", 0.0f);
    setParameter (processor, "seqRate", 2.0f);      // 1/32
    setParameter (processor, "seqTempo", 200.0f);
    processor.setRateAndBufferSizeDetails (testRate, testBlockSize);
    processor.prepareToPlay (testRate, testBlockSize);
    processor.setHeardCycleWanted (true);   // v1.17.3: as with the editor open on SHAPE, so the HEARD tap runs too

    // v1.16.2 MIDI learn: the MiniLab 3 map, so the CCs below move parameters from the audio thread.
    processor.getMidiLearn().setDefaultFile ({});
    processor.getMidiLearn().loadMiniLab3Map();

    // A state carrying an embedded sample, to apply from the other thread.
    juce::MemoryBlock stateWithSample;
    const auto wavFile = writeTestWav();
    {
        juce::String error;
        processor.loadSampleFile (wavFile, error);
        processor.getStateInformation (stateWithSample);
    }

    // v1.18.2 A/B compare: B 6 dB quieter, so choosing A turns the loudness match's trim on (a
    // glide at the end of the chain); the "GUI" thread below chooses A and B in turn.
    auto& ab = processor.getAbSnapshots();
    ab.choose (AbSnapshots::Slot::b);
    setParameter (processor, "gain", -6.0f);
    ab.choose (AbSnapshots::Slot::a);
    check (ab.getTrimDb() < -1.0f, "A/B: A, the louder, is trimmed while the test runs");

    // The "GUI" thread: replaces the sample over and over while audio renders.
    std::atomic<bool> stop { false };
    std::atomic<int>  swaps { 0 };
    std::thread swapper ([&]
    {
        juce::String error;
        while (! stop.load())
        {
            switch (swaps.load() % 4)
            {
                case 0:  processor.loadSampleFile (wavFile, error); break;
                case 1:  processor.useDefaultSample(); break;
                case 2:  processor.setStateInformation (stateWithSample.getData(), (int) stateWithSample.getSize()); break;
                default: ab.choose ((swaps.load() / 4) % 2 == 0 ? AbSnapshots::Slot::b : AbSnapshots::Slot::a); break;   // v1.18.2
            }
            processor.setChopStep (swaps.load() % 16, (swaps.load() / 16) % 2 == 0);   // the editor toggling CHOP steps
            // v1.12.0: the HARMONICS view publishing new spectra (the WavetableBank's builder side).
            processor.setHarmonicSpectrum (swaps.load() % 2 == 0 ? HarmonicSpectrum::square() : HarmonicSpectrum::saw());
            ++swaps;
        }
    });

    juce::AudioBuffer<float> buffer (2, testBlockSize);
    juce::MidiBuffer midi;
    midi.ensureSize (4096);
    const int blocks = (int) (20.0 * testRate / testBlockSize);   // 20 s of audio

    int arpBlocks = 0, arpSteps = 0;
    for (int b = 0; b < blocks; ++b)
    {
        midi.clear();
        if (b % 40 == 0)
            for (int n = 0; n < 6; ++n)
                midi.addEvent (juce::MidiMessage::noteOn (1, 48 + 5 * n, (juce::uint8) 100), n * 17);
        if (b % 40 == 30)
            for (int n = 0; n < 6; ++n)
                midi.addEvent (juce::MidiMessage::noteOff (1, 48 + 5 * n), n * 11);
        if (b % 200 == 0)
            setParameter (processor, "waveform", (float) ((b / 200) % 4));   // Sine, Square, Triangle, Sawtooth
        if (b % 300 == 0)
            setParameter (processor, "source", (float) ((b / 300) % 4));     // Oscillator, Sample, Granular, Random
        if (b % 160 == 0)   // v1.16.5: the stereo cloud switching on, SIZE SPREAD, FREEZE and SCAN SYNC
        {
            setParameter (processor, "grPanSpread", (float) ((b / 160) % 3) * 50.0f);
            setParameter (processor, "grSizeSpread", (float) ((b / 160) % 4) * 33.0f);
            setParameter (processor, "grFreeze", (float) ((b / 320) % 2));
            setParameter (processor, "grScanSync", (float) ((b / 480) % 2));
            setParameter (processor, "grScan", (float) ((b / 160) % 5) - 2.0f);
        }
        if (b % 450 == 0)
            setParameter (processor, "smpLoop", (float) ((b / 450) % 3));    // One-shot, Loop, Loop until release
        if (b % 70 == 0)
            setParameter (processor, "chopOvertone", (float) ((b / 70) % 5) * 50.0f);   // 0, 50, 100, 150, 200 %
        if (b % 110 == 0)
            setParameter (processor, "chopComb", (float) (1 + (b / 110) % 32));

        // Noise, Fold and the grain knobs (S6): without these the allocation check never ran the
        // noise generator, the folder with its oversampling filters, or the grain settings
        // hand-over. The periods are different (and mostly prime), so the values meet in many
        // combinations during the 20 s.
        if (b % 90 == 0)
            setParameter (processor, "noiseLevel", (float) ((b / 90) % 5) * 25.0f);        // 0, 25 ... 100 %
        if (b % 170 == 0)
            setParameter (processor, "foldDrive", 1.0f + (float) ((b / 170) % 4) * 3.0f);  // 1, 4, 7, 10
        if (b % 130 == 0)
            setParameter (processor, "foldMix", (float) ((b / 130) % 5) * 25.0f);          // 0 skips the fold

        // Filter character (v1.8.0): mode changes start a crossfade, resonance and drive move
        // the filter between its linear and saturating paths.
        if (b % 115 == 0)
            setParameter (processor, "filterMode", (float) ((b / 115) % 4));               // Low-pass, High-pass, Band-pass, Notch
        if (b % 105 == 0)
            setParameter (processor, "filterRes", (float) ((b / 105) % 5) * 25.0f);        // 0 (linear) ... 100 % (self-oscillation)
        if (b % 135 == 0)
            setParameter (processor, "filterDrive", (float) ((b / 135) % 5) * 25.0f);     // 0 (linear) ... 100 %

        // Filter envelope and velocity (v1.8.0): octaves added to the cutoff, both signs.
        if (b % 95 == 0)
            setParameter (processor, "filterEnvAmt", (float) ((b / 95) % 5) * 2.5f - 5.0f);    // -5 ... +5 octaves
        if (b % 85 == 0)
            setParameter (processor, "filterAttack", (b / 85) % 2 == 0 ? 0.001f : 0.2f);
        if (b % 75 == 0)
            setParameter (processor, "filterDecay", (b / 75) % 2 == 0 ? 0.05f : 1.0f);
        if (b % 65 == 0)
            setParameter (processor, "filterSustain", (float) ((b / 65) % 3) * 0.5f);
        if (b % 55 == 0)
            setParameter (processor, "filterRelease", (b / 55) % 2 == 0 ? 0.01f : 2.0f);
        if (b % 45 == 0)
            setParameter (processor, "filterVel", (float) ((b / 45) % 3) * 2.0f);             // 0, 2, 4 octaves
        if (b % 50 == 0)
            setParameter (processor, "grPos", (float) ((b / 50) % 5) * 0.25f);
        if (b % 150 == 0)
            setParameter (processor, "grScan", (float) ((b / 150) % 5) - 2.0f);            // -2 ... 2 x the file's speed
        if (b % 95 == 0)
            setParameter (processor, "grSize", 5.0f + (float) ((b / 95) % 4) * 165.0f);    // 5 ... 500 ms
        if (b % 85 == 0)
            setParameter (processor, "grDensity", 1.0f + (float) ((b / 85) % 4) * 66.0f);  // 1 ... 199 per second
        if (b % 65 == 0)
            setParameter (processor, "grSpray", (float) ((b / 65) % 5) * 0.25f);
        if (b % 75 == 0)
            setParameter (processor, "grJitter", (float) ((b / 75) % 5) * 25.0f);          // cents

        // v1.9.0 modulation: the LFO on all three depths in every shape, synced and free, the
        // Voices limit, and pitch bend and the mod wheel moving mid-block.
        if (b % 60 == 0)
            setParameter (processor, "lfoShape", (float) ((b / 60) % 5));                  // Sine ... Random
        if (b % 160 == 0)
            setParameter (processor, "lfoSync", (float) ((b / 160) % 2));
        if (b % 55 == 0)
            setParameter (processor, "lfoRate", 0.02f + (float) ((b / 55) % 4) * 6.0f);   // 0.02 ... 18 Hz
        if (b % 70 == 0)
            setParameter (processor, "lfoPitch", (float) ((b / 70) % 3) * 6.0f - 6.0f);   // -6, 0, +6 st
        if (b % 80 == 0)
            setParameter (processor, "lfoCutoff", (float) ((b / 80) % 3) * 2.0f - 2.0f);  // -2, 0, +2 oct
        if (b % 90 == 0)
            setParameter (processor, "lfoAmp", (float) ((b / 90) % 3) * 50.0f);           // 0, 50, 100 %
        if (b % 120 == 0)
            setParameter (processor, "voiceCount", (float) (1 + (b / 120) % 16));
        if (b % 3 == 0)
            midi.addEvent (juce::MidiMessage::pitchWheel (1, 8192 + (int) (8000.0 * std::sin (b * 0.05))), 100);
        if (b % 5 == 0)
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, (b / 5) % 128), 200);
        if (b % 500 == 499)
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 121, 0), 300);           // reset all controllers

        // v1.16.2: aftertouch on all three routes (channel and polyphonic), CHORD through every
        // type, and learnt knobs (absolute, and an encoder stepping around 64) moving parameters.
        if (b % 45 == 0)
            setParameter (processor, "atCutoff", (float) ((b / 45) % 3) * 2.0f - 2.0f);   // -2, 0, +2 oct
        if (b % 50 == 0)
            setParameter (processor, "atAmp", (float) ((b / 50) % 3) * 50.0f);          // 0, 50, 100 %
        if (b % 55 == 0)
            setParameter (processor, "atVibrato", (float) ((b / 55) % 2) * 60.0f);       // 0, 60 cents
        if (b % 105 == 0)
            setParameter (processor, "chord", (float) ((b / 105) % 14));
        if (b % 4 == 0)
            midi.addEvent (juce::MidiMessage::channelPressureChange (1, (b / 4) % 128), 150);
        if (b % 6 == 0)
            midi.addEvent (juce::MidiMessage::aftertouchChange (1, 60 + (b / 6) % 12, (b * 7) % 128), 160);
        if (b % 9 == 0)
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 74, (b / 9) % 128), 170);   // CUTOFF, absolute
        if (b % 11 == 0)
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 71, (b / 11) % 2 == 0 ? 65 : 63), 180);   // RESONANCE, relative

        // v1.11.0 playing and pattern features: GLIDE, LEGATO (it acts at Voices 1, above), HOLD
        // switched on and off with keys held, LENGTH, and ties and slides written into the
        // pattern while it plays (the editor's tools and undo do the same on the message thread).
        if (b % 100 == 0)
            setParameter (processor, "glide", (float) ((b / 100) % 3) * 150.0f);           // 0, 150, 300 ms
        if (b % 130 == 0)
            setParameter (processor, "legato", (float) ((b / 130) % 2));
        if (b % 140 == 0)
            setParameter (processor, "hold", (float) ((b / 140) % 2));
        if (b % 110 == 0)
            setParameter (processor, "seqLength", (float) (1 + (b / 110) % 16));
        // v1.18.3 ARP: Off a seventh of the time, then every order, over 1 to 4 octaves, with CHORD, HOLD,
        // RUN, ENTER and the pattern moving under it. Set often: each state applied on the other
        // thread puts it back to Off.
        if (b % 2 == 0)
            setParameter (processor, "arp", (float) ((b / 58) % 7));
        if (b % 83 == 0)
            setParameter (processor, "arpOct", (float) (1 + (b / 83) % 4));
        if (b % 170 == 0)
            setParameter (processor, "seqOn", (float) (1 - (b / 170) % 2));
        if (b % 230 == 0)
            processor.setNoteEntryArmed ((b / 230) % 3 == 2);
        // v1.12.0 "Fourier": CUSTOM (the wavetables, their crossfades and the new spectra the
        // other thread publishes), NAIVE (also on Random and CHOP), HARMONICS stepping.
        if (b % 75 == 0)
            setParameter (processor, "custom", (float) ((b / 75) % 2));
        if (b % 125 == 0)
            setParameter (processor, "naive", (float) ((b / 125) % 2));
        if (b % 7 == 0)
            setParameter (processor, "harmonics", (float) (1 + (b / 7) % 32));
        // v1.13.0: the ring modulator and FM switching on and off (gliding in and out), on every
        // source, with the carrier tracking the pitch (bend, LFO, glide) or fixed.
        if (b % 65 == 0)
            setParameter (processor, "ringMix", (float) ((b / 65) % 3) * 50.0f);         // 0 skips the ring
        if (b % 85 == 0)
            setParameter (processor, "fmIndex", (float) ((b / 85) % 3) * 5.0f);          // 0 skips FM
        if (b % 105 == 0)
            setParameter (processor, "ringRatio", 0.5f + (float) ((b / 105) % 4) * 2.5f); // 0.5 ... 8
        if (b % 125 == 0)
            setParameter (processor, "ringTrack", (float) ((b / 125) % 2));
        if (b % 95 == 0)
            setParameter (processor, "ringHz", 1.0f + (float) ((b / 95) % 3) * 2499.0f);  // 1, 2500, 4999 Hz
        // v1.13.0: CHARACTER, switched in and out (MIX 0 skips it) and through its six kernel sets.
        if (b % 115 == 0)
            setParameter (processor, "characterMix", (float) ((b / 115) % 3) * 50.0f);  // 0, 50, 100 %
        if (b % 40 == 0)
            setParameter (processor, "characterType", (float) ((b / 40) % 6));
        // v1.14.0 "Feedback": all three routes on from the first block and moving (through both
        // signs; now and then one at 0, which switches it off and on again), and TUNE moving, so
        // the comb's delay glides over the whole buffer, and voices ring on after their release.
        if (b % 35 == 0)
            setParameter (processor, "fbPitch", (float) ((b / 35) % 5) * 50.0f - 100.0f + ((b / 35) % 5 == 2 ? 30.0f : 0.0f));   // -100, -50, 30, 50, 100
        if (b % 45 == 0)
            setParameter (processor, "fbFold", 100.0f - (float) ((b / 45) % 5) * 50.0f + ((b / 45) % 7 == 3 ? 0.0f : 10.0f));    // ... and now and then 0
        if (b % 55 == 0)
            setParameter (processor, "fbDelay", (b / 55) % 6 == 5 ? 0.0f : (float) ((b / 55) % 5) * 49.0f - 98.0f + 10.0f);     // -88 ... 98, and 0
        if (b % 25 == 0)
            setParameter (processor, "fbTune", 0.25f + (float) ((b / 25) % 4) * 1.25f);   // 0.25, 1.5, 2.75, 4
        // v1.15.0 "Space": the chorus on from the first block, switched off now and then (its fade
        // to 0 ends, the stage is skipped, and it starts again, clearing and filling its lines),
        // with RATE and DEPTH moving over their whole ranges.
        if (b % 60 == 0)
            setParameter (processor, "chorusMix", (b / 60) % 4 == 3 ? 0.0f : 30.0f + (float) ((b / 60) % 3) * 35.0f);   // 30, 65, 100, and 0
        if (b % 70 == 0)
            setParameter (processor, "chorusRate", (b / 70) % 2 == 0 ? 0.05f : 5.0f);
        if (b % 50 == 0)
            setParameter (processor, "chorusDepth", (float) ((b / 50) % 3) * 50.0f);          // 0, 50, 100 %
        // v1.15.0 "Space": the echo on from the first block, now and then faded to 0 and back (which
        // clears its lines), its TIME, SYNC, division, FEEDBACK, TONE and PING-PONG all moving, so
        // the delay glides over the whole line, up to 3 s.
        if (b % 75 == 0)
            setParameter (processor, "echoMix", (b / 75) % 4 == 3 ? 0.0f : 30.0f + (float) ((b / 75) % 3) * 35.0f);   // 30, 65, 100 %, and 0
        if (b % 50 == 0)
            setParameter (processor, "echoSync", (float) ((b / 50) % 2));
        if (b % 30 == 0)
            setParameter (processor, "echoDivision", (float) ((b / 30) % 9));
        if (b % 40 == 0)
            setParameter (processor, "echoTime", (b / 40) % 3 == 0 ? 1.0f : (b / 40) % 3 == 1 ? 2000.0f : 250.0f);
        if (b % 60 == 0)
            setParameter (processor, "echoFeedback", (float) ((b / 60) % 3) * 47.5f);   // 0, 47.5, 95 %
        if (b % 70 == 0)
            setParameter (processor, "echoTone", (b / 70) % 2 == 0 ? 500.0f : 20000.0f);
        if (b % 90 == 0)
            setParameter (processor, "echoPingPong", (float) ((b / 90) % 2));
        // v1.15.0: the pitch envelope, both signs up to +-48 and now and then 0 (which skips it),
        // DECAY from 1 ms to 5 s, so the sources (and the grains, reading ahead) follow it and notes
        // start, end and slide with it running.
        if (b % 60 == 0)
            setParameter (processor, "pitchEnvAmount", std::array<float, 4> { -41.0f, 7.0f, 48.0f, 0.0f }[(size_t) ((b / 60) % 4)]);   // semitones
        if (b % 50 == 0)
            setParameter (processor, "pitchEnvDecay", (b / 50) % 3 == 0 ? 1.0f : (b / 50) % 3 == 1 ? 100.0f : 5000.0f);   // ms

        if (b % 45 == 0)
        {
            const int k = (b / 45) % StepSequencer::numSteps;
            processor.setSequencerStep (k, { true, 48 + k, 100, (b / 45) % 3 == 0, (b / 45) % 3 == 1 });
        }

        inAudioCallback = true;
        processor.processBlock (buffer, midi);
        inAudioCallback = false;
        arpBlocks += processor.getArpShown().playingNote >= 0 && processor.getSequencerPlayhead() >= 0 ? 1 : 0;
        for (int i = 0; i < StepSequencer::numSteps; ++i)
            arpSteps += processor.getArpStepNote (i) >= 0 ? 1 : 0;
    }

    stop = true;
    swapper.join();
    processor.releaseResources();
    wavFile.deleteFile();

    char what[200];
    std::snprintf (what, sizeof (what), "processBlock made no allocations (%ld) and no frees (%ld) over %d blocks, with %d sample swaps on another thread",
                   audioThreadAllocations.load(), audioThreadFrees.load(), blocks, swaps.load());
    check (audioThreadAllocations.load() == 0 && audioThreadFrees.load() == 0, what);
    std::snprintf (what, sizeof (what), "the arpeggiator played in many of them (%d blocks)", arpBlocks);
    check (arpBlocks > blocks / 8 && arpSteps > arpBlocks, what);
    check (swaps.load() > 10, "the other thread really did replace the sample while audio ran");

    // v1.18.2 Record what you play (Standalone): armed, recording, the tail and the 1:00 limit on
    // the audio thread copy into the buffer allocated when Record was chosen, nothing more.
    std::printf ("\nRecord what you play\n");
    {
        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Standalone);
        NeonSynthProcessor standalone;
        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
        standalone.getMidiLearn().setDefaultFile ({});
        setParameter (standalone, "seqSync", 0.0f);
        standalone.setRateAndBufferSizeDetails (testRate, testBlockSize);
        standalone.prepareToPlay (testRate, testBlockSize);
        auto* recorder = standalone.getRecorder();
        check (recorder != nullptr && recorder->arm (testRate), "the Standalone's recorder arms (its buffer allocated here, not in processBlock)");

        audioThreadAllocations = 0;
        audioThreadFrees = 0;
        bool sawTail = false, sawTake = false;
        for (int round = 0; round < 3; ++round)
        {
            for (int b = 0; b < (int) (70.0 * testRate / testBlockSize) && ! sawTake; ++b)
            {
                midi.clear();
                if (b == 20)
                    midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 33);
                if (b == 200)
                    midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
                if (round == 1 && b == 10)
                    setParameter (standalone, "seqOn", 1.0f);   // the second take starts with the sequencer
                if (round == 0 && b == 150)
                    recorder->stop();   // the tail, ended by the release dying away
                if (round == 1 && (b == 400 || b == 402))
                    recorder->stop();   // the tail, then cut
                sawTail = sawTail || recorder->getState() == Recorder::State::tail;
                inAudioCallback = true;
                standalone.processBlock (buffer, midi);   // round 2: the 1:00 limit (the sequencer plays on)
                inAudioCallback = false;
                sawTake = recorder->getState() == Recorder::State::take;
            }
            check (sawTake, round == 0 ? "take 1 completes (the tail dies away)" : round == 1 ? "take 2 completes (the tail cut)" : "take 3 completes at the limit");
            if (round == 2)
                check (recorder->getNumSamples() == Recorder::maxSamplesFor (testRate), "cut at exactly 1:00");
            recorder->collect();
            recorder->arm (testRate);
            sawTake = false;
        }
        recorder->stop();
        char recWhat[160];
        std::snprintf (recWhat, sizeof (recWhat), "recording made no allocations (%ld) and no frees (%ld) on the audio thread",
                       audioThreadAllocations.load(), audioThreadFrees.load());
        check (sawTail && audioThreadAllocations.load() == 0 && audioThreadFrees.load() == 0, recWhat);
    }

    // Not about allocation: the filter envelope (v1.8.0) through the whole processor.
    std::printf ("\nFilter envelope\n");
    {
        const auto pluck = renderNote ([] (juce::AudioProcessor& p)
        {
            setParameter (p, "filterEnvAmt", 4.0f);    // +4 octaves at the peak: 200 Hz -> 3.2 kHz
            setParameter (p, "filterAttack", 0.005f);
            setParameter (p, "filterDecay", 0.2f);
            setParameter (p, "filterSustain", 0.0f);
        }, 0.8);
        const double early = brightness (pluck, 0.010), sustained = brightness (pluck, 0.450);
        std::printf ("    brightness 10-30 ms %.4f, at sustain %.4f\n", early, sustained);
        check (early > 4.0 * sustained, "with +4 octaves the note is much brighter during attack and decay than at sustain");

        // At amount 0 the envelope's times must change nothing, bit for bit (release included).
        const auto times = [] (float attack, float decay, float sustain, float release)
        {
            return [=] (juce::AudioProcessor& p)
            {
                setParameter (p, "filterAttack", attack);
                setParameter (p, "filterDecay", decay);
                setParameter (p, "filterSustain", sustain);
                setParameter (p, "filterRelease", release);
            };
        };
        check (renderNote (times (0.01f, 0.3f, 0.5f, 0.3f), 1.0) == renderNote (times (2.0f, 0.02f, 1.0f, 5.0f), 1.0),
               "at amount 0 the filter envelope's times don't change the output");
    }

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
