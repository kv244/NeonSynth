// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/Lattice.h"
#include "gui/NeonStyle.h"
#include <NeonImages.h>
#include <array>

namespace
{
    constexpr int numCells = 5;
    using Cells = std::array<juce::MemoryBlock, numCells>;

    /** Lattice.dat's cells: each is a 32-bit length and its bytes, all under one xorshift stream. */
    Cells unfold (const void* source, int size)
    {
        juce::MemoryBlock block (source, (size_t) size);
        juce::uint32 x = 0x4e53594e;
        for (auto& c : block)
        {
            x ^= x << 13;
            x ^= x >> 17;
            x ^= x << 5;
            c = (char) ((juce::uint8) c ^ (juce::uint8) (x >> 24));
        }

        Cells cells;
        juce::MemoryInputStream in (block, false);
        for (auto& cell : cells)
        {
            const int length = in.readInt();
            if (length <= 0 || length > in.getNumBytesRemaining())
                break;
            in.readIntoMemoryBlock (cell, length);
        }
        return cells;
    }

    bool isNode (const juce::KeyPress& key) noexcept
    {
        return key.getModifiers() == juce::ModifierKeys::commandModifier && ((key.getKeyCode() | 0x20) ^ 0x2b) == 0x59;
    }

    // The design rects.
    constexpr int faceWidth = 1000, minFaceHeight = 640;
    const juce::Rectangle<int> cellA { 28, 28, 290, 386 }, cellB { 28, 434, 290, 114 }, cellC { 28, 556, 290, 56 };
    const juce::Rectangle<int> cellD { 350, 22, 622, 40 }, cellE { 350, 78, 622, 540 };

    class Face : public juce::Component
    {
    public:
        explicit Face (const Cells& cells)
            : first (juce::ImageFileFormat::loadFrom (cells[3].getData(), cells[3].getSize())),
              second (juce::ImageFileFormat::loadFrom (cells[4].getData(), cells[4].getSize())),
              lines (juce::StringArray::fromLines (cells[2].toString()))
        {
            setTitle (cells[0].toString());
            setDescription (cells[1].toString());   // read out by a screen reader
            setWantsKeyboardFocus (true);
            setOpaque (true);

            juce::AttributedString body;
            body.append (getDescription(), neon::font (14.0f), neon::text);
            body.setLineSpacing (2.0f);
            body.setWordWrap (juce::AttributedString::byWord);
            layout.createLayout (body, (float) cellE.getWidth());
            setSize (faceWidth, juce::jmax (minFaceHeight, cellE.getY() + juce::roundToInt (layout.getHeight()) + 24));
        }

        std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override
        {
            return std::make_unique<juce::AccessibilityHandler> (*this, juce::AccessibilityRole::staticText);
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (neon::background);
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.drawImage (first, cellA.toFloat(), juce::RectanglePlacement::centred);
            g.setColour (neon::cyan.withAlpha (0.55f));
            g.drawRect (cellA.expanded (1), 1);
            g.drawImage (second, cellB.toFloat(), juce::RectanglePlacement::centred);

            g.setColour (neon::text);
            g.setFont (neon::font (14.0f, true));
            g.drawText (lines[0], cellC.withHeight (22), juce::Justification::centredLeft, false);
            g.setColour (neon::muted);
            g.setFont (neon::font (12.0f));
            g.drawFittedText (lines[1], cellC.withTrimmedTop (22), juce::Justification::topLeft, 2, 1.0f);

            neon::crt::drawGlowText (g, getTitle(), cellD.toFloat(), neon::crt::phosphor, neon::crt::displayFont (34.0f),
                                     juce::Justification::centredLeft);
            g.setColour (neon::cyan.withAlpha (0.35f));
            g.fillRect (cellD.getX(), cellD.getBottom() + 2, cellD.getWidth(), 1);
            layout.draw (g, cellE.toFloat());
        }

    private:
        juce::Image first, second;
        juce::StringArray lines;
        juce::TextLayout layout;
    };
}

class Lattice::Frame : public juce::DocumentWindow
{
public:
    Frame (const Cells& cells, juce::Component& centre)
        : DocumentWindow (cells[0].toString(), neon::background, DocumentWindow::closeButton), origin (centre)
    {
        setContentOwned (new Face (cells), true);
        setResizable (false, false);
        centreAroundComponent (&centre, getWidth(), getHeight());
    }

    void open()
    {
        setVisible (true);
        toFront (true);
        getContentComponent()->grabKeyboardFocus();
    }

    /** Hides it and hands the keyboard back, so the step keys and shortcuts work without a click. */
    void close()
    {
        setVisible (false);
        if (auto* parent = origin.getTopLevelComponent())
            parent->toFront (true);
        if (origin.isShowing())
            origin.grabKeyboardFocus();
    }

    void closeButtonPressed() override   { close(); }

    bool keyPressed (const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::escapeKey || isNode (key))
        {
            close();
            return true;
        }
        return DocumentWindow::keyPressed (key);
    }

private:
    juce::Component& origin;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Frame)
};

Lattice::Lattice (juce::Component& centre) : origin (centre) {}
Lattice::~Lattice() = default;

bool Lattice::take (const juce::KeyPress& key)
{
    if (! isNode (key))
        return false;
    if (frame == nullptr)
        frame = std::make_unique<Frame> (unfold (NeonImages::Lattice_dat, NeonImages::Lattice_datSize), origin);
    if (frame->isVisible())
        frame->close();
    else
        frame->open();
    return true;
}

juce::Component* Lattice::getWindow() const noexcept   { return frame.get(); }
