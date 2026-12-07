// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>

/**
    @file StepChance.h

    v1.16.5: how the step grid (SequencerView.h) shows and edits a step's chance to play.

    Editing: Alt + vertical drag on a step (or Ctrl + drag, Cmd on macOS: many Linux window managers
    take Alt + drag to move the window) sets the chance, 1 point per pixel, up = more; Alt + wheel
    moves it by wheelStep. The gesture is read on every drag event, like Shift for velocity.

    Drawing (in StepGrid::paintCell, layout spec section 2): at 100% nothing here draws, so the cell is
    exactly as before. Below 100% an "on" step's wash fills only from the bottom up to chance x the
    cell's height, a little brighter there so the fill reads against the empty part, with a line at
    its top; an "off" step draws only a faint line. While the gesture is held a small tag inside
    the cell shows the number ("62%").
*/
namespace StepChance
{
    constexpr int wheelStep = 5;               ///< Alt + one wheel notch: this many points
    constexpr float pixelsPerPoint = 1.0f;     ///< the drag: 1 point per pixel

    /** True for the chance gesture's modifiers: Alt, or Ctrl / Cmd (isCommandDown). */
    inline bool isChanceGesture (const juce::ModifierKeys& mods) noexcept
    {
        return mods.isAltDown() || mods.isCommandDown();
    }

    /** The chance after a vertical drag of `dyUp` pixels (up = positive) from `startChance`. */
    int dragged (int startChance, float dyUp) noexcept;

    /** The y of the top of the fill: the cell's bottom minus chance x its height. */
    float fillTop (juce::Rectangle<float> cell, int chance) noexcept;

    /**
        An "on" step below 100%: its wash from the bottom up to the fill line (instead of the whole
        cell), raised so it reads against the empty part, and the line at its top. `wash` is the
        alpha the whole cell would have had (litGlow @ 0.05 + 0.10 x velocity).
    */
    void paintOnFill (juce::Graphics& g, juce::Rectangle<float> cell, int chance, juce::Colour glow,
                      float wash, juce::Colour line);

    /** An "off" step that keeps a chance below 100%: only its line, faint. */
    void paintOffLine (juce::Graphics& g, juce::Rectangle<float> cell, int chance, juce::Colour line);

    /** The value tag while the gesture is held, inside the cell above the fill line. */
    void paintTag (juce::Graphics& g, juce::Rectangle<float> cell, int chance);

    /** The tag's bounds (for tests and the repaint): 44 x 18, its bottom 4 above the fill line, inside the cell. */
    juce::Rectangle<float> tagBounds (juce::Rectangle<float> cell, int chance) noexcept;

    /** The tag's text: "62%". */
    juce::String text (int chance);
}
