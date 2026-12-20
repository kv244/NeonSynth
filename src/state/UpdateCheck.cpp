// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "state/UpdateCheck.h"

namespace update
{
namespace
{
    const juce::String checkPrefix { "check-at-start:" }, skipPrefix { "skip:" }, recordingsPrefix { "recordings-folder:" };

    /** A version part: 1 to 4 digits, no sign, no spaces. */
    std::optional<int> part (const juce::String& s)
    {
        if (s.isEmpty() || s.length() > 4 || ! s.containsOnly ("0123456789"))
            return std::nullopt;
        return s.getIntValue();
    }
}

std::optional<Version> Version::parse (const juce::String& text)
{
    auto s = text;
    if (s.startsWithChar ('v') || s.startsWithChar ('V'))
        s = s.substring (1);
    if (s.isEmpty() || s.length() > 16)
        return std::nullopt;

    juce::StringArray parts;
    parts.addTokens (s, ".", {});
    if (parts.size() < 2 || parts.size() > 3)
        return std::nullopt;

    const auto major = part (parts[0]), minor = part (parts[1]);
    const auto patch = parts.size() == 3 ? part (parts[2]) : std::optional<int> (0);
    if (! major || ! minor || ! patch)
        return std::nullopt;
    return Version { *major, *minor, *patch };
}

juce::String Version::toString() const
{
    return juce::String (major) + "." + juce::String (minor) + "." + juce::String (patch);
}

Version currentVersion()
{
    return Version::parse (NEONSYNTH_VERSION_STRING).value_or (Version {});
}

juce::URL releasePageFor (const Version& v)
{
    return juce::URL ("https://github.com/kv244/NeonSynth/releases/tag/v" + v.toString());
}

std::optional<Version> parseLatestReply (const juce::String& json)
{
    if (json.isEmpty() || json.getNumBytesAsUTF8() > (size_t) maxReplyBytes)
        return std::nullopt;

    juce::var reply;
    if (juce::JSON::parse (json, reply).failed() || ! reply.isObject())
        return std::nullopt;

    // GitHub never names a draft or a pre-release as "latest"; a reply that does is not trusted.
    if (reply.hasProperty ("draft") && (! reply["draft"].isBool() || (bool) reply["draft"]))
        return std::nullopt;
    if (reply.hasProperty ("prerelease") && (! reply["prerelease"].isBool() || (bool) reply["prerelease"]))
        return std::nullopt;

    const auto& tag = reply["tag_name"];
    if (! tag.isString())
        return std::nullopt;
    return Version::parse (tag.toString());
}

Outcome judge (const std::optional<juce::String>& reply, const Version& running)
{
    if (! reply)
        return {};
    const auto latest = parseLatestReply (*reply);
    if (! latest)
        return {};
    return { *latest > running ? Outcome::Kind::newer : Outcome::Kind::current, *latest };
}

// ---------------------------------------------------------------------------------------------
// Settings

juce::File Settings::defaultFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NeonSynth");
}

Settings::Settings (const juce::File& f)
    : folder (f)
{
}

juce::StringArray Settings::readLines() const
{
    juce::StringArray lines;
    const auto file = getFile();
    if (folder == juce::File() || ! file.existsAsFile() || file.getSize() > maxFileBytes)
        return lines;   // too large to be ours: taken as empty (the defaults)

    juce::MemoryBlock data;
    if (! file.loadFileAsData (data) || data.getSize() > (size_t) maxFileBytes
        || ! juce::CharPointer_UTF8::isValidString (static_cast<const char*> (data.getData()), (int) data.getSize()))
        return lines;

    lines.addLines (juce::String::fromUTF8 (static_cast<const char*> (data.getData()), (int) data.getSize()));
    for (int i = lines.size(); --i >= 0;)
    {
        lines.set (i, lines[i].trimEnd());
        bool clean = lines[i].isNotEmpty();
        for (auto c : lines[i])
            clean = clean && c >= 0x20 && c != 0x7f;
        if (! clean)
            lines.remove (i);   // blank, or not text of ours: never written back
    }
    return lines;
}

bool Settings::replaceLine (const juce::String& prefix, const juce::String& line)
{
    auto lines = readLines();
    for (int i = lines.size(); --i >= 0;)
        if (lines[i].startsWith (prefix))
            lines.remove (i);
    if (line.isNotEmpty())
        lines.add (line);

    if (folder == juce::File() || ! folder.createDirectory())
        return false;
    juce::TemporaryFile temp (getFile());
    return temp.getFile().replaceWithText (lines.joinIntoString ("\n") + (lines.isEmpty() ? "" : "\n"), false, false, "\n")
        && temp.overwriteTargetFileWithTemporary();
}

bool Settings::checksAtStart() const
{
    for (const auto& line : readLines())
        if (line.startsWith (checkPrefix))
            return line.fromFirstOccurrenceOf (checkPrefix, false, false).trim() != "off";
    return true;   // on by default (Julian, 16 Dec 2026)
}

bool Settings::setChecksAtStart (bool on)
{
    return replaceLine (checkPrefix, on ? juce::String() : checkPrefix + " off");
}

std::optional<Version> Settings::skippedVersion() const
{
    for (const auto& line : readLines())
        if (line.startsWith (skipPrefix))
            return Version::parse (line.fromFirstOccurrenceOf (skipPrefix, false, false).trim());
    return std::nullopt;
}

bool Settings::skip (const Version& v)
{
    return replaceLine (skipPrefix, skipPrefix + " " + v.toString());
}

bool Settings::shouldAnnounce (const Version& latest) const
{
    return skippedVersion() != latest;
}

juce::File Settings::recordingsFolder() const
{
    for (const auto& line : readLines())
        if (line.startsWith (recordingsPrefix))
            if (const auto path = line.fromFirstOccurrenceOf (recordingsPrefix, false, false).trim();
                juce::File::isAbsolutePath (path))
                return juce::File (path);
    return {};
}

bool Settings::setRecordingsFolder (const juce::File& f)
{
    return replaceLine (recordingsPrefix, f == juce::File() ? juce::String() : recordingsPrefix + " " + f.getFullPathName());
}

// ---------------------------------------------------------------------------------------------
// Checker

Checker::Checker (Fetch f)
    : juce::Thread ("NeonSynth update check"), fetch (std::move (f))
{
}

Checker::~Checker()
{
    alive->store (false);
    stopThread (timeoutMs + 1000);
}

bool Checker::start (std::function<void (Outcome)> onDone)
{
    if (isThreadRunning())
        return false;
    callback = std::move (onDone);
    return startThread (juce::Thread::Priority::low);
}

void Checker::run()
{
    const auto reply = fetch ([this] { return threadShouldExit(); });
    if (threadShouldExit())
        return;

    const auto outcome = judge (reply, currentVersion());
    juce::MessageManager::callAsync ([this, flag = alive, outcome]
                                     {
                                         if (flag->load() && callback)
                                             callback (outcome);
                                     });
}

std::optional<juce::String> Checker::fetchFromGitHub (const std::function<bool()>& shouldStop)
{
    int status = 0;
    const auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                             .withConnectionTimeoutMs (timeoutMs)
                             .withExtraHeaders ("Accept: application/vnd.github+json\r\n"
                                                "User-Agent: NeonSynth/" NEONSYNTH_VERSION_STRING)
                             .withStatusCode (&status)
                             .withNumRedirectsToFollow (2)
                             .withProgressCallback ([shouldStop] (int, int) { return ! shouldStop(); });

    const auto stream = juce::URL (latestReleaseApi).createInputStream (options);
    if (stream == nullptr || status != 200 || shouldStop())
        return std::nullopt;

    juce::MemoryOutputStream out;
    char buffer[4096];
    while (! stream->isExhausted())
    {
        if (shouldStop())
            return std::nullopt;
        const auto n = stream->read (buffer, (int) sizeof (buffer));
        if (n < 0)
            return std::nullopt;
        if (n == 0)
            break;
        if (out.getDataSize() + (size_t) n > (size_t) maxReplyBytes)
            return std::nullopt;   // far larger than any real reply
        out.write (buffer, (size_t) n);
    }
    return out.toUTF8();
}
}
