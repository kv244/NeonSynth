// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/PatternRow.h"

PatternRow::PatternRow (NeonSynthProcessor& p, StepGrid& stepGrid)
    : processor (p), apvts (p.getAPVTS()), grid (stepGrid)
{
    for (auto* combo : { &lengthCombo, &keyCombo, &scaleCombo })
    {
        combo->setColour (juce::ComboBox::outlineColourId, neon::amber);
        combo->setColour (juce::ComboBox::textColourId,    neon::amber);
        combo->setColour (juce::ComboBox::arrowColourId,   neon::amber);
        addAndMakeVisible (combo);
    }
    for (int n = 1; n <= StepSequencer::numSteps; ++n)
        lengthCombo.addItem (juce::String (n) + (n == 1 ? " step" : " steps"), n);
    keyCombo.addItemList ({ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1);
    scaleCombo.addItemList ({ "Scale off", "Major", "Dorian", "Phrygian", "Lydian", "Mixolydian",
                              "Natural minor", "Locrian", "Harmonic minor", "Major pentatonic",
                              "Minor pentatonic", "Blues", "Whole tone" }, 1);   // same order as the parameter
    lengthCombo.setTooltip ("Pattern length: the pattern repeats after this many steps (try 5 or 7 against the beat)");
    keyCombo.setTooltip ("Key of the scale lock. Choosing one fills the 16 steps with the scale from that key, rising from octave 3 "
                         "(UNDO puts the old notes back)");
    scaleCombo.setTooltip ("Scale lock: choosing a scale fills the 16 steps with its notes, rising from the key in octave 3 "
                           "(UNDO puts the old notes back); notes you set afterwards snap to it");
    for (auto* combo : { &keyCombo, &scaleCombo })
        combo->onUserPick = [this] { fillPatternWithScale(); };
    lengthAttachment = std::make_unique<ComboBoxAttachment> (apvts, "seqLength", lengthCombo);
    keyAttachment    = std::make_unique<ComboBoxAttachment> (apvts, "seqKey",    keyCombo);
    scaleAttachment  = std::make_unique<ComboBoxAttachment> (apvts, "seqScale",  scaleCombo);

    for (auto* button : { &toolsButton, &enterButton, &undoButton })
    {
        button->setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
        button->setColour (juce::TextButton::buttonOnColourId, neon::amber.withAlpha (0.30f));
        button->setColour (juce::TextButton::textColourOffId,  neon::amber.withAlpha (0.8f));
        button->setColour (juce::TextButton::textColourOnId,   neon::amber);
        button->setColour (juce::ComboBox::outlineColourId,    neon::amber.withAlpha (0.6f));
        addAndMakeVisible (button);
    }
    enterButton.setClickingTogglesState (true);
    toolsButton.setTooltip ("Pattern tools: shift, octave up or down, reverse, clear, randomise in the scale");
    enterButton.setTooltip ("Enter notes from the keyboard: click a step, then play; each key fills a step and moves on");
    undoButton.setTooltip ("Undo the last change to the pattern (Ctrl+Z)");

    toolsButton.onClick = [this] { showToolsMenu(); };
    enterButton.onClick = [this] { setArmed (enterButton.getToggleState()); };
    undoButton.onClick  = [this] { undo(); };

    const std::pair<juce::Component*, const char*> ids[] = {
        { &lengthCombo, "seqLength" }, { &keyCombo, "seqKey" }, { &scaleCombo, "seqScale" },
        { &toolsButton, "seqTools" }, { &enterButton, "seqEnter" }, { &undoButton, "seqUndo" } };
    for (const auto& [component, id] : ids)
        component->setComponentID (id);

    grid.onBeforeEdit  = [this] { rememberPattern(); };
    grid.onStepClicked = [this] (int step) { return startEntryAt (step); };

    updateUndoButton();
}

PatternRow::~PatternRow()
{
    stopTimer();
    processor.setNoteEntryArmed (false);   // no editor left to read the queue
    grid.onBeforeEdit  = nullptr;
    grid.onStepClicked = nullptr;
}

void PatternRow::resized()
{
    // Design units, relative to the row's place (150, 690, 604 x 24) in the editor.
    lengthCombo.setBounds (0,   0, 104, 24);
    keyCombo.setBounds    (112, 0, 60,  24);
    scaleCombo.setBounds  (176, 0, 168, 24);
    toolsButton.setBounds (352, 0, 84,  24);
    enterButton.setBounds (444, 0, 80,  24);
    undoButton.setBounds  (532, 0, 72,  24);
}

bool PatternRow::handleUndoKey (const juce::KeyPress& key)
{
    if (key != juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0))
        return false;
    undo();
    return true;
}

void PatternRow::PickedComboBox::showPopup()
{
    if (! isEnabled())
        return;

    // The same list juce::ComboBox shows: its items, the current one ticked, the look-and-feel's options.
    auto menu = *getRootMenu();
    const int selected = getSelectedId();
    for (juce::PopupMenu::MenuItemIterator item (menu, true); item.next();)
        if (item.getItem().itemID != 0)
            item.getItem().isTicked = item.getItem().itemID == selected;

    juce::Label* textLabel = nullptr;   // the box's own label (not "label": that names a ComboBox member, MSVC C4458)
    for (auto* child : getChildren())
        if (auto* l = dynamic_cast<juce::Label*> (child))
            textLabel = l;
    auto& lf = getLookAndFeel();
    menu.setLookAndFeel (&lf);
    const auto options = textLabel != nullptr ? lf.getOptionsForComboBoxPopupMenu (*this, *textLabel)
                                          : juce::PopupMenu::Options().withTargetComponent (this);

    menu.showMenuAsync (options, [safe = juce::Component::SafePointer<PickedComboBox> (this)] (int result)
    {
        if (safe == nullptr)
            return;
        safe->hidePopup();      // as juce::ComboBox's own callback: the box no longer shows its popup as open
        if (result == 0)
            return;             // closed with nothing picked
        safe->setSelectedId (result, juce::sendNotificationSync);   // the attachment sets the parameter now
        if (safe != nullptr && safe->onUserPick != nullptr)
            safe->onUserPick();
    });
}

void PatternRow::undo()
{
    auto pattern = currentPattern();
    if (history.undo (pattern))
        writePattern (pattern);
    updateUndoButton();
}

void PatternRow::rememberPattern()
{
    history.remember (currentPattern());
    updateUndoButton();
}

void PatternRow::fillPatternWithScale()
{
    const auto before = currentPattern();
    const auto after  = PatternTools::fillWithScale (before, key(), scale());
    if (after == before)
        return;   // already in the scale, or the scale is off: nothing to undo
    history.remember (before);
    writePattern (after);
    updateUndoButton();
}

void PatternRow::applyTool (Tool tool)
{
    const auto before = currentPattern();
    const int  length = grid.getLength();
    StepSequencer::Pattern after;

    switch (tool)
    {
        case Tool::shiftLeft:  after = PatternTools::shiftLeft  (before, length); break;
        case Tool::shiftRight: after = PatternTools::shiftRight (before, length); break;
        case Tool::octaveUp:   after = PatternTools::octaveUp   (before, length); break;
        case Tool::octaveDown: after = PatternTools::octaveDown (before, length); break;
        case Tool::reverse:    after = PatternTools::reverse    (before, length); break;
        case Tool::clear:      after = PatternTools::clear      (before, length); break;
        case Tool::randomise:
        default:               after = PatternTools::randomise  (before, length, key(), scale(),
                                                                 juce::Random::getSystemRandom().nextInt64()); break;
    }

    if (after == before)
        return;   // e.g. an octave up with a note already at the top: nothing to undo either
    history.remember (before);
    writePattern (after);
    updateUndoButton();
}

void PatternRow::showToolsMenu()
{
    juce::PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    menu.addItem ((int) Tool::shiftLeft,  "Shift left");
    menu.addItem ((int) Tool::shiftRight, "Shift right");
    menu.addSeparator();
    menu.addItem ((int) Tool::octaveUp,   "Octave up");
    menu.addItem ((int) Tool::octaveDown, "Octave down");
    menu.addItem ((int) Tool::reverse,    "Reverse");
    menu.addSeparator();
    menu.addItem ((int) Tool::randomise,  scale() == StepSequencer::Scale::off ? "Randomise" : "Randomise in the scale");
    menu.addItem ((int) Tool::clear,      "Clear");

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&toolsButton),
                        [safe = juce::Component::SafePointer<PatternRow> (this)] (int result)
                        {
                            if (safe != nullptr && result >= (int) Tool::shiftLeft && result <= (int) Tool::randomise)
                                safe->applyTool ((Tool) result);
                        });
}

void PatternRow::setArmed (bool armed)
{
    if (armed)
    {
        entry.arm();
        enteredSinceArmed = false;
        int note = 0, velocity = 0;
        while (processor.popEnteredNote (note, velocity)) {}   // drop anything left from before
        startTimerHz (entryPollHz);
    }
    else
    {
        entry.disarm();
        stopTimer();
    }
    processor.setNoteEntryArmed (armed);
    enterButton.setToggleState (armed, juce::dontSendNotification);
    grid.setEntryCursor (entry.getCursor());
}

bool PatternRow::startEntryAt (int step)
{
    if (! entry.isArmed())
        return false;
    entry.start (step);
    grid.setEntryCursor (entry.getCursor());
    return true;
}

void PatternRow::timerCallback()
{
    int note = 0, velocity = 0;
    while (entry.isArmed() && processor.popEnteredNote (note, velocity))
    {
        auto pattern = currentPattern();
        const auto before = pattern;
        const auto result = entry.enter (pattern, note, velocity, grid.getLength(), key(), scale());
        if (result == NoteEntry::Result::ignored)
            continue;   // no step clicked yet

        if (! enteredSinceArmed)   // one undo level for the whole run of entered notes
        {
            history.remember (before);
            enteredSinceArmed = true;
            updateUndoButton();
        }
        writePattern (pattern);

        if (result == NoteEntry::Result::finished)
            setArmed (false);
    }
    grid.setEntryCursor (entry.getCursor());
}

void PatternRow::writePattern (const StepSequencer::Pattern& pattern)
{
    processor.setSequencerPattern (pattern);   // one host notification, however many steps change
    grid.refresh();
}

StepSequencer::Pattern PatternRow::currentPattern() const
{
    StepSequencer::Pattern pattern;
    for (int i = 0; i < StepSequencer::numSteps; ++i)
        pattern[(size_t) i] = processor.getSequencerStep (i);
    return pattern;
}

void PatternRow::forgetHistoryIfStateLoaded()
{
    if (const int loads = processor.getStateLoadCount(); loads != seenStateLoads)
    {
        seenStateLoads = loads;
        history.clear();
        updateUndoButton();
    }
}
