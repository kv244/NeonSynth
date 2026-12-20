// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <functional>
#include <memory>
#include "gui/RecordStrip.h"
#include "gui/TakeDialog.h"
#include "plugin/Recorder.h"
#include "state/PresetManager.h"
#include "state/TakeFiles.h"
#include "state/UpdateCheck.h"

/**
    v1.18.2 Record what you play (Standalone only; layout spec part 1): the glue between the
    processor's Recorder, the strip over the logo, the Save dialog and the "?" menu's two entries.
    The editor makes it only when the processor has a recorder, ticks it on its timer and forwards
    the menu; everything else happens here, on the message thread.

      Record what you play...   arms: the take's buffer is allocated now (Recorder::arm)
      Stop ...                  armed: cancels; recording: Stop (the tail rings out); tail: cuts it
      the take ends             the preset snapshot is taken at once (the sound as the take ended),
                                the take collected and the dialog opened
      SAVE                      the WAV (and the preset) written on a thread of their own; the
                                strip shows saving, then saved or failed for 6 s
      DISCARD                   nothing written
*/
class RecordControls
{
public:
    static constexpr int resultSeconds = 6;

    RecordControls (Recorder& recorder, PresetManager& presets, update::Settings& settings,
                    std::function<double()> sessionSampleRate);
    ~RecordControls();

    RecordStrip strip;
    TakeDialog  dialog;

    /** The "?" menu's Record entry for the recorder's state (its text and colour), and the folder entry. */
    juce::PopupMenu::Item recordMenuItem (int itemId) const;
    juce::PopupMenu::Item folderMenuItem (int itemId) const;

    /** "Record what you play..." / its Stop texts: what the Record entry does now. */
    void recordOrStop();
    void showRecordingsFolder();

    /** The editor's timer: the recorder's state, the meter from the scope's frames this tick. */
    void tick (const float* left, const float* right, int numFrames);

    /** Where takes go: the folder chosen with CHANGE..., else Documents/NeonSynth/Recordings. */
    juce::File getFolder() const;

    RecordStrip::State getState() const noexcept   { return strip.getState(); }
    const takes::Result& getLastResult() const noexcept   { return lastResult; }
    bool isSaving() const noexcept                 { return saving; }

    /** The system calls, replaced by the tests. */
    std::function<void (const juce::File&)> reveal = [] (const juce::File& f) { f.revealToUser(); };
    std::function<juce::Time()> now = [] { return juce::Time::getCurrentTime(); };

private:
    void openDialog();
    void saveTake();
    void discardTake();
    void chooseFolder();
    void showResult (const takes::Result& result);
    void refreshStrip();

    Recorder& recorder;
    PresetManager& presets;
    update::Settings& settings;
    std::function<double()> sampleRate;

    std::unique_ptr<Recorder::Take> take;          // collected, waiting for SAVE or DISCARD
    PresetManager::Snapshot snapshot;              // the sound when the take ended
    juce::Time takeStart;                          // the local time of the take's first sample
    bool startKnown = false;
    double takeSeconds = 0.0;
    bool saving = false;
    takes::Result lastResult;
    double resultUntilMs = 0.0;                    // saved / failed shown until then
    std::unique_ptr<juce::FileChooser> chooser;
    std::shared_ptr<bool> alive = std::make_shared<bool> (true);   // the writer's reply is dropped once we are gone

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RecordControls)
};
