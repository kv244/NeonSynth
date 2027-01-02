// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The Standalone's update check (v1.18.2): state/UpdateCheck (.h, .cpp) and gui/UpdateNotice.
    Never goes online: every check here gets a saved reply from a stand-in for GitHub, and the
    settings live in a temporary folder (never the real Documents/NeonSynth).

      - Versions: parsing ("1.18.3", "v1.18.3", "1.19"), refusing anything else, comparing as numbers.
      - Replies: a real releases/latest reply; drafts, pre-releases, broken and hostile replies
        (not JSON, not an object, a bad tag, an oversized reply) all give nothing; the release page
        is built from the version, never from the reply's own link.
      - Settings: on by default, off and back, the skipped version, unknown lines kept, a damaged
        or oversized file taken as the defaults.
      - The checker: the outcome arrives on the message thread; one check at a time; a checker
        destroyed mid-check calls nothing.
      - The notice: silent at start when current or offline; shown for a newer release; SKIP stores
        the version and the next start is silent; "Check for updates now" ignores the skip and
        says "is the latest" / "Could not reach GitHub"; DOWNLOAD opens the release page.
      - The editor: a plug-in has no notice and "?" opens the manual; the Standalone has the notice
        and "?" has the menu, whose items switch the check at start and check now.

    Build with CMake:  cmake --build build --target UpdateCheckTests; run it, it exits non-zero on
    failure. On Linux it needs an X display (in CI: xvfb-run), like the other editor tests.
*/
#include "EditorTestSupport.h"
#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonSynthEditor.h"
#include "gui/UpdateNotice.h"
#include "state/UpdateCheck.h"

using namespace editortest;
using update::Version;

namespace
{
    juce::String reply (const juce::String& tag, bool draft = false, bool prerelease = false,
                        const juce::String& link = "https://github.com/kv244/NeonSynth/releases/tag/")
    {
        return "{\"url\":\"https://api.github.com/repos/kv244/NeonSynth/releases/1\",\"html_url\":\"" + link + tag
             + "\",\"tag_name\":\"" + tag + "\",\"name\":\"NeonSynth " + tag + "\",\"draft\":" + (draft ? "true" : "false")
             + ",\"prerelease\":" + (prerelease ? "true" : "false") + ",\"assets\":[]}";
    }

    Version newer()   { auto v = update::currentVersion(); return { v.major, v.minor, v.patch + 1 }; }

    /** Pumps the message loop until `done` or 3 s. */
    template <typename Done>
    bool waitFor (Done&& done)
    {
        for (int i = 0; i < 150 && ! done(); ++i)
            pump (20);
        return done();
    }

    void testVersions()
    {
        std::printf ("\nVersions\n");
        check (Version::parse ("1.18.3") == Version { 1, 18, 3 }, "1.18.3");
        check (Version::parse ("v1.18.3") == Version { 1, 18, 3 }, "v1.18.3 (a tag)");
        check (Version::parse ("1.19") == Version { 1, 19, 0 }, "1.19 means 1.19.0");
        for (const auto* bad : { "", "v", "1", "1.18.3.1", "1.18.3-beta", " 1.18.3", "1.-18.3", "1..3", "x.y.z", "1.18.99999", "vv1.2.3" })
            check (! Version::parse (bad).has_value(), "refused: \"" + juce::String (bad) + "\"");
        check (Version { 1, 18, 10 } > Version { 1, 18, 9 }, "1.18.10 is newer than 1.18.9 (numbers, not text)");
        check (Version { 2, 0, 0 } > Version { 1, 99, 99 }, "2.0.0 is newer than 1.99.99");
        check (update::currentVersion().toString() == NEONSYNTH_VERSION_STRING, "the running version is the project's");
        check (update::releasePageFor ({ 1, 18, 3 }).toString (false) == "https://github.com/kv244/NeonSynth/releases/tag/v1.18.3",
               "the release page is built from the version");
    }

    void testReplies()
    {
        std::printf ("\nReplies\n");
        check (update::parseLatestReply (reply ("v1.18.3")) == Version { 1, 18, 3 }, "a full release's reply gives its version");
        check (! update::parseLatestReply (reply ("v1.18.3", true)), "a draft gives nothing");
        check (! update::parseLatestReply (reply ("v1.19.1", false, true)), "a pre-release gives nothing (only full releases count)");
        check (! update::parseLatestReply ("<html>rate limited</html>"), "not JSON");
        check (! update::parseLatestReply ("[1, 2, 3]"), "not an object");
        check (! update::parseLatestReply ("{\"message\":\"Not Found\"}"), "no tag_name (no release yet)");
        check (! update::parseLatestReply ("{\"tag_name\": 118}"), "tag_name not text");
        check (! update::parseLatestReply ("{\"tag_name\":\"v1.18.3\",\"draft\":\"no\"}"), "draft not a boolean");
        check (! update::parseLatestReply (reply ("v1.18.3; rm -rf /")), "a tag that is not a version");
        check (! update::parseLatestReply ("{\"tag_name\":\"v1.18.3\",\"body\":\"" + juce::String::repeatedString ("x", update::maxReplyBytes) + "\"}"),
               "an oversized reply");
        check (! update::parseLatestReply (juce::String::repeatedString ("[", 100000)), "deeply nested brackets do not crash");

        // A hostile reply's own link is never used: DOWNLOAD's page comes from the version.
        const auto hostile = update::parseLatestReply (reply ("v1.18.3", false, false, "https://evil.example/"));
        check (hostile == Version { 1, 18, 3 } && update::releasePageFor (*hostile).getDomain() == "github.com",
               "a reply linking elsewhere still opens github.com");

        using Kind = update::Outcome::Kind;
        const Version running { 1, 18, 2 };
        check (update::judge (reply ("v1.18.3"), running).kind == Kind::newer, "newer");
        check (update::judge (reply ("v1.18.2"), running).kind == Kind::current, "the same version: current");
        check (update::judge (reply ("v1.17.3"), running).kind == Kind::current, "an older release (a dev build): current");
        check (update::judge (std::nullopt, running).kind == Kind::failed, "no reply (offline): failed");
        check (update::judge (juce::String ("garbage"), running).kind == Kind::failed, "a bad reply: failed");
    }

    void testSettings (const juce::File& dir)
    {
        std::printf ("\nSettings\n");
        update::Settings s (dir);
        check (s.checksAtStart(), "on by default (no file)");
        check (! s.skippedVersion().has_value(), "nothing skipped");
        check (s.setChecksAtStart (false) && ! s.checksAtStart(), "switched off");
        check (s.getFile().loadFileAsString() == "check-at-start: off\n", "the file says so in plain text");
        check (update::Settings (dir).checksAtStart() == false, "another instance reads it");
        check (s.setChecksAtStart (true) && s.checksAtStart(), "switched on again");
        check (s.skip ({ 1, 18, 3 }) && s.skippedVersion() == Version { 1, 18, 3 }, "a skipped version");
        check (! s.shouldAnnounce ({ 1, 18, 3 }) && s.shouldAnnounce ({ 1, 18, 4 }), "the skipped version is not announced; the next one is");
        check (s.skip ({ 1, 18, 4 }) && s.getFile().loadFileAsString().containsWholeWord ("1.18.3") == false, "only the last skip is kept");

        s.getFile().replaceWithText ("# my note\nfuture-setting: 7\nskip: 1.18.4\n");
        s.setChecksAtStart (false);
        const auto text = s.getFile().loadFileAsString();
        check (text.contains ("# my note") && text.contains ("future-setting: 7") && text.contains ("skip: 1.18.4"),
               "unknown lines are kept");
        check (! dir.getChildFile (juce::String (update::Settings::fileName) + ".tmp").exists()
                   && dir.findChildFiles (juce::File::findFiles, false).size() == 1,
               "a write leaves no temporary file");

        const unsigned char binary[] = { 'c', 'h', 0, 'e', 0x01, 0xff, 0xfe, '\n' };
        s.getFile().replaceWithData (binary, sizeof (binary));
        check (s.checksAtStart() && ! s.skippedVersion(), "a binary file is taken as the defaults");
        s.getFile().replaceWithText (juce::String::repeatedString ("check-at-start: off\n", 2000));
        check (s.checksAtStart(), "an oversized file is taken as the defaults");
        s.getFile().replaceWithText ("skip: not-a-version\n");
        check (! s.skippedVersion() && s.shouldAnnounce ({ 9, 9, 9 }), "a skip that is no version skips nothing");
        s.getFile().deleteFile();

        update::Settings none { juce::File() };
        check (none.checksAtStart() && ! none.setChecksAtStart (false), "no folder: the defaults, and nothing written");
    }

    void testChecker()
    {
        std::printf ("\nThe checker\n");
        std::atomic<bool> releaseFetch { false };
        std::atomic<bool> fetchedOnMessageThread { true };
        update::Checker checker ([&] (const std::function<bool()>& shouldStop) -> std::optional<juce::String>
                                 {
                                     fetchedOnMessageThread = juce::MessageManager::getInstance()->isThisTheMessageThread();
                                     while (! releaseFetch && ! shouldStop())
                                         juce::Thread::sleep (2);
                                     return reply ("v" + newer().toString());
                                 });
        std::optional<update::Outcome> got;
        bool onMessageThread = false;
        check (checker.start ([&] (update::Outcome o) { got = o; onMessageThread = juce::MessageManager::getInstance()->isThisTheMessageThread(); }),
               "a check starts");
        check (! checker.start ([] (update::Outcome) {}), "one check at a time");
        releaseFetch = true;
        waitFor ([&] { return got.has_value(); });
        const auto outcome = got.value_or (update::Outcome {});
        check (got.has_value() && outcome.kind == update::Outcome::Kind::newer && outcome.latest == newer(), "the outcome arrives");
        check (onMessageThread && ! fetchedOnMessageThread, "fetched off the message thread, answered on it");

        // A checker destroyed while its request runs stops it and calls nothing afterwards.
        bool called = false;
        {
            update::Checker doomed ([] (const std::function<bool()>& shouldStop) -> std::optional<juce::String>
                                    {
                                        while (! shouldStop())
                                            juce::Thread::sleep (2);
                                        return juce::String ("{}");
                                    });
            doomed.start ([&called] (update::Outcome) { called = true; });
            juce::Thread::sleep (20);
        }
        pump (100);
        check (! called, "destroyed mid-check: the request stops, nothing is called");
    }

    void testNotice (const juce::File& dir)
    {
        std::printf ("\nThe notice\n");
        std::optional<juce::String> served;
        int requests = 0;
        auto fake = [&] (const std::function<bool()>&) { ++requests; return served; };
        update::Settings (dir).getFile().deleteFile();

        auto runCheck = [] (UpdateNotice& n, bool manual)
        {
            const bool started = manual ? n.checkNow() : n.checkAtStart();
            waitFor ([&] { return ! n.isChecking(); });
            pump (40);   // the outcome's message
            return started;
        };

        {
            UpdateNotice n (update::Settings (dir), fake);
            n.setBounds (452, 136, 476, 30);

            served = std::nullopt;   // offline
            runCheck (n, false);
            check (n.getState() == UpdateNotice::State::hidden && ! n.isVisible(), "offline at start: silent");

            served = reply ("v" + update::currentVersion().toString());
            runCheck (n, false);
            check (n.getState() == UpdateNotice::State::hidden, "current at start: silent");

            served = reply ("v" + newer().toString(), false, true);
            runCheck (n, false);
            check (n.getState() == UpdateNotice::State::hidden, "a newer pre-release at start: silent");

            served = reply ("v" + newer().toString());
            runCheck (n, false);
            check (n.getState() == UpdateNotice::State::newVersion && n.isVisible()
                       && n.getMessage() == "NeonSynth v" + newer().toString() + " is out",
                   "a newer release: \"NeonSynth v" + newer().toString() + " is out\"");
            check (n.downloadButton.isVisible() && n.skipButton.isVisible() && n.hideButton.isVisible(), "with DOWNLOAD, SKIP THIS VERSION and x");
            check (! n.getWantsKeyboardFocus() && ! n.downloadButton.getWantsKeyboardFocus(), "it never takes the computer keyboard");

            juce::Array<juce::URL> opened;
            n.openPage = [&opened] (const juce::URL& u) { opened.add (u); };
            n.downloadButton.triggerClick();
            pump();
            check (opened.size() == 1 && opened[0] == update::releasePageFor (newer()) && n.getState() == UpdateNotice::State::hidden,
                   "DOWNLOAD opens the release page and hides the notice");

            runCheck (n, false);
            n.hideButton.triggerClick();
            pump();
            check (n.getState() == UpdateNotice::State::hidden && ! update::Settings (dir).skippedVersion(), "x hides it and stores nothing");

            runCheck (n, false);
            n.skipButton.triggerClick();
            pump();
            check (n.getState() == UpdateNotice::State::hidden && update::Settings (dir).skippedVersion() == newer(),
                   "SKIP THIS VERSION stores the version");
            runCheck (n, false);
            check (n.getState() == UpdateNotice::State::hidden, "the next start is silent for the skipped version");

            runCheck (n, true);
            check (n.getState() == UpdateNotice::State::newVersion, "\"Check for updates now\" still shows a skipped newer version");
            n.hideButton.triggerClick();

            served = reply ("v" + update::currentVersion().toString());
            runCheck (n, true);
            check (n.getState() == UpdateNotice::State::current
                       && n.getMessage() == "NeonSynth v" + update::currentVersion().toString() + " is the latest",
                   "checked now, current: \"is the latest\"");
            check (n.willHideItself(), "the result line hides itself after a few seconds");

            served = std::nullopt;
            runCheck (n, true);
            check (n.getState() == UpdateNotice::State::failed && n.getMessage() == "Could not reach GitHub",
                   "checked now, offline: \"Could not reach GitHub\"");

            n.showOutcome ({ update::Outcome::Kind::newer, newer() }, true);
            n.showOutcome ({ update::Outcome::Kind::failed, {} }, true);
            check (n.getState() == UpdateNotice::State::newVersion, "a result line never covers the new-version notice");

            juce::Image image (juce::Image::ARGB, 476, 30, true);
            juce::Graphics g (image);
            n.paint (g);   // paints without a crash in each state
            n.hideButton.triggerClick();
        }

        update::Settings (dir).setChecksAtStart (false);
        {
            requests = 0;
            UpdateNotice n (update::Settings (dir), fake);
            check (! n.checkAtStart() && requests == 0, "switched off: no request at start");
        }
        update::Settings (dir).getFile().deleteFile();
    }

    void testEditor (const juce::File& dir)
    {
        std::printf ("\nThe editor\n");
        int requests = 0;
        UpdateNotice::defaultSettingsFolder = dir;
        UpdateNotice::defaultFetch = [&requests] (const std::function<bool()>&) -> std::optional<juce::String>
        {
            ++requests;
            return std::nullopt;
        };

        {
            NeonSynthProcessor plugin;   // the tests' processor: not the Standalone, like a VST3
            plugin.getMidiLearn().setDefaultFile ({});
            std::unique_ptr<juce::AudioProcessorEditor> editor (plugin.createEditorAndMakeActive());
            auto* ed = dynamic_cast<NeonSynthEditor*> (editor.get());
            pump (100);
            auto* help = ed != nullptr ? dynamic_cast<juce::Button*> (find (*ed, "helpButton")) : nullptr;
            check (ed != nullptr && ed->getUpdateNotice() == nullptr && find (*ed, "updateNotice") == nullptr,
                   "a plug-in has no update notice");
            check (requests == 0, "a plug-in never asks GitHub");
            check (help != nullptr && help->getTooltip() == "Open the user manual", "a plug-in's ? still opens the manual");
            if (ed != nullptr)
                check (ed->createHelpMenu().getNumItems() == 1, "a plug-in's menu would hold only the manual");
        }

        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Standalone);
        {
            NeonSynthProcessor standalone;
            juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
            standalone.getMidiLearn().setDefaultFile ({});
            std::unique_ptr<juce::AudioProcessorEditor> editor (standalone.createEditorAndMakeActive());
            auto* ed = dynamic_cast<NeonSynthEditor*> (editor.get());
            auto* notice = ed != nullptr ? ed->getUpdateNotice() : nullptr;
            check (notice != nullptr && find (*ed, "updateNotice") == notice, "the Standalone has the update notice");
            if (notice != nullptr)
            {
                waitFor ([&] { return ! notice->isChecking() && requests > 0; });
                pump (40);
                check (requests == 1, "the Standalone checks once at start");
                check (notice->getBounds() == juce::Rectangle<int> (452, 136, 476, 30), "over the top of the scope's trace area");
                check (notice->getState() == UpdateNotice::State::hidden, "offline at start: nothing shown");

                auto menu = ed->createHelpMenu();
                juce::Array<int> ids;
                bool ticked = false;
                for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
                {
                    ids.add (it.getItem().itemID);
                    if (it.getItem().itemID == NeonSynthEditor::helpCheckAtStart)
                        ticked = it.getItem().isTicked;
                }
                check (ids == juce::Array<int> { NeonSynthEditor::helpRecord, NeonSynthEditor::helpRecordingsFolder, 0, NeonSynthEditor::helpVisualizer, 0,
                                                 NeonSynthEditor::helpOpenManual, 0, NeonSynthEditor::helpCheckAtStart, NeonSynthEditor::helpCheckNow },
                       "? opens a menu: Record (v1.18.2), the recordings folder, a line, the visualizer (v1.18.4), a line, the manual, a line, check at start, check now");
                check (ticked, "\"Check for updates at start\" is ticked by default");

                ed->helpMenuItemChosen (NeonSynthEditor::helpCheckAtStart);
                check (! update::Settings (dir).checksAtStart(), "unticking it switches the check off in the settings file");
                ed->helpMenuItemChosen (NeonSynthEditor::helpCheckAtStart);
                check (update::Settings (dir).checksAtStart(), "ticking it switches it on again");

                ed->helpMenuItemChosen (NeonSynthEditor::helpCheckNow);
                waitFor ([&] { return ! notice->isChecking() && requests > 1; });
                pump (40);
                check (requests == 2 && notice->getState() == UpdateNotice::State::failed, "\"Check for updates now\" checks and answers");

                juce::Array<juce::URL> urls;
                ed->openUrl = [&urls] (const juce::URL& u) { urls.add (u); };
                ed->openFile = [] (const juce::File&) { return false; };
                ed->manualFolders = {};
                ed->helpMenuItemChosen (NeonSynthEditor::helpOpenManual);
                check (urls.size() == 1, "\"Open the user manual\" opens the manual");
            }
        }
        UpdateNotice::defaultFetch = update::Checker::fetchFromGitHub;
        UpdateNotice::defaultSettingsFolder = update::Settings::defaultFolder();
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("neonsynth-update-check-test");
    dir.deleteRecursively();
    dir.createDirectory();

    testVersions();
    testReplies();
    testSettings (dir);
    testChecker();
    testNotice (dir);
    testEditor (dir);

    dir.deleteRecursively();
    return finish();
}
