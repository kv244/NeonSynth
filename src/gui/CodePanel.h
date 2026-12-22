// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "gui/CodePanelText.h"

class MidiLearn;

/**
    The live code panel (v1.18.0; layout spec in the v1.18.0 code-panel mock-ups): while a control
    is moved, the few lines of C++ behind it, with the control's value written into them as the
    code holds it (0.35f), and a link to those lines at the release's tag on GitHub.

    It sits over the bottom of the view's display (scope, spectrum or harmonics), full width,
    bottom-anchored at y 332 (296 while the scope's SLOW bar shows, v1.18.2), 52 + 14 x rows tall (2 to 8 rows), on every page. A user's change
    shows it: a gesture on a control (drag, wheel, click, a menu pick: what the attachments and
    the views report with begin/endChangeGesture) or a learnt MIDI controller (MidiLearn's move
    count). Host automation, preset loads and modulation send no gesture and never show it.

    v1.18.3: it stays until it is closed, by Esc (the editor's keyPressed calls dismiss()) or by the
    x in its corner, for hosts that keep Esc to themselves. The wheel or the scroll bar moves through
    the block's whole source file: the first scroll opens the panel to 8 rows, with the block marked
    and the rest dimmer. Another control brings back its own block.

    The parameters' gesture callbacks may come from any thread: they only store atomics, read by
    the panel's own 30 Hz timer on the message thread. It never takes the keyboard: a click on it
    gives the keyboard to the editor, as a click anywhere else in the window does.
*/
class CodePanel : public juce::Component,
                  public juce::SettableTooltipClient,
                  private juce::AudioProcessorParameter::Listener,
                  private juce::ScrollBar::Listener,
                  private juce::Timer
{
public:
    static constexpr int timerHz = 30;
    static constexpr int defaultBottom = 332, left = 444, width = 492;   // the view's display: (444, 128, 492, 204)
    static constexpr int slowBottom = 296;   // v1.18.2: above SLOW's bar (452, 298, 476, 26) while it shows
    static constexpr int headerHeight = 22, rowHeight = 14;
    static constexpr double fadeInSeconds = 0.17;

    CodePanel (juce::AudioProcessor& processor, MidiLearn* learn);
    ~CodePanel() override;

    /** v1.18.2: where its bottom edge sits (defaultBottom, or slowBottom over the scope's SLOW bar). */
    void setBottom (int newBottom);
    int getBottomEdge() const noexcept   { return bottom; }

    /** The [CODE] switch: off, it never shows (and hides at once). */
    void setOn (bool shouldBeOn);
    bool isOn() const noexcept   { return on; }

    /** Shows the code behind parameter `index` (an index into getParameters()), as a user's change
        would; nothing if it has no entry. For the gestures, MIDI learn and the tests. */
    void showFor (int parameterIndex);

    /** Hides at once (a page or view change, MIDI learn armed). */
    void hideNow();

    /** Esc or the x: closes it until the next change. False if it was not showing. */
    bool dismiss();

    /** Moves the file by `count` rows (down is positive), opening the panel to 8 rows first. */
    void scrollRows (int count);

    /** True for gestures that must not show it (HARMONICS' own drawing, under the panel). */
    std::function<bool (int parameterIndex)> ignoreGesture;

    /** Opens the link; replaced by the tests. */
    std::function<void (const juce::URL&)> openUrl = [] (const juce::URL& url) { url.launchInDefaultBrowser(); };

    // For the tests and the accessibility description.
    int getShownParameter() const noexcept   { return shown; }
    juce::String getValueText() const        { return value; }
    juce::String getUrl() const;
    float getAlpha() const noexcept          { return alpha; }
    juce::Rectangle<int> getLinkArea() const;
    juce::Rectangle<int> getCloseArea() const;
    bool isScrolling() const noexcept        { return scrolling; }
    juce::String getRowText (int row) const;   // a row on show, 0 at the top
    int getFirstLine() const;                  // the source line of the top row (0 on a wrapped one)
    static juce::String versionString();

    /** The section hue of a parameter: the colour of the panel its control sits in. */
    static juce::Colour hueFor (const juce::String& parameterID);

    void paint (juce::Graphics& g) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void resized() override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    /** One timer step, for the tests (the timer runs it 30 times a second). */
    void tick();

    /** For the tests: stops the panel's own timer, so only their tick() calls move its clock. */
    void useManualClock()   { stopTimer(); }

private:
    void parameterValueChanged (int, float) override {}
    void parameterGestureChanged (int parameterIndex, bool gestureIsStarting) override;
    void timerCallback() override;
    void scrollBarMoved (juce::ScrollBar*, double newRangeStart) override;
    void refreshValue();
    void layOutRows();
    void updateScrollBar();
    int rowsOnShow() const;
    const neon::codepanel::Row* rowAt (int row) const;
    void setAlpha (float a);

    juce::AudioProcessor& processor;
    MidiLearn* midiLearn;
    bool on = true;
    int bottom = defaultBottom;

    // Written by the gesture callbacks (any thread), read by the timer.
    std::atomic<int> gestureParameter { -1 }, gestureCount { 0 };
    int seenGestureCount = 0, seenMoveCount = 0;

    int shown = -1;
    neon::codepanel::Entry entry;
    juce::String value, readout;
    std::vector<neon::codepanel::Row> rows;   // the block alone, as it opens
    juce::StringArray sourceLines;            // its file
    neon::codepanel::Document document;       // the file on rows
    bool scrolling = false;                   // false: `rows`; true: `document` from topRow, 8 rows
    int topRow = 0;
    float wheelRows = 0.0f;                   // the part of a row the wheel has turned
    juce::ScrollBar scrollBar { true };
    float alpha = 0.0f;
    bool linkHovered = false, closeHovered = false, fadingIn = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CodePanel)
};
