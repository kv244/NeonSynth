// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Unit tests for the MIDI logger (plugin/MidiLogger.h, .cpp; v1.15.0), on its own: no processor.

      - The log's lines: "[<seconds>s] <JUCE's description>", in the order pushed, the time from
        the sample counter (block start + the event's offset) at the rate set, three decimals; the
        format log_to_midi.py reads. A rate of 0 does not divide by zero (it counts as 1 Hz).
      - SysEx longer than 16 bytes is cut to 16 and marked "SysEx (truncated)"; one of 16 or
        fewer is described whole.
      - Nothing is logged before start() or after stop(); start() truncates the file, start() on
        another file finishes the first; a file that cannot be opened makes start() fail and
        the logger stay off.
      - The writer thread writes on its own, while logging goes on (not only at stop()).
      - A full FIFO drops events and says how many; none is lost without being counted.
      - findMidiLogPath: NEONSYNTH_MIDILOG, then BASICSYNTH_MIDILOG, then (Standalone only)
        "--midilog <file>" on the command line (not on Windows, where JUCE reads the process's
        real command line); midiLogFileForNewInstance: the first instance uses the path, later
        ones add -2, -3 before the extension.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target MidiLoggerTests
    Run the resulting MidiLoggerTests executable; it exits non-zero on failure.
*/
#include "plugin/MidiLogger.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

#if ! JUCE_WINDOWS
namespace juce
{
    // JUCE's copy of main()'s arguments (juce_core), which getCommandLineParameterArray() reads
    // outside Windows; a JUCEApplication sets them in its main(), this test sets them itself.
    extern const char* const* juce_argv;
    extern int juce_argc;
}
#endif

namespace
{
    int failures = 0;

    void check (bool condition, const juce::String& what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what.toRawUTF8());
        if (! condition)
            ++failures;
    }

    void setEnv (const char* name, const char* value)   // nullptr unsets
    {
       #if JUCE_WINDOWS
        _putenv_s (name, value != nullptr ? value : "");
       #else
        if (value != nullptr)
            setenv (name, value, 1);
        else
            unsetenv (name);
       #endif
    }

    juce::StringArray readLines (const juce::File& file)
    {
        juce::StringArray lines;
        lines.addLines (file.loadFileAsString());
        lines.removeEmptyStrings();
        return lines;
    }

    juce::String expectedLine (double seconds, const juce::MidiMessage& m)
    {
        return "[" + juce::String::formatted ("%.3f", seconds) + "s] " + m.getDescription();
    }

    //==========================================================================
    void testLines (const juce::File& dir)
    {
        std::printf ("The log's lines\n");
        const auto file = dir.getChildFile ("lines.log");
        MidiLogger logger;
        logger.setSampleRate (48000.0);
        check (logger.start (file), "start() opens the file");

        const auto on   = juce::MidiMessage::noteOn (1, 45, (juce::uint8) 51);
        const auto off  = juce::MidiMessage::noteOff (1, 45, (juce::uint8) 0);
        const auto cc   = juce::MidiMessage::controllerEvent (2, 1, 64);
        const auto bend = juce::MidiMessage::pitchWheel (1, 12000);
        const auto all  = juce::MidiMessage::allNotesOff (1);

        juce::MidiBuffer first, second;
        first.addEvent (on, 0);
        first.addEvent (cc, 240);
        second.addEvent (bend, 10);
        second.addEvent (off, 100);
        second.addEvent (all, 100);
        logger.push (first, 0);
        logger.push (second, 48000 * 6 + 12480);   // a block 6.26 s in
        logger.stop();

        const auto lines = readLines (file);
        const juce::StringArray expected { expectedLine (0.0, on), expectedLine (0.005, cc),
                                           expectedLine (6.260 + 10.0 / 48000.0, bend),
                                           expectedLine (6.260 + 100.0 / 48000.0, off), expectedLine (6.260 + 100.0 / 48000.0, all) };
        check (lines == expected, "each event is one line, in order, at block start + offset in seconds: " + lines.joinIntoString (" | "));
        check (lines.size() == 5 && lines[0] == "[0.000s] Note on A1 Velocity 51 Channel 1"
                   && lines[3] == "[6.262s] Note off A1 Velocity 0 Channel 1" && lines[4] == "[6.262s] All notes off Channel 1",
               "the lines are the format log_to_midi.py reads");

        // A rate of 0 (before prepareToPlay, or a broken host) counts as 1 Hz rather than dividing by zero.
        const auto zero = dir.getChildFile ("zero-rate.log");
        logger.setSampleRate (0.0);
        logger.start (zero);
        juce::MidiBuffer one;
        one.addEvent (on, 2);
        logger.push (one, 3);
        logger.stop();
        check (readLines (zero) == juce::StringArray { expectedLine (5.0, on) }, "at a rate of 0 the time is the sample count");
    }

    //==========================================================================
    void testSysEx (const juce::File& dir)
    {
        std::printf ("SysEx\n");
        const auto file = dir.getChildFile ("sysex.log");
        MidiLogger logger;
        logger.start (file);

        std::vector<juce::uint8> longBody (30), shortBody (10);
        for (size_t i = 0; i < longBody.size(); ++i)
            longBody[i] = (juce::uint8) (i + 1);
        for (size_t i = 0; i < shortBody.size(); ++i)
            shortBody[i] = (juce::uint8) (0x40 + i);
        const auto longMessage  = juce::MidiMessage::createSysExMessage (longBody.data(), (int) longBody.size());    // 32 bytes with F0 and F7
        const auto shortMessage = juce::MidiMessage::createSysExMessage (shortBody.data(), (int) shortBody.size());  // 12 bytes

        juce::MidiBuffer midi;
        midi.addEvent (longMessage, 0);
        midi.addEvent (shortMessage, 1);
        logger.push (midi, 0);
        logger.stop();

        const auto lines = readLines (file);
        const auto firstSixteen = juce::String::toHexString (longMessage.getRawData(), 16);
        check (lines.size() == 2 && lines[0] == "[0.000s] SysEx (truncated): " + firstSixteen,
               "a 32-byte SysEx is cut to its first 16 bytes and marked: " + lines[0]);
        check (lines.size() == 2 && lines[1] == expectedLine (1.0 / 44100.0, shortMessage),
               "a 12-byte SysEx is logged whole, at the default rate of 44.1 kHz: " + lines[1]);
    }

    //==========================================================================
    void testStartAndStop (const juce::File& dir)
    {
        std::printf ("start() and stop()\n");
        const auto on = juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100);
        juce::MidiBuffer midi;
        midi.addEvent (on, 0);

        const auto a = dir.getChildFile ("a.log"), b = dir.getChildFile ("b.log");
        a.replaceWithText ("an old log\nfrom last time\n");
        MidiLogger logger;
        logger.setSampleRate (1000.0);
        logger.push (midi, 1000);                 // not started: dropped, not queued
        logger.start (a);
        check (a.existsAsFile() && a.getSize() == 0, "start() truncates the file");
        logger.push (midi, 2000);
        check (logger.start (b), "start() on another file");
        logger.push (midi, 3000);
        logger.stop();
        logger.push (midi, 4000);                 // stopped: ignored
        logger.stop();                            // twice is harmless
        check (readLines (a) == juce::StringArray { expectedLine (2.0, on) },
               "the first file holds only what was pushed while it was open (not before start())");
        check (readLines (b) == juce::StringArray { expectedLine (3.0, on) }, "the second only its own, and nothing after stop()");

        // A path that cannot be opened (its folder is a file): start() fails and the logger stays off.
        const auto notAFolder = dir.getChildFile ("plain-file");
        notAFolder.replaceWithText ("x");
        const auto bad = notAFolder.getChildFile ("midi.log");
        check (! logger.start (bad), "start() fails on a file that cannot be opened");
        logger.push (midi, 0);
        logger.stop();
        check (! bad.exists(), "and nothing is written anywhere");
        check (readLines (b).size() == 1, "nor to the file logged before");
    }

    //==========================================================================
    void testWriterThread (const juce::File& dir)
    {
        std::printf ("The writer thread\n");
        const auto file = dir.getChildFile ("live.log");
        MidiLogger logger;
        logger.setSampleRate (48000.0);
        logger.start (file);
        juce::MidiBuffer midi;
        for (int i = 0; i < 8; ++i)
            midi.addEvent (juce::MidiMessage::noteOn (1, 60 + i, (juce::uint8) 90), i);
        logger.push (midi, 0);

        // The writer wakes every 50 ms; give it up to 5 s on a loaded machine.
        int lines = 0;
        for (int waited = 0; waited < 5000 && lines < 8; waited += 10)
        {
            juce::Thread::sleep (10);
            lines = readLines (file).size();
        }
        check (lines == 8, "the log is written while logging goes on, before stop()");
        logger.stop();
        check (readLines (file).size() == 8, "stop() adds nothing already written");
    }

    //==========================================================================
    void testFullFifo (const juce::File& dir)
    {
        std::printf ("A full FIFO\n");
        const auto file = dir.getChildFile ("full.log");
        MidiLogger logger;
        logger.start (file);

        // 20 000 events in one block: the FIFO holds 4095, and the writer, waking every 50 ms,
        // cannot empty it four times over while one push() runs.
        constexpr int pushed = 20000;
        juce::MidiBuffer midi;
        for (int i = 0; i < pushed; ++i)
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), i);
        logger.push (midi, 0);
        logger.stop();

        int logged = 0, dropped = 0, markers = 0, wellFormed = 0;
        for (const auto& line : readLines (file))
        {
            if (line.startsWith ("[dropped "))
            {
                ++markers;
                const auto count = line.fromFirstOccurrenceOf ("[dropped ", false, false).upToFirstOccurrenceOf (" ", false, false);
                wellFormed += count.containsOnly ("0123456789") && count.getIntValue() > 0
                              && line == "[dropped " + count + " events: log FIFO full]" ? 1 : 0;
                dropped += count.getIntValue();
            }
            else if (line.contains ("Note on C3"))
                ++logged;
        }
        check (dropped > 0 && logged >= 4095 && logged < pushed,
               "events past what the FIFO holds (4095: a juce::AbstractFifo of 4096 keeps one slot free) are dropped (" + juce::String (logged) + " logged, " + juce::String (dropped) + " dropped)");
        check (logged + dropped == pushed, "every event is either logged or counted as dropped");
        check (markers >= 1 && wellFormed == markers, "the count is logged as \"[dropped N events: log FIFO full]\"");
    }

    //==========================================================================
    void testPaths()
    {
        std::printf ("The log's path\n");
        using Wrapper = juce::AudioProcessor::WrapperType;
        setEnv ("NEONSYNTH_MIDILOG", nullptr);
        setEnv ("BASICSYNTH_MIDILOG", nullptr);
        check (MidiLogger::findMidiLogPath (Wrapper::wrapperType_VST3).isEmpty(), "no variable and a plugin: no log");

        setEnv ("BASICSYNTH_MIDILOG", "old-name.log");
        check (MidiLogger::findMidiLogPath (Wrapper::wrapperType_VST3) == "old-name.log", "BASICSYNTH_MIDILOG, the name before v1.4, still works");
        setEnv ("NEONSYNTH_MIDILOG", "new-name.log");
        check (MidiLogger::findMidiLogPath (Wrapper::wrapperType_VST3) == "new-name.log", "NEONSYNTH_MIDILOG comes first");

       #if ! JUCE_WINDOWS
        const char* withValue[] = { "NeonSynth", "--audio", "--midilog", "\"my log.txt\"" };
        const char* withoutValue[] = { "NeonSynth", "--midilog" };
        const auto savedArgv = juce::juce_argv;
        const auto savedArgc = juce::juce_argc;

        juce::juce_argv = withValue;
        juce::juce_argc = 4;
        check (MidiLogger::findMidiLogPath (Wrapper::wrapperType_Standalone) == "new-name.log",
               "the variable comes before the command line");
        setEnv ("NEONSYNTH_MIDILOG", nullptr);
        setEnv ("BASICSYNTH_MIDILOG", nullptr);
        check (MidiLogger::findMidiLogPath (Wrapper::wrapperType_Standalone) == "my log.txt",
               "the Standalone takes --midilog's file from the command line, unquoted");
        check (MidiLogger::findMidiLogPath (Wrapper::wrapperType_VST3).isEmpty(), "a plugin ignores the command line (it is the host's)");
        juce::juce_argv = withoutValue;
        juce::juce_argc = 2;
        check (MidiLogger::findMidiLogPath (Wrapper::wrapperType_Standalone).isEmpty(), "--midilog last, with no file after it: no log");

        juce::juce_argv = savedArgv;
        juce::juce_argc = savedArgc;
       #endif
        setEnv ("NEONSYNTH_MIDILOG", nullptr);
        setEnv ("BASICSYNTH_MIDILOG", nullptr);

        // The count is one for the whole process, so these run in this order, once.
        const auto cwd = juce::File::getCurrentWorkingDirectory();
        check (MidiLogger::midiLogFileForNewInstance ("logs/midi.log") == cwd.getChildFile ("logs/midi.log"),
               "the first instance logs to the path as given, relative to the working directory");
        check (MidiLogger::midiLogFileForNewInstance ("logs/midi.log") == cwd.getChildFile ("logs/midi-2.log"),
               "the second adds -2 before the extension");
        const auto absolute = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("trace");
        check (MidiLogger::midiLogFileForNewInstance (absolute.getFullPathName()) == absolute.getSiblingFile ("trace-3"),
               "the third, on an absolute path without an extension, adds -3");
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;   // the writer is a juce::Thread
    const auto dir = juce::File::createTempFile ("neonsynth-midilog");
    dir.createDirectory();

    testLines (dir);
    testSysEx (dir);
    testStartAndStop (dir);
    testWriterThread (dir);
    testFullFifo (dir);
    testPaths();

    dir.deleteRecursively();
    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
