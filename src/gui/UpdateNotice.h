// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "state/UpdateCheck.h"

/**
    The Standalone's update notice (v1.18.2, layout spec in the v1.18.2 update-check mock-ups):
    a strip over the top of the SCOPE's trace area, (452, 136, 476, 30) on the design grid.
    Only the Standalone's editor creates it; a plug-in never has one and never goes online.

      new version   "NeonSynth v1.18.3 is out" [DOWNLOAD] [SKIP THIS VERSION] [x], until one is
                    clicked: DOWNLOAD opens the release page, SKIP stores the version in the
                    settings file (no notice for it at start again), x hides it until next start.
      current       "NeonSynth v1.18.2 is the latest", only after "Check for updates now"; 6 s.
      failed        "Could not reach GitHub", only after "Check for updates now"; 6 s.

    The check at start is silent unless there is a newer, not skipped, release. "Check for
    updates now" ignores the skipped version (the user asked). It never takes the keyboard, so
    playing on the computer keys is never interrupted. Message thread only; the request runs on
    update::Checker's thread.
*/
class UpdateNotice : public juce::Component, private juce::Timer
{
public:
    enum class State { hidden, newVersion, current, failed };

    static constexpr int resultSeconds = 6;

    /** What a notice made with no arguments uses (the editor's); the tests point both elsewhere. */
    static inline juce::File defaultSettingsFolder = update::Settings::defaultFolder();
    static inline update::Checker::Fetch defaultFetch = update::Checker::fetchFromGitHub;

    explicit UpdateNotice (update::Settings settings = update::Settings (defaultSettingsFolder),
                           update::Checker::Fetch fetch = defaultFetch);
    ~UpdateNotice() override;

    /** The check at start, if the settings allow it. False if no check started. */
    bool checkAtStart();

    /** "Check for updates now". False if a check is already running. */
    bool checkNow();

    bool isChecking() const                     { return checker.isChecking(); }
    update::Settings& getSettings()             { return settings; }
    State getState() const                      { return state; }
    juce::String getMessage() const             { return message; }
    const update::Version& getLatest() const    { return latest; }
    bool willHideItself() const                 { return isTimerRunning(); }   // a result line, for 6 s

    /** Opens the release page; replaced by the tests. */
    std::function<void (const juce::URL&)> openPage = [] (const juce::URL& url) { url.launchInDefaultBrowser(); };

    juce::TextButton downloadButton { "DOWNLOAD" }, skipButton { "SKIP THIS VERSION" }, hideButton { juce::String::fromUTF8 ("\xc3\x97") };

    void paint (juce::Graphics& g) override;
    void resized() override;

    /** For the tests: what a finished check would show. */
    void showOutcome (const update::Outcome& outcome, bool manual);

private:
    bool start (bool manual);
    void show (State s, juce::String text);
    void hide();
    void timerCallback() override;

    update::Settings settings;
    update::Checker checker;
    State state = State::hidden;
    juce::String message;
    update::Version latest;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UpdateNotice)
};
