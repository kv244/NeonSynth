// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include "sequencer/Arpeggiator.h"
#include "sequencer/StepSequencer.h"

/**
    The arpeggiator between MidiRouter and the step sequencer (v1.18.3): it holds the pool, hands
    the sequencer a note for each step that plays, and publishes what the editor shows.

    MidiRouter sets the pool at each key's own sample and runs the sequencer in between, so a
    step always plays from the keys held at its sample. Audio thread, except the two getters for
    display, which are lock-free and may be called from any thread.
*/
class ArpSource final : public StepSequencer::NoteSource
{
public:
    ArpSource() noexcept   { clearStepNotes(); }

    /** What the header shows (getShown()). */
    struct Shown
    {
        std::array<int, (size_t) Arpeggiator::maxNotes> pool {};   ///< MIDI notes, one octave, in the header's order
        int count = 0;                                             ///< how many: 0 = no pool (or ARP off)
        int playingSlot = -1;                                      ///< which of them sounds or sounded last, -1 = none
        int playingNote = -1;                                      ///< that note with its octave, -1 = none
    };

    //==========================================================================
    // Audio thread, MidiRouter

    /** prepareToPlay(): forgets everything. */
    void prepare() noexcept
    {
        pool = {};
        arp.restart();
        arp.seed (0);
        seedOnRestart = true;
        sounding = {};
        clearStepNotes();
        publish (false);
    }

    void setOrder (Arpeggiator::Order newOrder, int newOctaves) noexcept
    {
        order = newOrder;
        octaves = newOctaves;
    }

    /** The notes to play from now on. An empty pool puts the order back to its first note. */
    void setPool (const Arpeggiator::Pool& newPool) noexcept
    {
        const bool emptied = pool.count > 0 && newPool.count == 0;
        pool = newPool;
        if (emptied)
        {
            arp.restart();
            sounding = {};
            clearStepNotes();
        }
    }

    /** Random's draws start again from this position, in samples. */
    void seed (juce::int64 startSample) noexcept        { arp.seed (startSample); }

    /** Whether time starting or jumping reseeds Random. Off while the arp runs on its own clock,
        which starts at 0 with each key: every key would otherwise bring the same "random" notes. */
    void setSeedOnRestart (bool shouldSeed) noexcept    { seedOnRestart = shouldSeed; }

    /** Once a block: hands the pool and the note sounding to the editor. */
    void publish (bool clockRunning) noexcept
    {
        if (! clockRunning)
            sounding = {};
        const auto shown = Arpeggiator::inShownOrder (pool, order);
        std::array<juce::uint64, 2> packedPool {};
        auto slot = (juce::uint32) noSlot;
        for (int i = 0; i < shown.count; ++i)
        {
            const int note = shown.notes[(size_t) i].note;
            packedPool[(size_t) (i / 8)] |= (juce::uint64) note << (8 * (i % 8));
            if (sounding.isNote() && note == sounding.base())
                slot = (juce::uint32) i;
        }
        const auto note = (juce::uint32) (slot != noSlot ? sounding.note : 0);
        const auto state = (juce::uint32) shown.count | (slot << slotShift) | (note << noteShift);
        if (state == lastState && packedPool == lastPool)
            return;
        lastState = state;
        lastPool = packedPool;

        // A sequence lock: an odd version while the pool is being written. A reader that saw any of
        // the new pool sees at least the odd version after it, and reads again.
        version += 2;
        shownState.store (state | ((version - 1) << versionShift), std::memory_order_relaxed);
        for (size_t i = 0; i < packedPool.size(); ++i)
            shownPool[i].store (packedPool[i], std::memory_order_release);
        shownState.store (state | (version << versionShift), std::memory_order_release);
    }

    //==========================================================================
    // Any thread

    Shown getShown() const noexcept
    {
        Shown shown;
        for (int attempt = 0; attempt < maxReadAttempts && ! tryGetShown (shown); ++attempt) {}
        return shown;
    }

    /** One read; false when the audio thread was writing meanwhile, and `shown` may mix two pools. */
    bool tryGetShown (Shown& shown) const noexcept
    {
        const auto state = shownState.load (std::memory_order_acquire);
        std::array<juce::uint64, 2> packedPool {};
        for (size_t i = 0; i < packedPool.size(); ++i)
            packedPool[i] = shownPool[i].load (std::memory_order_acquire);
        const bool whole = ((state >> versionShift) & 1) == 0 && shownState.load (std::memory_order_relaxed) == state;

        shown = {};
        shown.count = juce::jmin (Arpeggiator::maxNotes, (int) (state & slotMask));
        for (int i = 0; i < shown.count; ++i)
            shown.pool[(size_t) i] = (int) ((packedPool[(size_t) (i / 8)] >> (8 * (i % 8))) & 0x7f);
        if (const auto slot = (state >> slotShift) & slotMask; slot != noSlot)
        {
            shown.playingSlot = (int) slot;
            shown.playingNote = (int) ((state >> noteShift) & 0x7f);
        }
        return whole;
    }

    /** The note step `index` played (or held on, by a tie) since step 1 last came round, -1 = none. */
    int getStepNote (int index) const noexcept
    {
        return juce::isPositiveAndBelow (index, StepSequencer::numSteps)
                 ? (int) stepNotes[(size_t) index].load (std::memory_order_relaxed) : -1;
    }

    //==========================================================================
    // StepSequencer::NoteSource
    bool hasNotes() const noexcept override   { return pool.count > 0; }

    int nextNote() noexcept override
    {
        sounding = arp.next (pool, order, octaves);
        return sounding.note;
    }

    void timeRestarted (juce::int64 startSample) noexcept override
    {
        arp.restart();
        if (seedOnRestart)
            arp.seed (startSample);
        clearStepNotes();
    }

    void stepReached (int index, int note) noexcept override
    {
        if (index == 0)
            clearStepNotes();   // a new pass
        stepNotes[(size_t) index].store ((juce::int8) note, std::memory_order_relaxed);
    }

private:
    void clearStepNotes() noexcept
    {
        for (auto& note : stepNotes)
            note.store (-1, std::memory_order_relaxed);
    }

    Arpeggiator arp;
    Arpeggiator::Pool pool;
    Arpeggiator::Order order = Arpeggiator::Order::off;
    int octaves = 1;
    bool seedOnRestart = true;
    Arpeggiator::Played sounding;   // for the header: lit until the next note

    // shownState: bits 0-4 the pool's count, 5-9 the slot of the note sounding (31 = none), 10-16
    // that note, 17-31 a version, odd while the pool is being written. shownPool: 16 notes of 8 bits.
    static constexpr int slotShift = 5, noteShift = 10, versionShift = 17;
    static constexpr juce::uint32 slotMask = 31, noSlot = 31;
    static constexpr int maxReadAttempts = 100;   // a write takes nanoseconds; past this the editor draws one mixed frame
    std::atomic<juce::uint32> shownState { noSlot << slotShift };
    std::array<std::atomic<juce::uint64>, 2> shownPool {};
    juce::uint32 version = 0;
    juce::uint32 lastState = noSlot << slotShift;
    std::array<juce::uint64, 2> lastPool {};
    std::array<std::atomic<juce::int8>, (size_t) StepSequencer::numSteps> stepNotes {};   // see getStepNote()
};
