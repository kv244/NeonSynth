// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/TakeDialog.h"
#include "gui/NeonStyle.h"
#include "gui/CrtTheme.h"
#include "state/TakeFiles.h"
#include "state/PresetManager.h"

namespace
{
    juce::Colour lit (juce::Colour c)   { return c.interpolatedWith (juce::Colours::white, 0.35f); }

    /** Removes what a file name cannot carry, as it is typed. */
    struct LegalNameFilter : juce::TextEditor::InputFilter
    {
        juce::String filterNewText (juce::TextEditor& editor, const juce::String& newInput) override
        {
            const int room = takes::maxNameLength - (editor.getTotalNumChars() - editor.getHighlightedRegion().getLength());
            return takes::legalName (newInput).substring (0, juce::jmax (0, room));
        }
    };

    // The design rects (layout spec 1.3), on the editor's grid: the dialog covers the whole editor.
    const juce::Rectangle<int> titleArea { 416, 258, 220, 28 }, infoArea { 640, 258, 224, 28 };
    const juce::Rectangle<int> rule1 { 416, 290, 448, 1 }, rule2 { 416, 428, 448, 1 };
    const juce::Rectangle<int> nameLabel { 416, 302, 60, 24 }, nameArea { 480, 302, 340, 24 }, extArea { 822, 302, 42, 24 };
    const juce::Rectangle<int> folderLabel { 416, 334, 60, 24 }, folderArea { 480, 334, 290, 24 }, changeArea { 776, 334, 88, 24 };
    const juce::Rectangle<int> tickArea { 412, 372, 188, 24 }, noteArea { 446, 396, 418, 18 };
    const juce::Rectangle<int> discardArea { 416, 440, 100, 28 }, hintArea { 524, 440, 232, 28 }, saveArea { 764, 440, 100, 28 };
}

TakeDialog::TakeDialog()
{
    setTitle ("Save the take");
    setWantsKeyboardFocus (true);   // Esc and Return reach it when the name field does not have them
    setInterceptsMouseClicks (true, true);   // the dim takes the clicks: modal inside the window

    nameField.setFont (neon::font (13.0f));
    nameField.setColour (juce::TextEditor::backgroundColourId, neon::displayInset);
    nameField.setColour (juce::TextEditor::outlineColourId, neon::cyan.withAlpha (0.45f));
    nameField.setColour (juce::TextEditor::focusedOutlineColourId, neon::cyan.withAlpha (0.75f));
    nameField.setColour (juce::TextEditor::textColourId, neon::crt::phosphor);
    nameField.setColour (juce::TextEditor::highlightColourId, neon::cyan.withAlpha (0.3f));
    nameField.setColour (juce::CaretComponent::caretColourId, neon::crt::phosphor);
    nameField.setIndents (6, 4);
    nameField.setInputFilter (new LegalNameFilter(), true);
    nameField.setTitle ("Name");
    nameField.setTooltip ("The recording's file name (and the preset's, with the box below ticked)");
    nameField.onTextChange = [this] { update(); };
    nameField.onReturnKey = [this] { save(); };
    nameField.onEscapeKey = [] {};   // Esc does nothing: a take is never lost by a stray key
    addAndMakeVisible (nameField);

    changeButton.setTooltip ("Choose another folder (remembered)");
    changeButton.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    changeButton.setColour (juce::TextButton::textColourOffId, neon::cyan);
    changeButton.setColour (juce::ComboBox::outlineColourId, neon::cyan.withAlpha (0.7f));
    changeButton.onClick = [this] { if (onChangeFolder) onChangeFolder(); };

    presetToggle.setToggleState (true, juce::dontSendNotification);
    presetToggle.setTooltip ("Also write the sound as a preset of the same name");
    presetToggle.setColour (juce::ToggleButton::textColourId, neon::cyan);
    presetToggle.setColour (juce::ToggleButton::tickColourId, neon::cyan);
    presetToggle.onClick = [this] { update(); };

    discardButton.setTooltip ("Throw the take away: nothing is saved");
    discardButton.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    discardButton.setColour (juce::TextButton::textColourOffId, neon::amber.withAlpha (0.85f));
    discardButton.setColour (juce::ComboBox::outlineColourId, neon::amber.withAlpha (0.7f));
    discardButton.onClick = [this] { if (onDiscard) onDiscard(); };

    saveButton.setClickingTogglesState (false);
    saveButton.setToggleState (true, juce::dontSendNotification);   // primary: lit like an "on" tab
    saveButton.setColour (juce::TextButton::buttonOnColourId, neon::cyan.withAlpha (0.16f));
    saveButton.setColour (juce::TextButton::textColourOnId, neon::cyan);
    saveButton.setColour (juce::ComboBox::outlineColourId, neon::cyan.withAlpha (0.7f));
    saveButton.onClick = [this] { save(); };

    // Tab order: NAME, CHANGE, tick, DISCARD, SAVE.
    int order = 1;
    for (juce::Component* c : std::initializer_list<juce::Component*> { &nameField, &changeButton, &presetToggle,
                                                                        &discardButton, &saveButton })
    {
        c->setExplicitFocusOrder (order++);
        addAndMakeVisible (c);
    }
    folderTip.setInterceptsMouseClicks (true, false);
    addAndMakeVisible (folderTip);
    setFocusContainerType (FocusContainerType::keyboardFocusContainer);
    setVisible (false);
}

TakeDialog::~TakeDialog() = default;

void TakeDialog::open (const juce::String& defaultName, const juce::File& f, double seconds, double sampleRate)
{
    info = takes::formatMinutes (seconds) + "  " + takes::formatRate (sampleRate) + "  24-bit stereo WAV";
    presetToggle.setToggleState (true, juce::dontSendNotification);
    nameField.setText (takes::legalName (defaultName), juce::dontSendNotification);
    setFolder (f);
    setVisible (true);
    toFront (false);
    nameField.grabKeyboardFocus();
    nameField.selectAll();
}

void TakeDialog::close()
{
    if (hasKeyboardFocus (true))
        giveAwayKeyboardFocus();   // back to the editor, which takes the keyboard for the computer keys again
    setVisible (false);
}

void TakeDialog::setFolder (const juce::File& f)
{
    folder = f;
    folderTip.setTooltip (folder.getFullPathName());
    update();
}

juce::String TakeDialog::getName() const
{
    return nameField.getText().trim();
}

juce::String TakeDialog::getNameToSave() const
{
    const auto name = getName();
    if (name.isEmpty())
        return {};
    return freeName != nullptr ? freeName (folder, name) : name;
}

juce::String TakeDialog::getNote() const
{
    const auto name = getName(), toSave = getNameToSave();
    if (name.isEmpty())
        return "type a name";
    if (toSave != name)
        return "exists: saves as \"" + toSave + "\"";
    return savesPreset() ? name + PresetManager::fileExtension + ", beside the WAV" : juce::String ("only the WAV is saved");
}

juce::String TakeDialog::getFolderText() const
{
    const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory);
    if (folder.isAChildOf (home))
        return "~/" + folder.getRelativePathFrom (home).replaceCharacter ('\\', '/');
    return folder.getFullPathName();
}

void TakeDialog::save()
{
    if (getNameToSave().isNotEmpty() && onSave)   // not the button's state: the field reports changes asynchronously
        onSave();
}

void TakeDialog::update()
{
    const auto toSave = getNameToSave();
    saveButton.setEnabled (toSave.isNotEmpty());
    saveButton.setTooltip ("Save " + toSave + takes::wavExtension + (savesPreset() ? " and the preset" : ""));
    repaint();
}

void TakeDialog::resized()
{
    nameField.setBounds (nameArea);
    changeButton.setBounds (changeArea);
    presetToggle.setBounds (tickArea);
    discardButton.setBounds (discardArea);
    saveButton.setBounds (saveArea);
    folderTip.setBounds (folderArea);
}

bool TakeDialog::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::returnKey)
        save();
    return true;   // Esc and every other key stop here: no note plays, nothing is lost
}

bool TakeDialog::keyStateChanged (bool)
{
    return true;   // keys let go of while typing never reach the editor's computer keys
}

std::unique_ptr<juce::AccessibilityHandler> TakeDialog::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler> (*this, juce::AccessibilityRole::dialogWindow);
}

void TakeDialog::paint (juce::Graphics& g)
{
    namespace crt = neon::crt;
    g.fillAll (juce::Colours::black.withAlpha (0.5f));

    const auto plate = plateArea();
    g.setColour (crt::screenCentre);
    g.fillRect (plate);
    g.setColour (juce::Colours::black.withAlpha (crt::scanlineStrength));   // the popup's own scanlines
    for (int y = plate.getY() + crt::scanlinePitch - 1; y < plate.getBottom(); y += crt::scanlinePitch)
        g.fillRect (plate.getX(), y, plate.getWidth(), 1);
    g.setColour (crt::phosphorDim);
    g.drawRect (plate, 1);

    crt::drawGlowText (g, "SAVE THE TAKE", titleArea.toFloat(), crt::phosphor, crt::displayFont (22.0f),
                       juce::Justification::centredLeft, 0.3f);
    g.setFont (neon::font (11.0f));
    g.setColour (crt::phosphorDim);
    g.drawText (info, infoArea, juce::Justification::centredRight, true);

    g.setColour (neon::cyan.withAlpha (0.25f));
    g.fillRect (rule1);
    g.fillRect (rule2);

    const auto labelColour = lit (neon::cyan);
    crt::drawGlowText (g, "NAME", nameLabel.toFloat(), labelColour, crt::labelFont (12.0f, true), juce::Justification::centredLeft, 0.2f);
    crt::drawGlowText (g, "FOLDER", folderLabel.toFloat(), labelColour, crt::labelFont (12.0f, true), juce::Justification::centredLeft, 0.2f);

    g.setFont (neon::font (13.0f));
    g.setColour (crt::phosphorDim);
    g.drawText (takes::wavExtension, extArea.withTrimmedLeft (2), juce::Justification::centredLeft, false);

    // The folder: "~" for home, the middle elided when it is too long.
    const auto font12 = neon::font (12.0f);
    auto path = getFolderText();
    const float room = (float) folderArea.getWidth() - 12.0f;
    if (juce::GlyphArrangement::getStringWidth (font12, path) > room)
    {
        const juce::String dots = juce::String::fromUTF8 ("\xe2\x80\xa6");
        int keep = path.length();
        juce::String elided;
        do
        {
            --keep;
            elided = path.substring (0, keep / 2) + dots + path.substring (path.length() - (keep - keep / 2));
        } while (keep > 2 && juce::GlyphArrangement::getStringWidth (font12, elided) > room);
        path = elided;
    }
    g.setFont (font12);
    g.drawText (path, folderArea.withTrimmedLeft (6), juce::Justification::centredLeft, false);

    const auto note = getNote();
    const bool warn = note.startsWith ("exists") || getName().isEmpty();
    g.setFont (neon::font (11.0f));
    g.setColour ((warn ? neon::amber : crt::phosphorDim).withAlpha (savesPreset() || warn ? 1.0f : 0.7f));
    g.drawText (note, noteArea, juce::Justification::centredLeft, true);

    g.setColour (crt::phosphorDim.withAlpha (0.8f));
    g.drawText ("Return saves", hintArea, juce::Justification::centred, false);
}
