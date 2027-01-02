// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Record what you play in the Standalone's editor (v1.18.2; gui/RecordControls, RecordStrip,
    TakeDialog; layout spec part 1): the ? menu's Record entry and its texts in every state, the
    strip over the logo (inside the header band, left of the preset bar, overlapping no header
    control; STOP, SHOW), and the Save dialog: its rects, the default name and folder, the tick box
    on by default, names cleaned as typed, an existing name saved as "<name> 2", SAVE with and
    without the preset, Return, DISCARD writing nothing, Esc and the dim doing nothing, a failed save.
    A plug-in's editor has none of it. (The recorder and the files: RecorderTests.)

    Build: cmake --build build --target TakeDialogTests. On Linux it needs an X display (xvfb-run).
*/
#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonSynthEditor.h"
#include "gui/RecordControls.h"
#include "gui/UpdateNotice.h"
#include "EditorTestSupport.h"

using namespace editortest;

// The new ids are appended: stored and compared ids 1-3 keep their values.
static_assert (NeonSynthEditor::helpOpenManual == 1 && NeonSynthEditor::helpCheckNow == 3
               && NeonSynthEditor::helpRecord == 4 && NeonSynthEditor::helpRecordingsFolder == 5 && NeonSynthEditor::helpVisualizer == 6);

namespace
{
    constexpr double rate = 48000.0;
    constexpr int block = 512;
    using S = RecordStrip::State;

    juce::PopupMenu::Item menuItem (const NeonSynthEditor& ed, int id)
    {
        auto menu = ed.createHelpMenu();
        for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
            if (it.getItem().itemID == id)
                return it.getItem();
        return {};
    }

    /** Plays `blocks` blocks; a chord starts in the first (at sample 64) when `noteOn`, and stops when `noteOff`. */
    void play (NeonSynthProcessor& p, int blocks, bool noteOn, bool noteOff = false)
    {
        juce::AudioBuffer<float> buffer (2, block);
        juce::MidiBuffer midi;
        for (int b = 0; b < blocks; ++b)
        {
            midi.clear();
            if (b == 0 && noteOn)
                midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 64);
            if (b == 0 && noteOff)
                midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
            p.processBlock (buffer, midi);
        }
    }

    /** Plays until the take is complete and the editor's timer has opened the dialog. */
    void recordTake (NeonSynthProcessor& p, NeonSynthEditor& ed, RecordControls& rc)
    {
        ed.helpMenuItemChosen (NeonSynthEditor::helpRecord);
        play (p, 1, true);
        play (p, 20, false);
        pump (80);
        rc.strip.button.triggerClick();   // STOP: the tail
        pump (20);
        play (p, 1, false, true);
        for (int i = 0; i < 400 && p.getRecorder()->getState() != Recorder::State::take; ++i)
            play (p, 1, false);
        for (int i = 0; i < 50 && ! rc.dialog.isVisible(); ++i)
            pump (20);
    }

    bool waitForSaved (const RecordControls& rc)
    {
        for (int i = 0; i < 300 && rc.isSaving(); ++i)
            pump (20);
        pump (60);
        return ! rc.isSaving();
    }

    int filesIn (const juce::File& dir)   { return dir.getNumberOfChildFiles (juce::File::findFiles); }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("NeonSynthTakeDialog", "");
    dir.createDirectory();
    const auto recordings = dir.getChildFile ("Recordings");
    UpdateNotice::defaultSettingsFolder = dir;
    UpdateNotice::defaultFetch = [] (const std::function<bool()>&) -> std::optional<juce::String> { return std::nullopt; };   // never online
    update::Settings (dir).setRecordingsFolder (recordings);

    std::printf ("A plug-in\n");
    {
        NeonSynthProcessor plugin;
        plugin.getMidiLearn().setDefaultFile ({});
        std::unique_ptr<juce::AudioProcessorEditor> editor (plugin.createEditorAndMakeActive());
        auto* ed = dynamic_cast<NeonSynthEditor*> (editor.get());
        check (ed != nullptr && ed->getRecordControls() == nullptr && find (*ed, "recStrip") == nullptr && find (*ed, "takeDialog") == nullptr,
               "a plug-in has no recorder, strip or dialog");
        check (ed != nullptr && ed->createHelpMenu().getNumItems() == 1, "its ? still holds only the manual");
    }

    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Standalone);
    NeonSynthProcessor p;
    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
    p.getMidiLearn().setDefaultFile ({});
    p.setRateAndBufferSizeDetails (rate, block);
    p.prepareToPlay (rate, block);
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditorAndMakeActive());
    auto* edPtr = dynamic_cast<NeonSynthEditor*> (editor.get());
    auto* rcPtr = edPtr != nullptr ? edPtr->getRecordControls() : nullptr;
    check (rcPtr != nullptr, "the Standalone's editor has Record what you play");
    if (rcPtr == nullptr)
        return finish();
    auto& ed = *edPtr;
    auto& rc = *rcPtr;
    juce::Array<juce::File> revealed;
    rc.reveal = [&revealed] (const juce::File& f) { revealed.add (f); };
    rc.now = [] { return juce::Time (2026, 11, 20, 14, 3, 30); };
    ed.setSize (1280, 860);
    pump (100);

    std::printf ("\nThe ? menu\n");
    {
        auto menu = ed.createHelpMenu();
        juce::Array<int> ids;
        for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
            ids.add (it.getItem().itemID);
        check (ids == juce::Array<int> { NeonSynthEditor::helpRecord, NeonSynthEditor::helpRecordingsFolder, 0,
                                         NeonSynthEditor::helpVisualizer, 0, NeonSynthEditor::helpOpenManual,
                                         0, NeonSynthEditor::helpCheckAtStart, NeonSynthEditor::helpCheckNow },
               "Record first, then the folder, a line, the visualizer, a line, the manual, a line, the update checks");
        const auto rec = menuItem (ed, NeonSynthEditor::helpRecord);
        check (rec.text == "Record what you play..." && rec.isEnabled && rec.colour.isTransparent(), "idle: \"Record what you play...\"");
        check (! menuItem (ed, NeonSynthEditor::helpRecordingsFolder).isEnabled, "the folder entry is disabled until the folder exists");
        auto* help = dynamic_cast<juce::Button*> (find (ed, "helpButton"));
        check (help != nullptr && help->getTooltip() == "Help: record what you play, the 3D visualizer, the user manual, update checks", "[?]'s tooltip names Record");
    }

    std::printf ("\nThe strip\n");
    auto* strip = find (ed, "recStrip");
    check (strip == &rc.strip && ! strip->isVisible(), "the strip is hidden at rest");
    check (rc.strip.getBounds() == juce::Rectangle<int> (20, 24, 204, 36), "over the logo at (20, 24, 204, 36)");

    ed.helpMenuItemChosen (NeonSynthEditor::helpRecord);
    check (p.getRecorder()->getState() == Recorder::State::armed && p.getRecorder()->getMaxSamples() == 2880000,
           "Record arms: 1:00 of stereo allocated at the session rate");
    check (rc.strip.isVisible() && rc.getState() == S::armed && rc.strip.getStatusText() == "play to start"
               && rc.strip.button.isVisible() && rc.strip.button.getButtonText() == "STOP", "armed: \"REC play to start\" and [STOP]");
    {
        const auto rec = menuItem (ed, NeonSynthEditor::helpRecord);
        check (rec.text == "Stop (nothing played yet)" && ! rec.colour.isTransparent(), "the menu's entry is Stop, in red");

        // The header: inside its band, left of the preset bar, overlapping no header control.
        const juce::Rectangle<int> band (16, 14, 1248, 56);
        const auto r = boundsIn (ed, rc.strip);
        juce::StringArray overlaps;
        for (const auto* id : { "presetBar", "abCompare", "hold", "playPageTab", "feedbackPageTab", "fxPageTab", "grainPageTab",
                                "voiceCountReadout", "voiceCount", "helpButton", "chordReadout" })
            if (auto* c = find (ed, id); c != nullptr && showing (*c, ed) && boundsIn (ed, *c).intersects (r))
                overlaps.add (id);
        auto* bar = find (ed, "presetBar");
        check (band.contains (r) && bar != nullptr && r.getRight() <= boundsIn (ed, *bar).getX() && overlaps.isEmpty(),
               "inside the header band, left of the preset bar, overlapping no header control" + (overlaps.isEmpty() ? juce::String() : " (" + overlaps.joinIntoString (", ") + ")"));
        check (! rc.strip.getWantsKeyboardFocus() && ! rc.strip.button.getMouseClickGrabsKeyboardFocus(), "the strip never takes the keyboard");
        check (rc.strip.getTitle() == "Recording" && rc.strip.button.getTitle() == "Stop recording", "titles for screen readers");
    }

    play (p, 4, false);
    pump (60);
    check (rc.getState() == S::armed && p.getRecorder()->getNumSamples() == 0, "nothing played: still armed, nothing taken");
    ed.helpMenuItemChosen (NeonSynthEditor::helpRecord);
    check (p.getRecorder()->getState() == Recorder::State::idle && ! rc.strip.isVisible(), "Stop while armed: nothing kept, the strip gone");

    ed.helpMenuItemChosen (NeonSynthEditor::helpRecord);
    rc.strip.button.triggerClick();
    pump (20);
    check (p.getRecorder()->getState() == Recorder::State::idle && ! rc.strip.isVisible(), "[STOP] while armed cancels too");

    ed.helpMenuItemChosen (NeonSynthEditor::helpRecord);
    play (p, 1, true);
    play (p, 40, false);
    pump (80);
    check (rc.getState() == S::recording && rc.strip.getStatusText() == "1:00 left",
           "the first note starts it: the time left counts down from \"1:00 left\" (" + rc.strip.getStatusText() + ")");
    check (menuItem (ed, NeonSynthEditor::helpRecord).text == "Stop recording (1:00 left)", "the menu's entry is \"Stop recording (1:00 left)\"");
    check (rc.strip.getDescription().startsWith ("Recording, "), "the strip describes itself: " + rc.strip.getDescription());
    check (rc.strip.getMeterDb (0) > RecordStrip::meterFloorDb && rc.strip.getMeterDb (1) > RecordStrip::meterFloorDb,
           "the strip's meter shows the output (from the scope's frames)");
    ed.helpMenuItemChosen (NeonSynthEditor::helpRecord);   // Stop: the tail
    pump (20);
    play (p, 1, false);
    pump (60);
    check (rc.getState() == S::tail && rc.strip.getStatusText() == "release tail", "Stop: \"release tail\"");
    check (menuItem (ed, NeonSynthEditor::helpRecord).text == "Stop now (cut the tail)", "the menu's entry cuts the tail");
    rc.strip.button.triggerClick();   // STOP again: cut
    pump (30);
    play (p, 1, false);
    for (int i = 0; i < 50 && ! rc.dialog.isVisible(); ++i)
        pump (20);

    std::printf ("\nThe Save dialog\n");
    auto& d = rc.dialog;
    check (find (ed, "takeDialog") == &d && d.isVisible() && rc.getState() == S::take && rc.strip.getStatusText().endsWith (" taken"),
           "the take ends: the dialog opens, the strip says \"0:00 taken\"");
    check (! menuItem (ed, NeonSynthEditor::helpRecord).isEnabled && menuItem (ed, NeonSynthEditor::helpRecord).text == "Recording: save or discard",
           "the menu's entry is disabled while the dialog is open");
    check (d.getBounds() == juce::Rectangle<int> (0, 0, 1280, 860) && TakeDialog::plateArea() == juce::Rectangle<int> (400, 250, 480, 232),
           "a dim over the whole editor, the plate at (400, 250, 480, 232)");
    check (d.nameField.getBounds() == juce::Rectangle<int> (480, 302, 340, 24) && d.changeButton.getBounds() == juce::Rectangle<int> (776, 334, 88, 24)
               && d.presetToggle.getBounds() == juce::Rectangle<int> (412, 372, 188, 24) && d.discardButton.getBounds() == juce::Rectangle<int> (416, 440, 100, 28)
               && d.saveButton.getBounds() == juce::Rectangle<int> (764, 440, 100, 28), "NAME, CHANGE..., the tick box, DISCARD and SAVE at the spec's rects");
    {
        auto* content = d.getParentComponent();
        auto* overlay = content != nullptr ? find (*content, "codePanel") : nullptr;
        check (content != nullptr && overlay != nullptr && content->getIndexOfChildComponent (&d) > content->getIndexOfChildComponent (overlay)
                   && content->getIndexOfChildComponent (&d) > content->getIndexOfChildComponent (&rc.strip),
               "above the code panel and the strip");
        check (d.getComponentAt (100, 100) == &d && d.getComponentAt (1200, 800) == &d, "the dim takes the clicks (modal inside the window)");
    }
    check (d.getName().startsWith ("NeonSynth 2026-12-20 14-03-") && d.getName().length() == juce::String ("NeonSynth 2026-12-20 14-03-22").length(),
           "default name: NeonSynth and the take's local date and time (" + d.getName() + ")");
    check (d.getFolder() == recordings, "the folder: the one remembered in the settings (else Documents/NeonSynth/Recordings)");
    check (d.savesPreset() && d.getNote() == d.getName() + ".neonpreset, beside the WAV", "the tick box is on: \"<name>.neonpreset, beside the WAV\"");
    check (d.getInfoText() == "0:00  48 kHz  24-bit stereo WAV", "the info line: " + d.getInfoText());
    check (d.nameField.getExplicitFocusOrder() == 1 && d.changeButton.getExplicitFocusOrder() == 2 && d.presetToggle.getExplicitFocusOrder() == 3
               && d.discardButton.getExplicitFocusOrder() == 4 && d.saveButton.getExplicitFocusOrder() == 5
               && d.nameField.getHighlightedRegion().getLength() == d.getName().length(),
           "NAME first (the name selected), then CHANGE, the tick box, DISCARD, SAVE");
    check (d.saveButton.isEnabled() && d.saveButton.getToggleState(), "SAVE is the primary button, enabled");
    check (d.presetToggle.getTooltip() == "Also write the sound as a preset of the same name"
               && d.discardButton.getTooltip() == "Throw the take away: nothing is saved"
               && d.changeButton.getTooltip() == "Choose another folder (remembered)", "tooltips");
    check (d.getTitle() == "Save the take", "the dialog's title");

    d.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
    d.nameField.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
    pump (20);
    check (d.isVisible() && rc.getState() == S::take, "Esc does nothing");

    d.nameField.selectAll();
    d.nameField.insertTextAtCaret ("bass: take?/");
    check (d.getName() == "bass take", "characters a file name cannot carry are removed as typed");
    d.nameField.selectAll();
    d.nameField.insertTextAtCaret ("");
    pump (20);   // the field reports its change through the message queue
    d.save();
    check (! d.saveButton.isEnabled() && d.isVisible(), "an empty name disables SAVE (and Return)");
    d.nameField.insertTextAtCaret ("bass take");
    recordings.createDirectory();
    recordings.getChildFile ("bass take.wav").create();
    d.setFolder (recordings);   // the note is worked out again
    check (d.getNameToSave() == "bass take 2" && d.getNote() == "exists: saves as \"bass take 2\"", "an existing name: saves as \"bass take 2\"");
    d.presetToggle.triggerClick();
    pump (20);
    check (! d.savesPreset(), "the tick box unticks");
    d.nameField.selectAll();
    d.nameField.insertTextAtCaret ("solo");
    check (d.getNote() == "only the WAV is saved", "unticked: \"only the WAV is saved\"");

    const int before = filesIn (recordings);
    d.saveButton.triggerClick();
    pump (20);
    check (! d.isVisible() && (rc.isSaving() || rc.getState() == S::saved), "SAVE closes the dialog and saves");
    check (waitForSaved (rc) && rc.getState() == S::saved && rc.getLastResult().ok, "saved: the strip says SAVED");
    check (recordings.getChildFile ("solo.wav").existsAsFile() && ! recordings.getChildFile ("solo.neonpreset").exists()
               && filesIn (recordings) == before + 1, "unticked: only solo.wav");
    check (rc.strip.button.isVisible() && rc.strip.button.getButtonText() == "SHOW" && rc.strip.getStatusText().endsWith (" take"),
           "[SHOW] for 6 s, \"0:00 take\"");
    rc.strip.button.triggerClick();
    pump (30);
    check (revealed.size() == 1 && revealed[0] == recordings.getChildFile ("solo.wav"), "SHOW reveals the WAV");
    {
        juce::WavAudioFormat wav;
        auto in = recordings.getChildFile ("solo.wav").createInputStream();
        std::unique_ptr<juce::AudioFormatReader> reader (in != nullptr ? wav.createReaderFor (in.release(), true) : nullptr);
        check (reader != nullptr && reader->numChannels == 2 && reader->bitsPerSample == 24 && juce::exactlyEqual (reader->sampleRate, rate)
                   && reader->lengthInSamples > 0, "24-bit stereo at the session rate");
    }
    check (menuItem (ed, NeonSynthEditor::helpRecordingsFolder).isEnabled, "the folder entry is enabled once the folder exists");
    ed.helpMenuItemChosen (NeonSynthEditor::helpRecordingsFolder);
    check (revealed.size() == 2 && revealed[1] == recordings, "\"Show the recordings folder\" reveals it");

    // A second take, saved with Return and the preset.
    recordTake (p, ed, rc);
    check (d.isVisible() && d.savesPreset(), "the next take: the tick box is on again");
    d.nameField.selectAll();
    d.nameField.insertTextAtCaret ("with preset");
    d.keyPressed (juce::KeyPress (juce::KeyPress::returnKey));
    check (waitForSaved (rc) && rc.getState() == S::saved, "Return saves");
    check (recordings.getChildFile ("with preset.wav").existsAsFile() && recordings.getChildFile ("with preset.neonpreset").existsAsFile(),
           "with the tick: the WAV and <name>.neonpreset beside it");
    check (p.getPresetManager().getCurrentName() != "with preset", "the take's preset does not become the current preset");

    // A third, discarded.
    recordTake (p, ed, rc);
    const int count = filesIn (recordings);
    d.discardButton.triggerClick();
    pump (60);
    const int countAfter = filesIn (recordings);
    // cppcheck-suppress knownConditionTrueFalse ; it sees filesIn() called twice with the same argument, not the files on disk
    check (! d.isVisible() && countAfter == count && rc.getState() == S::hidden && p.getRecorder()->getState() == Recorder::State::idle,
           "DISCARD writes nothing, neither file; the strip goes");
    check (menuItem (ed, NeonSynthEditor::helpRecord).text == "Record what you play...", "and Record is offered again");

    // A fourth that cannot be saved.
    recordTake (p, ed, rc);
    d.setFolder (recordings.getChildFile ("solo.wav"));   // a file, not a folder
    d.saveButton.triggerClick();
    pump (30);
    check (waitForSaved (rc) && rc.getState() == S::failed && rc.strip.getStatusText() == "folder not writable"
               && rc.strip.getTooltip().startsWith ("Could not save to "), "a failed save: \"NOT SAVED folder not writable\", the path in the tooltip");
    check (! rc.strip.button.isVisible(), "no SHOW after a failure");

    // Painting every state.
    for (const auto s : { S::armed, S::recording, S::tail, S::take, S::saving, S::saved, S::failed })
    {
        rc.strip.show (s, 52.0, 60.0, "disk full", "Could not save");
        juce::Image image (juce::Image::ARGB, RecordStrip::width, RecordStrip::height, true);
        juce::Graphics g (image);
        rc.strip.paint (g);
    }
    check (rc.strip.getStatusText() == "disk full", "every strip state paints");
    rc.strip.show (S::recording, 52.0, 60.0);
    check (rc.strip.getStatusText() == "0:08 left", "the last seconds: \"0:08 left\" (drawn amber)");

    editor.reset();
    UpdateNotice::defaultFetch = update::Checker::fetchFromGitHub;
    UpdateNotice::defaultSettingsFolder = update::Settings::defaultFolder();
    dir.deleteRecursively();
    return finish();
}
