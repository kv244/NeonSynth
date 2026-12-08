// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The preset bar, part of the PresetTests program (compiled into it, in a file of its own so
    PresetTests.cpp stays under 50 KB; split in v1.17.1): its controls, its menu and stepping, and
    with a display (xvfb-run on Linux) the menu, SAVE's window, the replace question, the warnings
    and Load a preset file... (see PresetTests.cpp's opening comment).
*/
#include "PresetTestHelpers.h"
#include "gui/PresetBar.h"
#include <map>
#include <set>

namespace presettest
{
    //==========================================================================
    void testPresetBar (const juce::File& dir)
    {
        std::printf ("Preset bar\n");
        NeonSynthProcessor p;
        auto& presets = p.getPresetManager();
        presets.setUserFolder (dir.getChildFile ("bar"));
        juce::String error;
        presets.saveFile (presets.userFileFor ("Mine"), "Lead", error);
        presets.loadFactory (0);

        PresetBar bar (presets);
        bar.setBounds (0, 0, 308, 32);
        // The children, in the order the bar adds them: <, >, SAVE, the name.
        auto* prev = dynamic_cast<juce::Button*> (bar.getChildComponent (0));
        auto* next = dynamic_cast<juce::Button*> (bar.getChildComponent (1));
        auto* saveButton = dynamic_cast<juce::Button*> (bar.getChildComponent (2));
        auto* name = dynamic_cast<juce::Button*> (bar.getChildComponent (3));
        check (bar.getNumChildComponents() == 4 && prev != nullptr && name != nullptr && next != nullptr && saveButton != nullptr
                   && prev->getButtonText() == "<" && next->getButtonText() == ">" && saveButton->getButtonText() == "SAVE",
               "the bar has previous, next, SAVE and the name");
        bool inside = true, apart = true;
        for (const auto* c : { prev, name, next, saveButton })
            inside = inside && c != nullptr && bar.getLocalBounds().contains (c->getBounds()) && c->getWidth() >= 30;
        for (const auto* a : { prev, name, next, saveButton })
            for (const auto* b : { prev, name, next, saveButton })
                apart = apart && (a == b || ! a->getBounds().intersects (b->getBounds()));   // inside: none is null
        check (inside && apart, "they fit in the bar's 308 x 32 without overlapping");
        check (bar.getShownName() == "Glass Bell" && bar.getShownCategory() == "Keys", "the bar shows the preset and its category");

        if (next != nullptr)
            next->onClick();
        check (presets.getCurrentProgramIndex() == 1 && bar.getShownName() == "Comb Chime", "> loads the next preset and shows it");
        if (prev != nullptr)
        {
            prev->onClick();
            prev->onClick();
        }
        check (presets.getCurrentName() == "Mine" && bar.getShownCategory() == "Lead", "< from the first factory preset wraps to the user's");

        auto menu = bar.createMenu();
        int submenus = 0, userItems = 0, factoryItems = 0;
        for (juce::PopupMenu::MenuItemIterator it (menu, true); it.next();)
        {
            const auto& item = it.getItem();
            submenus += item.subMenu != nullptr ? 1 : 0;
            factoryItems += item.itemID >= 1 && item.itemID <= PresetManager::numFactoryPresets ? 1 : 0;
            userItems += item.itemID >= 1000 && item.itemID < 3000 ? 1 : 0;
        }
        check (submenus == PresetManager::categories().size() && factoryItems == PresetManager::numFactoryPresets && userItems == 1,
               "the menu has the factory bank in its seven categories and the user's preset");
        bar.menuItemChosen (PresetManager::numFactoryPresets);   // the last factory preset
        check (presets.getCurrentProgramIndex() == PresetManager::numFactoryPresets - 1, "choosing a factory preset in the menu loads it");
        bar.menuItemChosen (1000);
        check (presets.getCurrentName() == "Mine", "choosing a user preset loads it");

        // A session restored by the host reaches the bar through the manager's change message.
        presets.loadFactory (4);
        const auto state = save (p);
        presets.loadFactory (5);
        p.setStateInformation (state.getData(), (int) state.getSize());
        pumpMessages();
        check (bar.getShownName() == "Folded Growl", "the bar follows a session restored by the host");

        juce::Image image (juce::Image::ARGB, 308, 32, true);
        {
            juce::Graphics g (image);
            bar.paintEntireComponent (g, true);
        }
        bool drawn = false;
        for (int y = 0; y < 32 && ! drawn; ++y)
            for (int x = 0; x < 308 && ! drawn; ++x)
                drawn = image.getPixelAt (x, y).getAlpha() > 0;
        check (drawn, "the bar paints");
    }

    //==========================================================================
    // v1.15.0: the preset bar's windows (an X display on Linux, like the editor tests): the menu
    // opened from the name, SAVE's window and the replace question, the warnings, the file chooser.

    namespace   // the windows' helpers, this file's own
    {
    /** The topmost modal window, if it is a `Type`. */
    template <typename Type>
    Type* topModal()
    {
        auto* modal = juce::ModalComponentManager::getInstance();
        return modal->getNumModalComponents() > 0 ? dynamic_cast<Type*> (modal->getModalComponent (0)) : nullptr;
    }

    /** The first child of `root` (at any depth) that is a `Type` and passes `match`. */
    template <typename Type, typename Match>
    Type* findChild (juce::Component& root, Match match)
    {
        for (auto* child : root.getChildren())
        {
            if (auto* typed = dynamic_cast<Type*> (child); typed != nullptr && match (*typed))
                return typed;
            if (auto* found = findChild<Type> (*child, match))
                return found;
        }
        return nullptr;
    }

    /** SAVE clicked, the name and category filled in and `button` pressed; false if no window came up. */
    bool saveThroughWindow (juce::Button& saveButton, const juce::String& name, const juce::String& category,
                            const juce::String& button, juce::String* shownName = nullptr)
    {
        saveButton.triggerClick();
        pumpMessages();
        auto* window = topModal<juce::AlertWindow>();
        if (window == nullptr || window->getName() != "SAVE PRESET")
            return false;
        if (shownName != nullptr)
            *shownName = window->getTextEditorContents ("name");
        if (auto* editor = window->getTextEditor ("name"))
            editor->setText (name);
        if (auto* box = window->getComboBoxComponent ("category"))
            box->setText (category.isNotEmpty() ? category : juce::String ("(none)"), juce::dontSendNotification);
        window->triggerButtonClick (button);
        pumpMessages();
        return true;
    }

    /**
        Answers the next question or warning (an AlertWindow other than SAVE's) by pressing
        `button`, whenever it comes: AlertWindow::showAsync with no callback, as the bar's warnings
        use it, runs a modal loop at once where modal loops are permitted (the test programs), so
        the answer has to come from a timer inside that loop.
    */
    struct AlertAnswer : private juce::Timer
    {
        explicit AlertAnswer (juce::String buttonToPress) : button (std::move (buttonToPress))   { startTimer (10); }
        ~AlertAnswer() override   { stopTimer(); }

        juce::String title;   ///< of the window answered; empty while none has come

    private:
        void timerCallback() override
        {
            if (auto* alert = topModal<juce::AlertWindow>(); alert != nullptr && alert->getName() != "SAVE PRESET")
            {
                title = alert->getName();
                stopTimer();
                alert->triggerButtonClick (button);
            }
        }

        juce::String button;
    };

    juce::String categoryInFile (const juce::File& file)
    {
        const auto xml = juce::parseXML (file);
        return xml != nullptr ? xml->getStringAttribute ("category") : juce::String ("(unreadable)");
    }

    }   // the windows' helpers

    void testPresetBarWindows (const juce::File& dir)
    {
        std::printf ("Preset bar: menu and windows\n");
        if (juce::Desktop::getInstance().getDisplays().getPrimaryDisplay() == nullptr)
        {
            std::printf ("  SKIP  no display (on Linux, run under xvfb-run)\n");
            return;
        }
        NeonSynthProcessor p;
        auto& presets = p.getPresetManager();
        const auto folder = dir.getChildFile ("windows");
        presets.setUserFolder (folder);
        juce::String error;
        presets.saveFile (presets.userFileFor ("Alpha"), "Pad", error);
        presets.saveFile (presets.userFileFor ("Beta"), "", error);
        presets.loadFactory (2);

        PresetBar bar (presets);
        bar.setBounds (0, 0, 272, 32);
        bar.addToDesktop (juce::ComponentPeer::windowIsTemporary);   // a popup menu closes itself while its target is off screen
        bar.setVisible (true);
        auto* saveButton = dynamic_cast<juce::Button*> (bar.getChildComponent (2));
        auto* name = dynamic_cast<juce::Button*> (bar.getChildComponent (3));
        if (saveButton == nullptr || name == nullptr)
        {
            check (false, "the bar's SAVE and name found");
            return;
        }
        check (name->getTooltip() == PresetManager::getFactoryDescription (2), "on a factory preset, the name's hint is its description");

        // No user presets yet, and no folder: the menu says how to add one, and cannot show the folder.
        presets.setUserFolder (dir.getChildFile ("not-made-yet"));
        {
            const auto empty = bar.createMenu();
            bool hint = false, folderOff = false;
            for (juce::PopupMenu::MenuItemIterator it (empty, false); it.next();)
            {
                const auto& item = it.getItem();
                hint = hint || (item.text == "(none yet: SAVE adds one)" && ! item.isEnabled);
                folderOff = folderOff || (item.text == "Show the preset folder" && ! item.isEnabled);
            }
            check (hint && folderOff, "with no user presets the menu says SAVE adds one, and Show the preset folder is off");
        }
        presets.setUserFolder (folder);

        // The name opens the menu; the arrow keys pass the category submenus to the user's presets.
        int submenus = 0;
        const auto barMenu = bar.createMenu();
        for (juce::PopupMenu::MenuItemIterator it (barMenu, false); it.next();)
            submenus += it.getItem().subMenu != nullptr ? 1 : 0;
        const int windowsBefore = juce::Desktop::getInstance().getNumComponents();
        name->grabKeyboardFocus();   // an open menu closes itself while no window of the program has the focus
        pumpMessages();
        name->triggerClick();
        pumpMessages();
        auto* menu = juce::Desktop::getInstance().getNumComponents() > windowsBefore
                         ? juce::Desktop::getInstance().getComponent (juce::Desktop::getInstance().getNumComponents() - 1) : nullptr;
        check (menu != nullptr, "clicking the name opens the preset menu");
        if (menu != nullptr)
        {
            for (int i = 0; i < submenus + 2; ++i)   // the categories, Alpha, Beta
                menu->keyPressed (juce::KeyPress (juce::KeyPress::downKey));
            menu->keyPressed (juce::KeyPress (juce::KeyPress::returnKey));
            pumpMessages();
            check (presets.getCurrentName() == "Beta" && presets.getCurrentProgramIndex() == -1 && bar.getShownName() == "Beta"
                       && bar.getShownCategory().isEmpty(),
                   "choosing the second user preset in it loads it, and the bar shows it with no category");
            check (name->getTooltip() == "Presets: click for the factory bank and your own", "on a user preset the hint is the bar's own");
        }
        name->grabKeyboardFocus();
        pumpMessages();
        name->triggerClick();
        pumpMessages();
        juce::PopupMenu::dismissAllActiveMenus();
        pumpMessages();
        check (presets.getCurrentName() == "Beta", "closing the menu without a choice loads nothing");

        // SAVE: a new name is written at once, with the category chosen.
        juce::String offered;
        check (saveThroughWindow (*saveButton, "  Night Bass ", "Bass", "SAVE", &offered), "SAVE asks for a name and a category");
        const auto nightBass = presets.userFileFor ("Night Bass");
        check (offered == "Beta", "the name offered is the current preset's");
        check (nightBass.existsAsFile() && categoryInFile (nightBass) == "Bass" && bar.getShownName() == "Night Bass"
                   && bar.getShownCategory() == "Bass",
               "SAVE writes the preset (name trimmed) with its category, and the bar shows it");
        const auto savedText = nightBass.loadFileAsString();

        saveThroughWindow (*saveButton, "Cancelled", "Lead", "CANCEL");
        check (! presets.userFileFor ("Cancelled").exists(), "CANCEL writes nothing");
        saveThroughWindow (*saveButton, "   ", "Lead", "SAVE");
        check (presets.getUserPresets().size() == 3, "nor does SAVE with an empty name");

        // An existing name: the bar asks first.
        {
            AlertAnswer answer ("CANCEL");
            saveThroughWindow (*saveButton, "Night Bass", "", "SAVE");
            pumpMessages();
            check (answer.title == "Replace preset?" && nightBass.loadFileAsString() == savedText,
                   "saving over a preset asks first; CANCEL keeps the old file");
        }
        {
            AlertAnswer answer ("REPLACE");
            saveThroughWindow (*saveButton, "Night Bass", "", "SAVE");
            pumpMessages();
            check (answer.title == "Replace preset?" && categoryInFile (nightBass).isEmpty() && bar.getShownCategory().isEmpty(),
                   "REPLACE writes over it, here with no category");
        }

        // Problems are shown, not swallowed: a damaged user preset chosen in the menu, a folder that cannot be written.
        presets.loadFactory (0);
        bar.createMenu();                                    // the menu lists Alpha, Beta, Night Bass
        presets.userFileFor ("Alpha").replaceWithText ("not a preset");
        AlertAnswer damaged ("OK");
        bar.menuItemChosen (1000);
        pumpMessages();
        check (damaged.title == "Preset" && presets.getCurrentProgramIndex() == 0 && bar.getShownName() == PresetManager::getFactoryName (0),
               "a damaged preset chosen in the menu shows a warning and the sound stays");

        const auto blocker = dir.getChildFile ("not-a-folder");
        blocker.replaceWithText ("x");
        presets.setUserFolder (blocker.getChildFile ("Presets"));
        AlertAnswer unwritable ("OK");
        saveThroughWindow (*saveButton, "Nowhere", "", "SAVE");
        pumpMessages();
        check (unwritable.title == "Preset" && ! blocker.getChildFile ("Presets").exists(), "a save that fails shows a warning");
        presets.setUserFolder (folder);

        // A bar closed while it asks whether to replace: answering afterwards writes nothing (and does not crash).
        {
            auto second = std::make_unique<PresetBar> (presets);
            second->setBounds (0, 0, 272, 32);
            auto* secondSave = dynamic_cast<juce::Button*> (second->getChildComponent (2));
            const auto before = nightBass.loadFileAsString();
            bool asked = false;
            if (secondSave != nullptr && saveThroughWindow (*secondSave, "Night Bass", "Lead", "SAVE"))
            {
                pumpMessages();
                juce::Component::SafePointer<juce::AlertWindow> question (topModal<juce::AlertWindow>());
                asked = question != nullptr && question->getName() == "Replace preset?";
                second.reset();
                if (question != nullptr)
                    question->triggerButtonClick ("REPLACE");
                pumpMessages();
            }
            check (asked && nightBass.loadFileAsString() == before, "REPLACE answered after its bar has gone writes nothing");
        }
        check (topModal<juce::Component>() == nullptr, "no window is left open");

        // Load a preset file... (JUCE's own file chooser; a native one, Windows, macOS or zenity, cannot be driven here).
        if (juce::FileChooser::isPlatformDialogAvailable())
        {
            std::printf ("  SKIP  the file chooser is the system's\n");
            return;
        }
        const auto elsewhere = dir.getChildFile ("elsewhere").getChildFile (juce::String ("Outside") + PresetManager::fileExtension);
        elsewhere.getParentDirectory().createDirectory();
        presets.saveFile (elsewhere, "Keys", error);
        presets.loadFactory (0);
        const auto choose = [&] (const juce::File& file, const juce::String& button)
        {
            bar.menuItemChosen (9001);
            pumpMessages();
            auto* box = topModal<juce::FileChooserDialogBox>();
            if (box == nullptr)
                return false;
            if (auto* browser = findChild<juce::FileBrowserComponent> (*box, [] (auto&) { return true; }))
                browser->setFileName (file.getFullPathName());
            if (auto* b = findChild<juce::Button> (*box, [&button] (juce::Button& c) { return c.getButtonText() == button; }))
                b->triggerClick();
            pumpMessages();
            return true;
        };
        check (choose (elsewhere, "Cancel") && presets.getCurrentProgramIndex() == 0, "Load a preset file... opens a chooser; Cancel loads nothing");
        check (choose (elsewhere, "Open") && presets.getCurrentName() == "Outside" && bar.getShownCategory() == "Keys",
               "Open loads the file chosen, from outside the preset folder");
        elsewhere.replaceWithText ("<NeonSynth broken");
        AlertAnswer brokenFile ("OK");
        choose (elsewhere, "Open");
        pumpMessages();
        check (brokenFile.title == "Preset" && presets.getCurrentName() == "Outside", "a damaged file chosen there shows a warning");
        check (topModal<juce::Component>() == nullptr, "and no window is left open");
    }
}
