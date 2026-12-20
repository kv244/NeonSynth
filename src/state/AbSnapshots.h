// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include "state/PresetManager.h"

class NeonSynthProcessor;

/**
    A/B compare (v1.18.2): two versions of the whole sound, the one heard and the other.

    A snapshot is exactly what a preset holds (PresetManager::Snapshot: the session's state with
    the preset's name). The heard slot is the live sound: edits, preset loads and SAVE act on it.
    The other slot is kept as a snapshot. Choosing the other slot stores the heard one and puts
    the other back (PresetManager::restoreSnapshot(), which keeps the window's view settings).
    A fresh processor hears A with B empty; the first choice of B copies the heard sound into B.

    Kept by the processor while it lives (closing the editor keeps it), never saved with the
    session or a preset, and no parameter: with B empty nothing here touches the audio, so a
    session and its render are exactly as before (tests/compare_versions.py).

    Loudness match, always on while B is set. Each slot's loudness is measured by rendering a
    short reference offline, on the message thread, with a private NeonSynthProcessor given the
    slot's snapshot: a C major chord (C3 G3 E4, velocity 100) held for 1.5 s at 48 kHz, its RMS
    over both channels. The same notes for both slots, so the comparison does not depend on what
    the player happens to play, and nothing runs on the audio thread. The louder slot is played
    quieter by the difference (never louder, at most maxTrimDb), as a gain the processor glides
    to at the very end of its chain (getTrimGain(), one atomic float). A slot is measured when it
    is stored (a choice of A or B), and the heard slot again once it has stopped changing for a
    second (the timer compares the live sound with the last one measured, four times a second).
    A reference under silenceDb (a sound that does not answer the chord, e.g. a sequencer mode
    that ignores the keyboard) is not matched. Why a render rather than measuring the output while
    each slot is heard: the live level depends on what is played (a chord on A, one note on B),
    and the slot not heard could not be measured at all. A render costs about 10 ms (Release).
    (The private processor is a whole NeonSynthProcessor: with the developer's NEONSYNTH_MIDILOG
    set, each render starts a MIDI log of its own, as every instance does.)

    Message thread only, except getTrimGain().
*/
class AbSnapshots : public juce::ChangeBroadcaster,
                    private juce::Timer
{
public:
    enum class Slot { a, b };

    static constexpr float maxTrimDb = 24.0f;      ///< the largest trim the match applies
    static constexpr float shownTrimDb = 0.1f;     ///< smaller trims are not mentioned in the tooltip
    static constexpr float silenceDb = -90.0f;     ///< a quieter reference is not matched

    AbSnapshots (NeonSynthProcessor& processor, PresetManager& presets);
    ~AbSnapshots() override;

    Slot getHeard() const noexcept   { return heard; }
    bool isBSet() const noexcept     { return bSet; }

    /** A and B are the same sound (as of the last check: a choice, a copy or the timer). */
    bool areEqual() const noexcept   { return bSet && equal; }

    /** Click on A or B: the heard slot keeps its edits and the other is loaded. B while empty:
        the heard sound is copied into B, which is then heard. False if a snapshot was refused. */
    bool choose (Slot slot);

    /** Copies one slot onto the other (the right-click menu; [A>B] is copy (heard, other)). Onto
        the heard slot the snapshot is loaded; copying A onto an empty B sets B. */
    bool copy (Slot from, Slot to);

    /** B empty again; if B was heard, A is loaded and heard. */
    void clearB();

    /** The trim in force on the heard slot, dB, 0 or below. */
    float getTrimDb() const noexcept   { return trimDb; }

    /** "B: played 1.8 dB quieter, to match A's loudness", or empty under shownTrimDb. */
    juce::String describeTrim() const;

    /** Audio thread: the gain to glide to at the end of the chain (1 while B is empty). */
    float getTrimGain() const noexcept   { return trimGain.load (std::memory_order_relaxed); }

    /** The comparison the timer runs: equality, and the heard slot's loudness once it has
        settled. Public for the tests, which do not wait for the timer. */
    void refresh (bool measureNow = false);

    /** The reference render's level in dBFS for a state (the tests check it against the gain). */
    float measureDb (const juce::MemoryBlock& state);

    /** How many reference renders were made (for the tests). */
    int getNumMeasurements() const noexcept   { return numMeasurements; }

    static constexpr int refreshHz = 4;
    static constexpr int settleMs = 1000;   ///< the heard slot is measured again after this long unchanged

private:
    struct Stored
    {
        PresetManager::Snapshot snapshot;   ///< unused for the heard slot, which is live
        juce::String sound;                 ///< the snapshot as compared (soundOf)
        float loudnessDb = 0.0f;
        bool measured = false;
    };

    static int index (Slot s) noexcept       { return s == Slot::a ? 0 : 1; }
    static Slot otherOf (Slot s) noexcept    { return s == Slot::a ? Slot::b : Slot::a; }

    /** A state as compared: no view settings, no embedded sample's text (its hash stays). */
    static juce::String soundOf (const juce::MemoryBlock& state);
    juce::String liveSound();

    /** The heard sound into a slot (not the heard one's own record). */
    void store (Slot slot);

    /** The loudness of a slot, measured now if it is not known. The heard slot is live. */
    float loudnessOf (Slot slot);

    void updateTrim();
    void setTrim (float db);
    void changed();

    void timerCallback() override   { refresh(); }

    NeonSynthProcessor& owner;
    PresetManager& presetManager;
    std::array<Stored, 2> slots;
    Slot heard = Slot::a;
    bool bSet = false, equal = false;
    float trimDb = 0.0f;
    std::atomic<float> trimGain { 1.0f };

    juce::String lastLiveSound;              // the timer: the live sound when last seen ...
    juce::uint32 lastLiveChangeMs = 0;       // ... when it last changed ...
    bool liveNeedsMeasuring = false;         // ... and whether its loudness is out of date
    int numMeasurements = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AbSnapshots)
};
