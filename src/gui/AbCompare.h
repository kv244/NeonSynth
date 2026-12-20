// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "state/AbSnapshots.h"

/**
    A/B compare in the header (v1.18.2, layout-spec.md section 6): [A] [B] [A>B], right of SAVE.

    [A] and [B] are radio toggles, the lit one heard; [B] is dim while empty, and the first click
    on it copies the heard sound into B. [A>B] ([B>A] while B is heard) copies the heard sound
    onto the other slot; it is disabled while B is empty or A and B are the same. A right-click on
    any of the three: Copy A to B, Copy B to A, Clear B. The lit button's tooltip names the
    loudness trim in force (AbSnapshots::describeTrim()).

    All of it lives in AbSnapshots, kept by the processor; this only shows it and follows its
    change messages. One control ("abCompare"): the children carry no component IDs, like the
    preset bar's. Message thread only.
*/
class AbCompare : public juce::Component,
                  private juce::ChangeListener
{
public:
    explicit AbCompare (AbSnapshots& snapshots);
    ~AbCompare() override;

    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;

    /** The right-click menu (the tests read it). */
    juce::PopupMenu createMenu() const;

    enum MenuItem { copyAToB = 1, copyBToA, clearB };

    /** What choosing a menu item does (also for the tests). */
    void menuItemChosen (int item);

    /** The three buttons, for the tests: [A], [B], the copy button. */
    juce::TextButton& getButton (int i) noexcept   { return i == 0 ? aButton : i == 1 ? bButton : copyButton; }

    /** Reads the state into the buttons (the change messages call it). */
    void refresh();

    /** The parts inside the control (474, 26, 90, 32): [A] at 0, [B] at 26, the copy button at 52.
        layout-spec.md drew the copy button (528, 26, 36, 32); "[A>B]" needs 32.3 px at the header's
        14 px and the look leaves 2 px each side, so it starts 2 px left, 2 px after [B] as [B] after [A]. */
    struct Parts
    {
        static constexpr int slot = 24;    ///< [A] and [B]
        static constexpr int copy = 38;    ///< [A>B]
        static constexpr int bOffset = 26, copyOffset = 52;
    };

private:
    /** A button that acts on a left click (or Space, Return, a screen reader's press) only: a
        right-click opens the menu instead. */
    struct Part : juce::TextButton
    {
        using juce::TextButton::TextButton;
        using juce::TextButton::clicked;
        std::function<void()> onPress;
        void clicked (const juce::ModifierKeys& modifiers) override
        {
            if (! modifiers.isPopupMenu() && onPress != nullptr)
                onPress();
        }
    };

    void changeListenerCallback (juce::ChangeBroadcaster*) override   { refresh(); }

    AbSnapshots& ab;
    Part aButton { "A" }, bButton { "B" }, copyButton { "A>B" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AbCompare)
};
