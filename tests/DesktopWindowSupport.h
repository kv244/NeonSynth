// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
// v1.15.0: for the tests that open real windows (a popup menu, an AlertWindow, the file chooser),
// so far PresetTests and EditorViewTests; the other offscreen tests open none.
//
// On Linux, JUCE installs its X error handler (which ignores errors) only in a JUCEApplication
// (XWindowSystem's constructor checks JUCEApplicationBase::isStandaloneApp()). A test program is
// not one, so Xlib's default handler is left in place, and it exits the program on the first X
// error. Under Xvfb with no window manager JUCE's first window raises one (a property set with an
// atom only a window manager creates), so the test would end there with exit code 1. This
// installs a handler that ignores X errors, as JUCE's own does in an application.
#include <JuceHeader.h>

namespace desktoptest
{
   #if JUCE_LINUX || JUCE_BSD
    /** Xlib's XErrorHandler, with its two pointers (Display*, XErrorEvent*) left opaque. */
    using XErrorHandlerFn = int (*) (void*, void*);

    inline int ignoreXError (void*, void*)   { return 0; }
   #endif

    /** Call once, before the first window. Does nothing off Linux, or where libX11 cannot be loaded. */
    inline void ignoreXErrorsLikeAJuceApplication()
    {
       #if JUCE_LINUX || JUCE_BSD
        // The same library JUCE loads (X11Symbols opens "libX11.so.6"); kept open for the whole run.
        static juce::DynamicLibrary x11 ("libX11.so.6");
        using SetHandlerFn = XErrorHandlerFn (*) (XErrorHandlerFn);
        if (auto* set = reinterpret_cast<SetHandlerFn> (x11.getFunction ("XSetErrorHandler")))
            set (ignoreXError);
       #endif
    }
}
