// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <functional>

/**
    v1.18.2 Record what you play (Standalone): the one Save dialog for a take (layout spec 1.3,
    rec-save-dialog.png). It covers the whole editor: a dim (black @0.50) that takes every click,
    and the CRT plate at (400, 250, 480, 232) with NAME, FOLDER and [CHANGE...], the "Save the
    preset too" tick box (on by default), [DISCARD] and [SAVE]. Modal inside the window only: the
    audio keeps running (the recorder has already stopped).

    DISCARD writes nothing. Esc does nothing and a click on the dim does nothing (a take is never
    lost by a stray key); Return saves. Characters a file name cannot carry are removed as they are
    typed; an empty name disables SAVE; a name whose .wav or .neonpreset exists is saved as
    "<name> 2" (the note line says so). CHANGE... picks a folder with the system's chooser.

    A view: RecordControls opens it, says which folder and names are free, and does the saving.
*/
class TakeDialog : public juce::Component
{
public:
    static juce::Rectangle<int> plateArea()   { return { 400, 250, 480, 232 }; }

    TakeDialog();
    ~TakeDialog() override;

    /** Shows it for a take: the default name (selected, with the keyboard), the folder, the info line. */
    void open (const juce::String& defaultName, const juce::File& folder, double seconds, double sampleRate);
    void close();

    void setFolder (const juce::File& folder);
    juce::File getFolder() const               { return folder; }
    juce::String getName() const;              // as typed (already without illegal characters), trimmed
    bool savesPreset() const                   { return presetToggle.getToggleState(); }

    /** The name SAVE will use (the free one, "<name> 2" when it exists), or "" (SAVE disabled). */
    juce::String getNameToSave() const;

    /** Says which names are free in a folder; RecordControls gives takes::freeName. */
    std::function<juce::String (const juce::File& folder, const juce::String& name)> freeName;

    std::function<void()> onSave, onDiscard, onChangeFolder;

    /** The note under the tick box, as drawn. */
    juce::String getNote() const;
    juce::String getInfoText() const           { return info; }
    juce::String getFolderText() const;        // "~" for home, as drawn (before eliding)

    void save();   // what SAVE and Return do (nothing while SAVE is disabled)

    juce::TextEditor nameField;
    juce::TextButton changeButton { "CHANGE..." }, discardButton { "DISCARD" }, saveButton { "SAVE" };
    juce::ToggleButton presetToggle { "Save the preset too" };

    void paint (juce::Graphics& g) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress& key) override;
    bool keyStateChanged (bool isKeyDown) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

private:
    void update();

    juce::File folder;
    juce::String info;

    /** The folder's path is painted; this carries its tooltip (the full path). */
    struct TipArea : juce::Component, juce::SettableTooltipClient {};
    TipArea folderTip;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TakeDialog)
};
