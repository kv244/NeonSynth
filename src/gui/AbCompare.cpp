// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/AbCompare.h"
#include "gui/NeonStyle.h"

namespace
{
    constexpr int radioGroup = 0x4142;   // [A] and [B]

    // layout-spec.md section 6: lit = heard, unlit, B empty; the copy button disabled at 0.28
    // (the look halves a disabled button's text alpha).
    constexpr float litFill = 0.16f, litOutline = 0.70f, unlitText = 0.55f, emptyText = 0.35f;

    const char* const slotTip[] = { "A: one of two versions of the sound to compare. Click to hear it",
                                    "B: one of two versions of the sound to compare. Click to hear it" };
    const char* const emptyBTip = "B: click to copy the sound into B and hear it; then change B and click A and B to compare";
}

AbCompare::AbCompare (AbSnapshots& snapshots) : ab (snapshots)
{
    // Before they are shown: the accessibility handler reads the role when it is made.
    for (auto* b : { &aButton, &bButton })
    {
        b->setToggleable (true);
        b->setClickingTogglesState (false);   // AbSnapshots decides which is lit
        b->setRadioGroupId (radioGroup);      // the accessibility radio role
    }
    for (auto* b : { &aButton, &bButton, &copyButton })
    {
        b->setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
        b->setColour (juce::TextButton::buttonOnColourId, neon::cyan.withAlpha (litFill));
        b->setColour (juce::TextButton::textColourOffId,  neon::cyan.withAlpha (unlitText));
        b->setColour (juce::TextButton::textColourOnId,   neon::phosphorOf (neon::cyan));
        b->setColour (juce::ComboBox::outlineColourId,    neon::cyan.withAlpha (litOutline));
        b->setWantsKeyboardFocus (true);     // Space and Return press it
        b->addMouseListener (this, false);   // the right-click menu on any of the three
        addAndMakeVisible (*b);
    }
    aButton.setTitle ("Compare A");
    bButton.setTitle ("Compare B");

    aButton.onPress    = [this] { ab.choose (AbSnapshots::Slot::a); };
    bButton.onPress    = [this] { ab.choose (AbSnapshots::Slot::b); };
    copyButton.onPress = [this]
    {
        const auto from = ab.getHeard();
        ab.copy (from, from == AbSnapshots::Slot::a ? AbSnapshots::Slot::b : AbSnapshots::Slot::a);
    };

    ab.addChangeListener (this);
    refresh();
}

AbCompare::~AbCompare()
{
    ab.removeChangeListener (this);
}

void AbCompare::resized()
{
    const int h = getHeight();
    aButton.setBounds (0, 0, Parts::slot, h);
    bButton.setBounds (Parts::bOffset, 0, Parts::slot, h);
    copyButton.setBounds (Parts::copyOffset, 0, Parts::copy, h);
}

void AbCompare::refresh()
{
    const bool aHeard = ab.getHeard() == AbSnapshots::Slot::a;
    const bool bSet = ab.isBSet();
    const auto trim = ab.describeTrim();

    aButton.setToggleState (aHeard, juce::dontSendNotification);
    bButton.setToggleState (! aHeard, juce::dontSendNotification);
    bButton.setColour (juce::TextButton::textColourOffId, neon::cyan.withAlpha (bSet ? unlitText : emptyText));

    aButton.setTooltip (aHeard && trim.isNotEmpty() ? trim : juce::String (slotTip[0]));
    bButton.setTooltip (! bSet ? juce::String (emptyBTip) : ! aHeard && trim.isNotEmpty() ? trim : juce::String (slotTip[1]));

    const auto heard = aHeard ? juce::String ("A") : juce::String ("B");
    const auto other = aHeard ? juce::String ("B") : juce::String ("A");
    copyButton.setButtonText (heard + ">" + other);
    copyButton.setTitle ("Copy " + heard + " to " + other);
    copyButton.setTooltip ("Copy " + heard + " to " + other + ": " + other + " becomes the sound you hear now");
    copyButton.setEnabled (bSet && ! ab.areEqual());
    repaint();
}

juce::PopupMenu AbCompare::createMenu() const
{
    juce::PopupMenu menu;
    const bool bSet = ab.isBSet();
    menu.addItem (copyAToB, "Copy A to B");
    menu.addItem (copyBToA, "Copy B to A", bSet);
    menu.addItem (clearB, "Clear B", bSet);
    return menu;
}

void AbCompare::menuItemChosen (int item)
{
    switch (item)
    {
        case copyAToB: ab.copy (AbSnapshots::Slot::a, AbSnapshots::Slot::b); break;
        case copyBToA: ab.copy (AbSnapshots::Slot::b, AbSnapshots::Slot::a); break;
        case clearB:   ab.clearB(); break;
        default:       break;
    }
}

void AbCompare::mouseDown (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu())
        return;
    createMenu().showMenuAsync (juce::PopupMenu::Options().withTargetComponent (e.eventComponent),
                                [safe = juce::Component::SafePointer<AbCompare> (this)] (int item)
                                {
                                    if (safe != nullptr)
                                        safe->menuItemChosen (item);
                                });
}
