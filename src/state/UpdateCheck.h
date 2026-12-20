// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <functional>
#include <optional>

/**
    The Standalone's update check (v1.18.2): the logic, with no GUI (the notice is gui/UpdateNotice).

    At start, and when "Check for updates now" is chosen in the "?" menu, a background thread asks
    GitHub for the latest release of NeonSynth:

        GET https://api.github.com/repos/kv244/NeonSynth/releases/latest

    That address only ever names a full release: GitHub leaves drafts and pre-releases out of it,
    and the reply is checked for both anyway. Nothing about the user is sent: the request carries
    only NeonSynth's name and version (GitHub asks every client for a User-Agent). It runs only in
    the Standalone, never in a plug-in, never on the audio thread; offline, a timeout or any odd
    reply is silent at start (a manual check says "Could not reach GitHub").

    The reply is untrusted input: at most maxReplyBytes are read, it must parse as a JSON object,
    tag_name must be a plain version (1.18.3 or v1.18.3), and the page opened by DOWNLOAD is always
    built from the version (releasePageFor), never taken from the reply.

    Settings: Documents/NeonSynth/Update check.txt (beside Favourites.txt and "MIDI learn.txt"),
    plain text, one setting a line:

        check-at-start: off       only when the check is switched off (on is the default)
        skip: 1.18.3              the version whose notice "SKIP THIS VERSION" dismissed
        recordings-folder: <path> v1.18.2: where takes are saved, once one was chosen with CHANGE...

    Not a parameter, not in the session or a preset: every Standalone on the computer shares it.
    Unknown lines are kept, so a later version's settings survive an older NeonSynth.
*/
namespace update
{
    /** major.minor.patch, compared as numbers (1.18.10 is newer than 1.18.9). */
    struct Version
    {
        int major = 0, minor = 0, patch = 0;

        /** "1.18.3" or "v1.18.3"; two parts ("1.19") mean patch 0. Anything else: nothing. */
        static std::optional<Version> parse (const juce::String& text);

        juce::String toString() const;   // "1.18.3"

        friend bool operator== (const Version&, const Version&) = default;
        friend auto operator<=> (const Version&, const Version&) = default;
    };

    /** The running NeonSynth's version (the project's version in CMakeLists.txt). */
    Version currentVersion();

    /** https://github.com/kv244/NeonSynth/releases/tag/v1.18.3 */
    juce::URL releasePageFor (const Version& v);

    inline constexpr const char* latestReleaseApi = "https://api.github.com/repos/kv244/NeonSynth/releases/latest";
    inline constexpr int maxReplyBytes = 256 * 1024;
    inline constexpr int timeoutMs = 5000;

    /** The version in a releases/latest reply; nothing for a draft, a pre-release or a bad reply. */
    std::optional<Version> parseLatestReply (const juce::String& json);

    /** What a check found. */
    struct Outcome
    {
        enum class Kind { newer, current, failed };
        Kind kind = Kind::failed;
        Version latest;   // with newer and current
    };

    /** The outcome for a reply (nothing: the request failed) against the running version. */
    Outcome judge (const std::optional<juce::String>& reply, const Version& running);

    /** The settings file. Message thread only; read again each time it is needed. */
    class Settings
    {
    public:
        static constexpr const char* fileName = "Update check.txt";
        static constexpr juce::int64 maxFileBytes = juce::int64 { 16 } * 1024;

        /** Documents/NeonSynth. */
        static juce::File defaultFolder();

        explicit Settings (const juce::File& folder = defaultFolder());

        juce::File getFile() const   { return folder.getChildFile (fileName); }

        bool checksAtStart() const;
        bool setChecksAtStart (bool on);   // false if the file could not be written

        std::optional<Version> skippedVersion() const;
        bool skip (const Version& v);

        /** Show a notice for `latest` at start? Not if it is the skipped version. */
        bool shouldAnnounce (const Version& latest) const;

        /** v1.18.2 Record what you play: the folder chosen for takes, or a default File (none chosen). */
        juce::File recordingsFolder() const;
        bool setRecordingsFolder (const juce::File& f);   // a default File forgets it

    private:
        juce::StringArray readLines() const;
        bool replaceLine (const juce::String& prefix, const juce::String& line);   // line "" removes it

        juce::File folder;
    };

    /**
        Asks GitHub on a thread of its own and hands the outcome to `onDone` on the message thread
        (never after the checker is gone). One check at a time; destroying the checker stops it
        (the request is cut at its next block and within the timeout).
    */
    class Checker : private juce::Thread
    {
    public:
        /** Returns the reply's text, or nothing if the request failed. Runs on the checker's thread. */
        using Fetch = std::function<std::optional<juce::String> (const std::function<bool()>& shouldStop)>;

        explicit Checker (Fetch fetch = fetchFromGitHub);
        ~Checker() override;

        /** False if a check is still running (then nothing new starts). */
        bool start (std::function<void (Outcome)> onDone);

        bool isChecking() const   { return isThreadRunning(); }

        /** The real request: GET latestReleaseApi, 5 s timeout, at most maxReplyBytes, status 200 only. */
        static std::optional<juce::String> fetchFromGitHub (const std::function<bool()>& shouldStop);

    private:
        void run() override;

        Fetch fetch;
        std::function<void (Outcome)> callback;
        std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true);
    };
}
