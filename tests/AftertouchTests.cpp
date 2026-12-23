// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Aftertouch (v1.16.2): dsp/Aftertouch.h through the processor. Sine, filter off, width 0,
    sustain 1, one held note unless said otherwise.

      - Every route at 0: full channel pressure changes nothing, bit for bit.
      - AT -> AMP 100%: without pressure the note is silent; at full pressure it is the note's
        own level (never above); at 50% and no pressure it is half.
      - A note that starts under channel pressure already sent hears it (the synth remembers).
      - Polyphonic aftertouch reaches only its own key: with AMP 100% and pressure on one of two
        keys, the output is that key's alone, bit for bit. With CHORD on (v1.17.0), pressure on
        the played key reaches every note of its chord, as loud as channel pressure makes it.
      - AT -> CUTOFF opens a low-passed saw; AT -> VIBRATO moves the pitch; both stay finite.
      - The PRESSURE bar's value follows the last message.

    Build with CMake:  cmake --build build --target AftertouchTests; run it, it exits non-zero on failure.
*/
#include "plugin/NeonSynthProcessor.h"
#include "dsp/Modulation.h"   // the pressure the modulation shows (getModulation)
#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <vector>

namespace
{
    int failures = 0;

    void check (bool condition, const char* what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what);
        if (! condition)
            ++failures;
    }

    constexpr double rate = 48000.0;
    constexpr int blockSize = 64;

    void setParameter (juce::AudioProcessor& p, const juce::String& id, float value)
    {
        for (auto* param : p.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param); ranged != nullptr && ranged->getParameterID() == id)
                ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
    }

    using Configure = std::function<void (NeonSynthProcessor&)>;

    /** The left channel of 0.4 s; `first` is played in the first block (after the defaults below and `configure`). */
    std::vector<float> render (const Configure& configure, const juce::MidiBuffer& first, float* pressureShown = nullptr)
    {
        auto p = std::make_unique<NeonSynthProcessor>();
        setParameter (*p, "waveform", 0.0f);
        setParameter (*p, "filterEnabled", 0.0f);
        setParameter (*p, "width", 0.0f);
        setParameter (*p, "sustain", 1.0f);
        setParameter (*p, "attack", 0.001f);
        configure (*p);
        p->setRateAndBufferSizeDetails (rate, blockSize);
        p->prepareToPlay (rate, blockSize);

        std::vector<float> audio;
        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi (first);
        for (int done = 0; done < (int) (0.4 * rate); done += blockSize)
        {
            p->processBlock (buffer, midi);
            midi.clear();
            audio.insert (audio.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + blockSize);
        }
        if (pressureShown != nullptr)
            *pressureShown = p->getModulation().getPressurePosition();
        return audio;
    }

    /** The peak over the last 0.2 s (after every glide has settled). */
    float tailPeak (const std::vector<float>& a)
    {
        float peak = 0.0f;
        for (size_t i = a.size() / 2; i < a.size(); ++i)
            peak = std::max (peak, std::abs (a[i]));
        return peak;
    }

    bool finite (const std::vector<float>& a)
    {
        for (const float x : a)
            if (! std::isfinite (x))
                return false;
        return true;
    }

    juce::MidiBuffer note (int n, int pressure = -1, int polyPressure = -1)
    {
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
        if (pressure >= 0)
            m.addEvent (juce::MidiMessage::channelPressureChange (1, pressure), 1);
        if (polyPressure >= 0)
            m.addEvent (juce::MidiMessage::aftertouchChange (1, n, polyPressure), 1);
        return m;
    }

    const Configure none = [] (NeonSynthProcessor&) {};
}

int main()
{
    const auto plain = render (none, note (60));
    const float level = tailPeak (plain);

    float shown = 0.0f;
    check (render (none, note (60, 127), &shown) == plain, "every route at 0: full pressure changes nothing, bit for bit");
    check (std::abs (shown - 1.0f) < 1.0e-6f, "the PRESSURE bar shows the last message (127 = 1)");

    const auto amp = [] (float pct) { return [pct] (NeonSynthProcessor& p) { setParameter (p, "atAmp", pct); }; };
    check (tailPeak (render (amp (100.0f), note (60))) < 1.0e-6f, "AT -> AMP 100%: silent without pressure");
    check (std::abs (tailPeak (render (amp (100.0f), note (60, 127))) - level) < 1.0e-4f * level + 1.0e-6f,
           "AT -> AMP 100%: full pressure brings the note to its own level");
    check (std::abs (tailPeak (render (amp (50.0f), note (60))) - 0.5f * level) < 0.01f * level, "AT -> AMP 50%: half without pressure");

    {
        juce::MidiBuffer first;   // the pressure arrives before the note
        first.addEvent (juce::MidiMessage::channelPressureChange (1, 127), 0);
        first.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 5);
        check (std::abs (tailPeak (render (amp (100.0f), first)) - level) < 1.0e-4f * level + 1.0e-6f,
               "a note that starts under channel pressure hears it");
    }
    {
        juce::MidiBuffer both;
        both.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        both.addEvent (juce::MidiMessage::noteOn (1, 67, (juce::uint8) 100), 0);
        both.addEvent (juce::MidiMessage::aftertouchChange (1, 60, 127), 1);
        check (render (amp (100.0f), both) == render (amp (100.0f), note (60, -1, 127)),
               "polyphonic aftertouch reaches only its own key (bit for bit)");
    }
    {
        // v1.17.0: with CHORD on, pressure on the key presses its whole chord (Sus4: C, F, G),
        // as channel pressure does, not the root alone.
        const Configure chordAmp = [] (NeonSynthProcessor& p) { setParameter (p, "chord", 7.0f); setParameter (p, "atAmp", 100.0f); };
        const float viaChannel = tailPeak (render (chordAmp, note (60, 127)));
        const float viaPoly    = tailPeak (render (chordAmp, note (60, -1, 127)));
        check (viaChannel > 0.0f && std::abs (viaPoly - viaChannel) < 1.0e-4f * viaChannel,
               "CHORD: polyphonic pressure on the played key reaches every note of its chord");
    }
    {
        // Under the sustain pedal, pressure 0 after the key is up still reaches the whole chord
        // (AT -> AMP 100%: no pressure is silence), so no chord note stays swollen.
        const Configure chordAmp = [] (NeonSynthProcessor& p) { setParameter (p, "chord", 7.0f); setParameter (p, "atAmp", 100.0f); };
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
        m.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        m.addEvent (juce::MidiMessage::aftertouchChange (1, 60, 127), 1);
        m.addEvent (juce::MidiMessage::noteOff (1, 60), 20);
        m.addEvent (juce::MidiMessage::aftertouchChange (1, 60, 0), 30);
        check (tailPeak (render (chordAmp, m)) < 1.0e-6f, "CHORD: pressure released after the key is up (pedal down) reaches every chord note");
    }
    {
        // An older key held while CHORD is on has no voice of its own: its pressure does not reach
        // the new chord's note of the same pitch (F under the C Sus4 chord C F G).
        const Configure chordAmp = [] (NeonSynthProcessor& p) { setParameter (p, "chord", 7.0f); setParameter (p, "atAmp", 100.0f); };
        juce::MidiBuffer clean, older;
        for (auto* m : { &clean, &older })
        {
            m->addEvent (juce::MidiMessage::noteOn (1, 65, (juce::uint8) 100), 0);
            m->addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 2);
            m->addEvent (juce::MidiMessage::aftertouchChange (1, 60, 127), 3);
        }
        older.addEvent (juce::MidiMessage::aftertouchChange (1, 65, 0), 4);
        check (render (chordAmp, older) == render (chordAmp, clean), "CHORD: an older key's pressure leaves the new chord alone (bit for bit)");
    }
    {
        // Pedal down, C4 Sus4 pressed hard, then C5 Sus4: easing C4's pressure to 0 is not a pitch of
        // the new chord, so it still reaches the pedalled C4 (the sound changes).
        const Configure chordAmp = [] (NeonSynthProcessor& p) { setParameter (p, "chord", 7.0f); setParameter (p, "atAmp", 100.0f); };
        juce::MidiBuffer held, eased;
        for (auto* m : { &held, &eased })
        {
            m->addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
            m->addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
            m->addEvent (juce::MidiMessage::aftertouchChange (1, 60, 127), 1);
            m->addEvent (juce::MidiMessage::noteOn (1, 72, (juce::uint8) 100), 2);
            m->addEvent (juce::MidiMessage::aftertouchChange (1, 72, 127), 3);
        }
        eased.addEvent (juce::MidiMessage::aftertouchChange (1, 60, 0), 4);
        check (render (chordAmp, eased) != render (chordAmp, held), "CHORD: an older key off the new chord's pitches still eases its own pedalled note");
    }
    {
        // Pedal down: C4 Sus4 (C4 F4 G4) pressed, then G3 Sus4 (G3 C4 D4) pressed, then C4's key eased
        // to 0. Its F4 and G4 fall silent, while the C4 that G3's chord now plays keeps G3's pressure:
        // the tail is G3's chord alone.
        const Configure chordAmp = [] (NeonSynthProcessor& p) { setParameter (p, "chord", 7.0f); setParameter (p, "atAmp", 100.0f); };
        juce::MidiBuffer three, alone;
        three.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
        three.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        three.addEvent (juce::MidiMessage::aftertouchChange (1, 60, 127), 1);
        for (auto* m : { &three, &alone })
        {
            m->addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 2);
            m->addEvent (juce::MidiMessage::noteOn (1, 55, (juce::uint8) 100), 2);
            m->addEvent (juce::MidiMessage::aftertouchChange (1, 55, 127), 3);
        }
        three.addEvent (juce::MidiMessage::aftertouchChange (1, 60, 0), 4);
        const float t = tailPeak (render (chordAmp, three)), a = tailPeak (render (chordAmp, alone));
        check (a > 0.0f && std::abs (t - a) < 0.02f * a, "CHORD: an older chord's key eases its own notes, not a newer chord's note of the same pitch");
    }
    {
        // C3 Sus4 (C3 F3 G3) released, then D3 Sus4 (D3 G3 A3) pressed hard at once: G3 is in both, and
        // the pressure on D3 swells only the new chord, not C3's G3 in its release. A long release
        // keeps that old G3 sounding; with AT -> AMP 100% it stays silent only if no pressure reaches it.
        const Configure chordAmp = [] (NeonSynthProcessor& p)
        {
            setParameter (p, "chord", 7.0f); setParameter (p, "atAmp", 100.0f); setParameter (p, "release", 5.0f);
        };
        juce::MidiBuffer shared, alone;
        shared.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100), 0);
        shared.addEvent (juce::MidiMessage::noteOff (1, 48), 10);
        for (auto* m : { &shared, &alone })
        {
            m->addEvent (juce::MidiMessage::noteOn (1, 50, (juce::uint8) 100), 20);
            m->addEvent (juce::MidiMessage::aftertouchChange (1, 50, 127), 21);
        }
        const float s2 = tailPeak (render (chordAmp, shared)), a = tailPeak (render (chordAmp, alone));
        check (a > 0.0f && std::abs (s2 - a) < 0.01f * a, "CHORD: pressure on a new chord leaves the last chord's releasing note of the same pitch alone");
    }
    {
        // CHORD Off: a key released and pressed again with pressure swells both voices, the new one
        // and the old one in its release, as juce::Synthesiser always did (sessions unchanged).
        const Configure longRelease = [] (NeonSynthProcessor& p) { setParameter (p, "atAmp", 100.0f); setParameter (p, "release", 5.0f); };
        juce::MidiBuffer twice, once;
        twice.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        twice.addEvent (juce::MidiMessage::noteOff (1, 60), 10);
        for (auto* m : { &twice, &once })
        {
            m->addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 20);
            m->addEvent (juce::MidiMessage::aftertouchChange (1, 60, 127), 21);
        }
        check (tailPeak (render (longRelease, twice)) > 1.05f * tailPeak (render (longRelease, once)),
               "CHORD Off: pressure on a repeated key still reaches its releasing voice too");
    }
    {
        const Configure dark = [] (NeonSynthProcessor& p)
        {
            setParameter (p, "waveform", 3.0f);   // sawtooth
            setParameter (p, "filterEnabled", 1.0f);
            setParameter (p, "cutoff", 200.0f);
            setParameter (p, "atCutoff", 4.0f);
        };
        const auto closed = render (dark, note (48)), open = render (dark, note (48, 127));
        double eClosed = 0.0, eOpen = 0.0;
        for (size_t i = closed.size() / 2; i < closed.size(); ++i)   // the slope's energy: the highs count most
        {
            eClosed += (closed[i] - closed[i - 1]) * (closed[i] - closed[i - 1]);
            eOpen   += (open[i] - open[i - 1]) * (open[i] - open[i - 1]);
        }
        check (eOpen > eClosed * 4.0 && finite (open), "AT -> CUTOFF opens the filter");
    }
    {
        const Configure vib = [] (NeonSynthProcessor& p) { setParameter (p, "atVibrato", 100.0f); };
        const auto moved = render (vib, note (60, 127));
        check (moved != plain && finite (moved), "AT -> VIBRATO moves the pitch, finite");
    }

    {
        // v1.18.3: the knob moved while a note is held without pressure glides (20 ms); it stepped by
        // the whole change at the block's edge before.
        for (const float to : { 100.0f, 40.0f, 0.0f })
        {
            const float from = to == 0.0f ? 100.0f : 0.0f;
            auto p = std::make_unique<NeonSynthProcessor>();
            setParameter (*p, "filterEnabled", 0.0f);
            setParameter (*p, "width", 0.0f);
            setParameter (*p, "sustain", 1.0f);
            setParameter (*p, "atAmp", from);
            p->setRateAndBufferSizeDetails (rate, blockSize);
            p->prepareToPlay (rate, blockSize);
            std::vector<float> audio;
            juce::AudioBuffer<float> buffer (2, blockSize);
            juce::MidiBuffer midi (note (57));
            for (int k = 0; k < 300; ++k)
            {
                if (k == 153)   // not at a zero crossing of the 220 Hz sine, where a step would not show
                    setParameter (*p, "atAmp", to);
                p->processBlock (buffer, midi);
                midi.clear();
                audio.insert (audio.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + blockSize);
            }
            // The 220 Hz sine's own largest step at full level, plus the glide's at most.
            const float own = level * (float) (juce::MathConstants<double>::twoPi * 220.0 / rate);
            float most = 0.0f;
            for (size_t i = 100 * (size_t) blockSize; i < audio.size(); ++i)
                most = std::max (most, std::abs (audio[i] - audio[i - 1]));
            const float wanted = level * (1.0f - to * 0.01f);
            check (most < 1.2f * own,
                   "AT -> AMP moved on a held note glides: no step above the note's own");
            float settled = 0.0f;
            for (size_t i = audio.size() - 4800; i < audio.size(); ++i)
                settled = std::max (settled, std::abs (audio[i]));
            check (std::abs (settled - wanted) < 0.01f * level, "    and it arrives at the new depth");
        }
    }

    std::printf (failures == 0 ? "\nALL PASSED (0 failures)\n" : "\nFAILED (%d failures)\n", failures);
    return failures == 0 ? 0 : 1;
}
