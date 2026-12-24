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
#include "gui/CrtLookAndFeel.h"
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

        PresetBar bar (presets, dir.getChildFile ("bar favourites"));   // never the real Documents/NeonSynth
        bar.setBounds (0, 0, 308, 32);
        // The children, in the order the bar adds them: <, >, SAVE, the name, the heart (v1.17.2).
        auto* prev = dynamic_cast<juce::Button*> (bar.getChildComponent (0));
        auto* next = dynamic_cast<juce::Button*> (bar.getChildComponent (1));
        auto* saveButton = dynamic_cast<juce::Button*> (bar.getChildComponent (2));
        auto* name = dynamic_cast<juce::Button*> (bar.getChildComponent (3));
        auto* heart = dynamic_cast<juce::Button*> (bar.getChildComponent (4));
        check (bar.getNumChildComponents() == 5 && prev != nullptr && name != nullptr && next != nullptr && saveButton != nullptr
                   && heart != nullptr && prev->getButtonText() == "<" && next->getButtonText() == ">" && saveButton->getButtonText() == "SAVE"
                   && heart->getName() == "favourite" && heart->getComponentID().isEmpty(),
               "the bar has previous, next, SAVE, the name and the heart (with no component ID)");
        bool inside = true, apart = true;
        for (const auto* c : { prev, name, next, saveButton })
            inside = inside && c != nullptr && bar.getLocalBounds().contains (c->getBounds()) && c->getWidth() >= 30;
        inside = inside && heart != nullptr && bar.getLocalBounds().contains (heart->getBounds()) && heart->getWidth() >= 22;
        for (const auto* a : { prev, heart, name, next, saveButton })
            for (const auto* b : { prev, heart, name, next, saveButton })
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
    // v1.17.2: the heart, the FAVOURITES part of the menu, "Favourites only" and stepping through
    // the favourites (state/Favourites.h has the file's own tests, FavouritesTests.cpp).

    namespace
    {
    /** The menu's top level as "text" (headers "#TEXT", separators "-", a ticked item "> text",
        an item with the heart "text <3"). */
    juce::StringArray topLevel (const juce::PopupMenu& menu)
    {
        juce::StringArray rows;
        for (juce::PopupMenu::MenuItemIterator it (menu, false); it.next();)
        {
            const auto& item = it.getItem();
            rows.add (item.isSeparator ? juce::String ("-")
                      : item.isSectionHeader ? "#" + item.text
                      : (item.isTicked ? "> " : "") + item.text + (item.image != nullptr ? " <3" : ""));
        }
        return rows;
    }

    /** How many factory and user items the menu lists below FAVOURITES (its submenus included). */
    std::pair<int, int> listed (const juce::PopupMenu& menu)
    {
        int factory = 0, user = 0;
        bool below = false;
        for (juce::PopupMenu::MenuItemIterator it (menu, true); it.next();)
        {
            const auto& item = it.getItem();
            below = below || (item.isSectionHeader && item.text == "FACTORY");
            factory += below && item.itemID >= 1 && item.itemID <= PresetManager::numFactoryPresets ? 1 : 0;
            user += below && item.itemID >= 1000 && item.itemID < 3000 ? 1 : 0;
        }
        return { factory, user };
    }

    /** Pixels of `image` close to magenta. */
    int magentaPixels (const juce::Image& image)
    {
        int n = 0;
        for (int y = 0; y < image.getHeight(); ++y)
            for (int x = 0; x < image.getWidth(); ++x)
                if (const auto c = image.getPixelAt (x, y); c.getRed() > 200 && c.getGreen() < 120 && c.getBlue() > 170)
                    ++n;
        return n;
    }
    }

    void testPresetBarFavourites (const juce::File& dir)
    {
        std::printf ("Preset bar: favourites\n");
        NeonSynthProcessor p;
        auto& presets = p.getPresetManager();
        presets.setUserFolder (dir.getChildFile ("fav"));
        juce::String error;
        presets.saveFile (presets.userFileFor ("Glass Bell"), "", error);   // a user preset named as factory preset 0
        presets.saveFile (presets.userFileFor ("Mine"), "Lead", error);
        const auto favouritesFolder = dir.getChildFile ("fav favourites");
        const auto file = favouritesFolder.getChildFile ("Favourites.txt");
        presets.loadFactory (0);

        PresetBar bar (presets, favouritesFolder);
        bar.setBounds (0, 0, 242, 32);
        auto* prev = dynamic_cast<juce::Button*> (bar.getChildComponent (0));
        auto* next = dynamic_cast<juce::Button*> (bar.getChildComponent (1));
        auto* heart = dynamic_cast<juce::Button*> (bar.getChildComponent (4));
        if (prev == nullptr || next == nullptr || heart == nullptr)
        {
            check (false, "the bar's <, > and heart found");
            return;
        }
        check (heart->getBounds() == juce::Rectangle<int> (34, 0, 22, 32) && bar.getChildComponent (3)->getBounds() == juce::Rectangle<int> (60, 0, 94, 32),
               "in the header's 242 x 32: the heart at (34, 0, 22, 32), the name at (60, 0, 94, 32)");
        check (heart->isEnabled() && ! heart->getToggleState() && heart->getTooltip().startsWith ("Favourite: mark this preset")
                   && heart->getTitle() == "Favourite" && heart->isToggleable() && ! file.exists(),
               "a factory preset: the heart is on offer, its hint says what a click does, nothing written yet");

        heart->triggerClick();
        pumpMessages();
        check (heart->getToggleState() && heart->getTooltip().startsWith ("A favourite: click to take it out") && file.loadFileAsString() == "factory:Glass Bell\n",
               "a click marks it: the heart fills, the file gets factory:<name>");
        juce::Image image (juce::Image::ARGB, 22, 32, true);
        {
            juce::Graphics g (image);
            heart->paintEntireComponent (g, true);
        }
        check (magentaPixels (image) > 60, "a favourite's heart is filled magenta");

        bar.createMenu();             // the menu's list of user presets: Glass Bell, Mine
        bar.menuItemChosen (1000);    // the user's "Glass Bell"
        check (presets.getCurrentFile() == presets.userFileFor ("Glass Bell") && heart->isEnabled() && ! heart->getToggleState(),
               "the user preset of the same name has a heart of its own");
        heart->triggerClick();
        pumpMessages();
        check (file.loadFileAsString() == "factory:Glass Bell\nuser:Glass Bell\n" && heart->getToggleState(), "... marked as user:<file name>");
        heart->triggerClick();
        pumpMessages();
        check (file.loadFileAsString() == "factory:Glass Bell\n" && ! heart->getToggleState(), "a second click takes it out again");

        // A second bar (another instance) on the same file follows it.
        {
            NeonSynthProcessor other;
            other.getPresetManager().setUserFolder (dir.getChildFile ("fav"));
            other.getPresetManager().loadFactory (0);
            PresetBar second (other.getPresetManager(), favouritesFolder);
            auto* secondHeart = dynamic_cast<juce::Button*> (second.getChildComponent (4));
            check (secondHeart != nullptr && secondHeart->getToggleState(), "another instance shows the same favourite");
            presets.loadFactory (0);
            heart->triggerClick();   // unmarked here...
            pumpMessages();
            other.getPresetManager().loadFactory (0);   // ...and seen there the next time it looks
            pumpMessages();
            check (secondHeart != nullptr && ! secondHeart->getToggleState(), "... and its change");
        }

        // No name (a fresh session), or a file from outside the preset folder: no heart.
        {
            NeonSynthProcessor fresh;
            PresetBar freshBar (fresh.getPresetManager(), favouritesFolder);
            auto* freshHeart = dynamic_cast<juce::Button*> (freshBar.getChildComponent (4));
            check (freshHeart != nullptr && ! freshHeart->isEnabled() && freshHeart->getTooltip().startsWith ("Save the sound with SAVE"),
                   "a fresh session (DEFAULT): the heart is off, its hint says to SAVE first");
            const auto outside = dir.getChildFile ("fav outside").getChildFile (juce::String ("Outside") + PresetManager::fileExtension);
            outside.getParentDirectory().createDirectory();
            fresh.getPresetManager().saveFile (outside, "", error);
            pumpMessages();
            check (freshHeart != nullptr && ! freshHeart->isEnabled() && freshBar.currentKey().isEmpty(),
                   "a preset file from outside the preset folder: the heart is off");
        }

        // The menu: FAVOURITES first (factory in bank order, then the user's), the switch, then the bank.
        const auto users = presets.getUserPresets();
        const int mine = users.indexOf (presets.userFileFor ("Mine"));
        const auto click = [heart] { heart->triggerClick(); pumpMessages(); };   // a click comes as a message
        presets.loadFactory (5);
        click();
        presets.loadFile (users[mine], error);
        click();
        presets.loadFactory (0);
        click();
        presets.loadFactory (5);
        pumpMessages();
        const auto names = [] (int i) { return PresetManager::getFactoryName (i); };
        auto rows = topLevel (bar.createMenu());
        check (rows.size() > 6 && rows[0] == "#FAVOURITES" && rows[1] == names (0) + " <3" && rows[2] == "> " + names (5) + " <3"
                   && rows[3] == "Mine <3" && rows[4] == "[ ] Favourites only" && rows[5] == "-" && rows[6] == "#FACTORY",
               "the menu: FAVOURITES, the favourites in bank order then the user's with hearts and the current one ticked, the switch, FACTORY"
                   + (rows.size() > 6 ? juce::String() : " (" + rows.joinIntoString (" | ") + ")"));
        check (rows.contains ("Mine <3") && rows.contains ("Glass Bell") && rows.indexOf ("Glass Bell") > rows.indexOf ("#USER"),
               "USER keeps every user preset, the favourite with its heart");
        int hearts = 0;
        const auto full = bar.createMenu();
        for (juce::PopupMenu::MenuItemIterator it (full, true); it.next();)
            hearts += it.getItem().image != nullptr ? 1 : 0;
        check (hearts == 6, "each favourite has its heart in FAVOURITES and where the bank lists it");
        check (listed (bar.createMenu()) == std::pair { PresetManager::numFactoryPresets, 2 }, "with the switch off nothing is hidden");
        check (prev->getTooltip() == "Previous preset" && next->getTooltip() == "Next preset", "< and > step through every preset");
        next->onClick();
        check (presets.getCurrentProgramIndex() == 6, "... as before");

        // Favourites only.
        bar.menuItemChosen (PresetBar::favouritesOnlyItem);
        rows = topLevel (bar.createMenu());
        check (file.loadFileAsString().contains ("setting:favourites-only\n") && rows.contains ("[x] Favourites only"),
               "choosing Favourites only turns it on, in the file, and the menu shows [x]");
        check (listed (bar.createMenu()) == std::pair { 2, 1 }, "on: the bank lists only the favourites");
        check (prev->getTooltip() == "Previous favourite" && next->getTooltip() == "Next favourite", "< and > say they step through the favourites");
        presets.loadFactory (5);
        next->onClick();
        check (presets.getCurrentName() == "Mine", "> from a favourite goes to the next (factory, then the user's)");
        next->onClick();
        check (presets.getCurrentProgramIndex() == 0, "... and wraps to the first");
        prev->onClick();
        check (presets.getCurrentName() == "Mine", "< wraps back");
        presets.loadFactory (3);
        next->onClick();
        check (presets.getCurrentProgramIndex() == 5, "from a preset that is not a favourite, > goes to the next favourite after it");
        presets.loadFactory (3);
        prev->onClick();
        check (presets.getCurrentProgramIndex() == 0, "... and < to the one before it");

        // Favourites only with no favourites: nothing hidden, < and > step through everything.
        file.replaceWithText ("setting:favourites-only\nuser:A file renamed since\n");
        rows = topLevel (bar.createMenu());
        check (rows.size() > 3 && rows[1] == "(none yet: all presets show)" && rows[2] == "[x] Favourites only",
               "on with no favourites: the menu says all presets show");
        check (listed (bar.createMenu()) == std::pair { PresetManager::numFactoryPresets, 2 }, "... and hides nothing");
        presets.loadFactory (3);
        next->onClick();
        check (presets.getCurrentProgramIndex() == 4 && next->getTooltip() == "Next preset", "... and > goes to the next preset");
        bar.menuItemChosen (PresetBar::favouritesOnlyItem);
        check (file.loadFileAsString() == "user:A file renamed since\n", "turning it off keeps the unknown line");
        rows = topLevel (bar.createMenu());
        check (rows[1] == "(none yet: click the heart in the bar)", "off with no favourites: the menu says how to add one");

        // A damaged file: no favourites, no crash.
        juce::MemoryBlock junk;
        for (int i = 0; i < 2000; ++i)
            junk.append ("\0\xff\x01", 3);
        file.replaceWithData (junk.getData(), junk.getSize());
        presets.loadFactory (0);
        check (! heart->getToggleState() && heart->isEnabled() && topLevel (bar.createMenu())[1].startsWith ("(none yet"),
               "a damaged favourites file: no favourites, the bar still works");

        // The menu's heart: CrtLookAndFeel draws the item's path at the row's right, keeping the prompt.
        CrtLookAndFeel look;
        juce::Image row (juce::Image::ARGB, 200, 22, true);
        {
            juce::Graphics g (row);
            juce::DrawablePath mark;
            mark.setPath (PresetBar::heartPath());
            mark.setFill (neon::magenta);
            look.drawPopupMenuItem (g, { 0, 0, 200, 22 }, false, true, false, true, false, "Gale", " ", &mark, nullptr);
        }
        check (magentaPixels (row.getClippedImage ({ 179, 0, 21, 22 })) > 20 && magentaPixels (row.getClippedImage ({ 0, 0, 170, 22 })) == 0,
               "the menu's heart is drawn magenta at the row's right, and nowhere else");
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

    /** v1.18.3: every control of SAVE PRESET has a mouse-over hint, and the window can show it: it is a
        desktop window of its own, which TooltipTests' scan of the editor does not reach. */
    void checkSaveWindowHints (juce::AlertWindow& window)
    {
        int controls = 0;
        juce::StringArray missing;
        for (auto* child : window.getChildren())
            if (dynamic_cast<juce::Button*> (child) != nullptr || dynamic_cast<juce::ComboBox*> (child) != nullptr
                || dynamic_cast<juce::TextEditor*> (child) != nullptr)
                if (child->isVisible())
                {
                    ++controls;
                    if (auto* tip = dynamic_cast<juce::TooltipClient*> (child); tip == nullptr || tip->getTooltip().isEmpty())
                        missing.add (child->getName());
                }
        check (controls == 4 && missing.isEmpty(), "SAVE PRESET's name, category, SAVE and CANCEL have mouse-over hints"
                                                       + (missing.isEmpty() ? juce::String() : " (missing: " + missing.joinIntoString (", ") + ")"));
        juce::TooltipWindow* tips = nullptr;
        for (auto* child : window.getChildren())
            if (auto* t = dynamic_cast<juce::TooltipWindow*> (child))
                tips = t;
        check (tips != nullptr, "SAVE PRESET shows its own hints");
        if (tips != nullptr)
        {
            tips->displayTip (window.getScreenBounds().getCentre(), "Save the preset (Return). It asks before replacing one of the same name");
            check (window.getLocalBounds().contains (tips->getBounds()), "a long hint fits inside SAVE PRESET");
        }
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
        checkSaveWindowHints (*window);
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

        PresetBar bar (presets, dir.getChildFile ("windows favourites"));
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
        check (name->getTooltip() == PresetManager::getFactoryName (2) + " (" + PresetManager::getFactoryCategory (2) + "): "
                                         + PresetManager::getFactoryDescription (2),
               "on a factory preset, the name's hint is its name, category and description");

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
        // Taken as soon as it opens: on a CI machine no window may have the focus, and it then closes after 50 ms.
        juce::Component* menu = nullptr;
        for (int turn = 0; turn < 1000 && menu == nullptr; ++turn)
        {
            juce::MessageManager::getInstance()->runDispatchLoopUntil (1);
            if (juce::Desktop::getInstance().getNumComponents() > windowsBefore)
                menu = juce::Component::getCurrentlyModalComponent();   // the menu, not its shadow window (JUCE 9.0.6+, Windows)
        }
        check (menu != nullptr, "clicking the name opens the preset menu");
        if (menu != nullptr)
        {
            for (int i = 0; i < submenus + 3; ++i)   // [ ] Favourites only, the categories, Alpha, Beta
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

        // Escape at the replace question cancels it, as CANCEL does (JUCE 9.0.6+ binds Escape to the cancel role).
        {
            const auto before = nightBass.loadFileAsString();
            bool closed = false;
            if (saveThroughWindow (*saveButton, "Night Bass", "Lead", "SAVE"))
            {
                pumpMessages();
                juce::Component::SafePointer<juce::AlertWindow> question (topModal<juce::AlertWindow>());
                if (question != nullptr && question->getName() == "Replace preset?")
                {
                    static_cast<juce::Component&> (*question).keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));   // protected in AlertWindow
                    pumpMessages();
                    closed = question == nullptr || ! question->isCurrentlyModal();
                }
            }
            check (closed && nightBass.loadFileAsString() == before, "Escape at the replace question closes it and writes nothing");
        }

        // A bar closed while it asks whether to replace: answering afterwards writes nothing (and does not crash).
        {
            auto second = std::make_unique<PresetBar> (presets, dir.getChildFile ("windows favourites"));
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
