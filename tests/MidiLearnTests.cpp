// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    MIDI learn (v1.16.2): plugin/MidiLearn through the processor, with no default file.

      - Armed, the next CC is learnt for that parameter; the learning message moves nothing, nor
        does the mapping's first message; an absolute knob then sets the value (v / 127).
      - An encoder sending 65, 65 is relative around 64 and steps up; 127, 127 is two's
        complement and steps down.
      - One CC per parameter: learning another CC for it drops the first. FORGET and Forget all.
      - The mod wheel and the pedals are never learnt.
      - The mapping goes to the state (syncToState) and comes back from a saved session; loading
        a preset keeps it; a hand-edited mapping with junk in it keeps only the good entries.
      - The MiniLab 3 map: twelve controls, each on its parameter.

    Build with CMake:  cmake --build build --target MidiLearnTests; run it, it exits non-zero on failure.
*/
#include "plugin/NeonSynthProcessor.h"
#include <cmath>
#include <cstdio>
#include <memory>

namespace
{
    int failures = 0;

    void check (bool condition, const char* what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what);
        if (! condition)
            ++failures;
    }

    int indexOf (juce::AudioProcessor& p, const juce::String& id)
    {
        const auto& params = p.getParameters();
        for (int i = 0; i < params.size(); ++i)
            if (const auto* q = dynamic_cast<const juce::AudioProcessorParameterWithID*> (params[i]); q != nullptr && q->paramID == id)
                return i;
        return -1;
    }

    float value (juce::AudioProcessor& p, const juce::String& id)   { return p.getParameters()[indexOf (p, id)]->getValue(); }

    void cc (MidiLearn& learn, int controller, int v)
    {
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::controllerEvent (1, controller, v), 0);
        learn.process (m);
    }

    std::unique_ptr<NeonSynthProcessor> fresh()
    {
        auto p = std::make_unique<NeonSynthProcessor>();
        p->getMidiLearn().setDefaultFile ({});
        p->getMidiLearn().forgetAll();
        return p;
    }
}

int main()
{
    {
        auto p = fresh();
        auto& learn = p->getMidiLearn();
        const int cutoff = indexOf (*p, "cutoff");
        const float before = value (*p, "cutoff");
        learn.arm (cutoff);
        cc (learn, 74, 10);
        check (learn.getController (cutoff) == 74 && learn.getArmed() < 0, "armed: the next CC is learnt");
        check (value (*p, "cutoff") == before, "the learning message moves nothing");
        cc (learn, 74, 40);
        check (std::abs (value (*p, "cutoff") - 40.0f / 127.0f) < 1.0e-6f, "an absolute knob sets v / 127");
        cc (learn, 74, 127);
        check (value (*p, "cutoff") == 1.0f, "... to the top");

        const int res = indexOf (*p, "filterRes");
        learn.arm (res);
        cc (learn, 20, 65);
        const float r0 = value (*p, "filterRes");
        cc (learn, 20, 65);
        cc (learn, 20, 65);
        check (std::abs (value (*p, "filterRes") - (r0 + 2.0f / 127.0f)) < 0.003f && value (*p, "filterRes") > r0, "65, 65: relative around 64, steps up");

        const int drive = indexOf (*p, "filterDrive");
        learn.arm (drive);
        cc (learn, 21, 127);
        p->getParameters()[drive]->setValueNotifyingHost (0.5f);
        cc (learn, 21, 127);
        cc (learn, 21, 127);
        check (std::abs (value (*p, "filterDrive") - (0.5f - 2.0f / 127.0f)) < 0.003f, "127, 127: two's complement, steps down");

        learn.arm (cutoff);
        cc (learn, 75, 0);
        check (learn.getController (cutoff) == 75, "one CC per parameter: the new one replaces it");
        cc (learn, 74, 0);
        check (value (*p, "cutoff") == 1.0f, "... and the old CC no longer moves it");

        for (const int c : { 1, 33, 64, 68 })
        {
            learn.arm (cutoff);
            cc (learn, c, 0);
            learn.cancel();
        }
        check (learn.getController (cutoff) == 75, "the mod wheel and the pedals are never learnt");

        learn.syncToState();
        juce::MemoryBlock saved;
        p->getStateInformation (saved);
        auto q = fresh();
        q->setStateInformation (saved.getData(), (int) saved.getSize());
        check (q->getMidiLearn().getController (cutoff) == 75 && q->getMidiLearn().getController (res) == 20,
               "the mapping comes back with the session");

        q->setCurrentProgram (3);
        check (q->getMidiLearn().getController (cutoff) == 75, "loading a preset keeps it");

        learn.forget (cutoff);
        check (learn.getController (cutoff) < 0 && learn.getController (res) == 20, "FORGET drops one");
        learn.forgetAll();
        check (learn.getController (res) < 0, "Forget all drops the rest");

        learn.fromText ("74:cutoff:1;999:cutoff:1;12:noSuchParam:0;x:y:z;1:glide:1;13:glide:9;14:width:3");
        check (learn.getController (cutoff) == 74 && learn.getController (indexOf (*p, "glide")) < 0
                   && learn.getController (indexOf (*p, "width")) == 14,
               "a hand-edited mapping keeps only its good entries");

        learn.loadMiniLab3Map();
        int mapped = 0;
        for (const auto& a : MidiLearn::miniLab3Map())
            mapped += learn.getController (indexOf (*p, a.parameterId)) == a.controller ? 1 : 0;
        check (mapped == 12, "the MiniLab 3 map: twelve controls on their parameters");
    }

    std::printf (failures == 0 ? "\nALL PASSED (0 failures)\n" : "\nFAILED (%d failures)\n", failures);
    return failures == 0 ? 0 : 1;
}
