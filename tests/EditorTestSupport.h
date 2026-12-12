// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
// The small helpers of the offscreen editor tests (v1.14.0, for PageTests; the same as
// EditorTests' own, which can move here when EditorTests is split).
#include <JuceHeader.h>
#include <cstdio>

namespace editortest
{
    inline int failures = 0;

    inline void check (bool condition, const juce::String& what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what.toRawUTF8());
        if (! condition)
            ++failures;
    }

    /** Lets timers (the editor's 30 Hz refresh) and async messages run. */
    inline void pump (int milliseconds = 60)
    {
        juce::MessageManager::getInstance()->runDispatchLoopUntil (milliseconds);
    }

    /**
        The popup menu opened since the desktop held `windowsBefore` windows, or nullptr if none
        opens within `maxMilliseconds`. A click reaches its button through the message queue, so a
        slow build (sanitizers, Debug) can need more than one pump; the menu is the modal component,
        not the newest desktop window, which since JUCE 9.0.6 can be its shadow (Windows).
    */
    inline juce::Component* waitForMenu (int windowsBefore, int maxMilliseconds = 3000)
    {
        auto& desktop = juce::Desktop::getInstance();
        for (int waited = 0; waited < maxMilliseconds; waited += 10)
        {
            if (desktop.getNumComponents() > windowsBefore)
                if (auto* modal = juce::Component::getCurrentlyModalComponent())
                    return modal;
            pump (10);
        }
        return nullptr;
    }

    /** Presses `key` on an open menu and lets it close: its result reaches the menu's callback only
        when the window is deleted, through the message queue, which a slow build may not reach in
        one pump. */
    inline void pressAndClose (juce::Component& menu, const juce::KeyPress& key, int maxMilliseconds = 3000)
    {
        juce::Component::SafePointer<juce::Component> open (&menu);
        menu.keyPressed (key);
        for (int waited = 0; open != nullptr && waited < maxMilliseconds; waited += 10)
            pump (10);
        pump();
    }

    inline juce::Component* find (juce::Component& root, const juce::String& id)
    {
        if (root.getComponentID() == id)
            return &root;
        for (auto* child : root.getChildren())
            if (auto* found = find (*child, id))
                return found;
        return nullptr;
    }

    /** The first component of type T under root (root included). */
    template <typename T>
    T* findType (juce::Component& root)
    {
        if (auto* t = dynamic_cast<T*> (&root))
            return t;
        for (auto* child : root.getChildren())
            if (auto* found = findType<T> (*child))
                return found;
        return nullptr;
    }

    /** True if the component and all its parents up to the editor are visible. */
    inline bool showing (juce::Component& c, const juce::Component& editor)
    {
        for (auto* p = &c; p != nullptr && p != &editor; p = p->getParentComponent())
            if (! p->isVisible())
                return false;
        return c.getWidth() > 0 && c.getHeight() > 0;
    }

    /** A component's bounds in the editor's coordinates (design units when the editor is at 100%). */
    inline juce::Rectangle<int> boundsIn (juce::Component& ed, juce::Component& c)
    {
        return ed.getLocalArea (&c, c.getLocalBounds());
    }

    /** The shown, named components under the editor, without the scanlines. */
    inline juce::Array<juce::Component*> shownNamed (juce::Component& ed)
    {
        juce::Array<juce::Component*> shown;
        std::function<void (juce::Component&)> collect = [&] (juce::Component& c)
        {
            for (auto* child : c.getChildren())
            {
                if (child->getComponentID().isNotEmpty() && child->getComponentID() != "scanlines" && showing (*child, ed))
                    shown.add (child);
                collect (*child);
            }
        };
        collect (ed);
        return shown;
    }

    inline int finish()
    {
        std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
        return failures == 0 ? 0 : 1;
    }
}
