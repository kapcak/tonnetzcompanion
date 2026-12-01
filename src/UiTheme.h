#pragma once

#include <juce_graphics/juce_graphics.h>

#include "BinaryData.h"

// A2 (Neural DSP × Material) design tokens. Single source of truth for the
// visual redesign — see docs/design-tokens.md.
namespace tonnetz::theme
{
    //==============================================================================
    // Colour tokens
    inline const juce::Colour bg            { 0xff0e0f11 };
    inline const juce::Colour panel         { 0xff131417 };
    inline const juce::Colour surface       { 0xff1a1c20 };
    inline const juce::Colour hover         { 0xff22242a };
    inline const juce::Colour hairline      { 0xff212327 };
    inline const juce::Colour border        { 0xff2a2c31 };
    inline const juce::Colour text          { 0xffe9eaee };
    inline const juce::Colour nodeText      { 0xffc9ccd4 };
    inline const juce::Colour muted         { 0xff787d88 };
    inline const juce::Colour faint         { 0xff565b65 };
    inline const juce::Colour accent        { 0xff7d8bff };

    inline const juce::Colour majorFill     { 0x1f7d8bff };
    inline const juce::Colour majorStroke   { 0xff333a5e };
    inline const juce::Colour minorFill     { 0x06ffffff };
    inline const juce::Colour minorStroke   { 0xff24262c };

    inline const juce::Colour hoverMajorFill    { 0x3a7d8bff };
    inline const juce::Colour hoverMinorFill    { 0x14ffffff };

    inline const juce::Colour curMajorFill      { 0x667d8bff };
    inline const juce::Colour curMajorStroke    { 0xff8b98ff };
    inline const juce::Colour curMinorFill      { 0x427d8bff };
    inline const juce::Colour curMinorStroke    { 0xff6d79e0 };

    inline const juce::Colour neighborStroke { 0xff8b98ff };
    inline const juce::Colour selectedStroke { 0xffffffff };
    inline const juce::Colour nodeFill       { 0xff16171b };
    inline const juce::Colour nodeStroke     { 0xff2b2e34 };

    // Progression trail: low-alpha fills under the current-chord highlight.
    inline const juce::Colour trailMidi      { 0xff7d8bff };
    inline constexpr float trailFillAlpha    = 0.12f;
    inline constexpr float trailStrokeAlpha  = 0.55f;
    inline constexpr float trailStrokeWidth  = 1.2f;
    inline constexpr float trailArrowHead    = 8.0f;
    inline constexpr float trailArrowShaft   = 14.0f;
    inline constexpr float trailArrowStroke  = 1.8f;
    inline constexpr float jumpDashOn        = 4.0f;
    inline constexpr float jumpDashOff       = 4.0f;
    inline constexpr float jumpDashAlpha     = 0.7f;

    // Transport playhead: accent ring over the trail fill.
    inline const juce::Colour playheadStroke { 0xff7d8bff };
    inline const juce::Colour playheadFill   { 0x267d8bff };

    // White 5.5% state layer (Material hover overlay).
    inline const juce::Colour stateLayer     { 0x0effffff };

    //==============================================================================
    // Layout tokens
    inline constexpr float titleBarHeight = 44.0f;
    inline constexpr int   sidePadding    = 26;
    inline constexpr int   statusPadTop   = 22;
    inline constexpr int   statusPadBottom = 6;
    inline constexpr int   statusGap      = 56;
    inline constexpr int   controlsPadTop = 20;
    inline constexpr int   controlsPadBottom = 24;
    inline constexpr int   groupPadX      = 26;
    inline constexpr int   rowGap         = 14;
    inline constexpr int   labelGap       = 9;
    inline constexpr int   controlHeight  = 46;
    inline constexpr int   presetComboWidth = 230;
    inline constexpr int   minComboWidth  = 128;
    inline constexpr int   dragHandleWidth = 136;
    inline constexpr int   saveButtonWidth = 110;
    inline constexpr int   transportButtonWidth = 104;
    inline constexpr float microHeight    = 9.0f;
    inline constexpr float valueHeight    = 16.0f;
    inline constexpr float trackingMicro  = 1.8f;
    inline constexpr float trackingValue  = 0.6f;
    inline constexpr float trackingWordmark = 3.5f;

    // Progression history rows (below the status block).
    inline constexpr int   progRowHeight   = 44;
    inline constexpr int   progPadTop      = 10;
    inline constexpr int   progPadBottom   = 6;
    inline constexpr int   progLabelWidth  = 76;
    inline constexpr int   progFieldHeight = 36;
    inline constexpr int   progButtonWidth = 64;
    inline constexpr int   progGap         = 8;

    //==============================================================================
    enum class Weight { Regular, Medium, SemiBold, Bold };

    inline juce::Typeface::Ptr typefaceFor (Weight weight)
    {
        static const juce::Typeface::Ptr typefaces[]
        {
            juce::Typeface::createSystemTypefaceFor (BinaryData::ChakraPetchRegular_ttf,
                                                     BinaryData::ChakraPetchRegular_ttfSize),
            juce::Typeface::createSystemTypefaceFor (BinaryData::ChakraPetchMedium_ttf,
                                                     BinaryData::ChakraPetchMedium_ttfSize),
            juce::Typeface::createSystemTypefaceFor (BinaryData::ChakraPetchSemiBold_ttf,
                                                     BinaryData::ChakraPetchSemiBold_ttfSize),
            juce::Typeface::createSystemTypefaceFor (BinaryData::ChakraPetchBold_ttf,
                                                     BinaryData::ChakraPetchBold_ttfSize)
        };

        return typefaces[static_cast<int> (weight)];
    }

    // Returns a Chakra Petch font, silently falling back to the default JUCE font.
    inline juce::Font fontFor (Weight weight, float height)
    {
        const auto typeface = typefaceFor (weight);

        if (typeface == nullptr)
            return juce::Font (juce::FontOptions (height));

        return juce::Font (juce::FontOptions (typeface).withHeight (height));
    }

    //==============================================================================
    // Letter-spacing helpers (JUCE: GlyphArrangement + extraKerningFactor).
    inline juce::GlyphArrangement layoutTracked (const juce::String& glyphText,
                                                 const juce::Font& font,
                                                 float trackingPx,
                                                 juce::Rectangle<float> area,
                                                 juce::Justification justification)
    {
        juce::GlyphArrangement glyphs;

        if (glyphText.isEmpty() || font.getHeight() <= 0.0f)
            return glyphs;

        const auto tracked = font.withExtraKerningFactor (trackingPx / font.getHeight());
        glyphs.addLineOfText (tracked, glyphText, 0.0f, 0.0f);

        const auto bounds = glyphs.getBoundingBox (0, glyphs.getNumGlyphs(), true);

        float dx = area.getX();
        float dy = area.getY();

        if (justification.testFlags (juce::Justification::horizontallyCentred))
            dx += (area.getWidth() - bounds.getWidth()) * 0.5f;
        else if (justification.testFlags (juce::Justification::right))
            dx += area.getWidth() - bounds.getWidth();

        if (justification.testFlags (juce::Justification::verticallyCentred))
            dy += (area.getHeight() - bounds.getHeight()) * 0.5f;

        glyphs.moveRangeOfGlyphs (0, glyphs.getNumGlyphs(), dx - bounds.getX(), dy - bounds.getY());
        return glyphs;
    }

    inline float trackedWidth (const juce::String& glyphText, const juce::Font& font, float trackingPx)
    {
        if (glyphText.isEmpty() || font.getHeight() <= 0.0f)
            return 0.0f;

        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (font.withExtraKerningFactor (trackingPx / font.getHeight()), glyphText, 0.0f, 0.0f);
        return glyphs.getBoundingBox (0, glyphs.getNumGlyphs(), true).getWidth();
    }

    inline void drawTracked (juce::Graphics& g, const juce::String& glyphText,
                             const juce::Font& font, juce::Colour colour, float trackingPx,
                             juce::Rectangle<float> area,
                             juce::Justification justification = juce::Justification::centredLeft)
    {
        auto glyphs = layoutTracked (glyphText, font, trackingPx, area, justification);

        if (glyphs.getNumGlyphs() == 0)
            return;

        g.setColour (colour);
        glyphs.draw (g);
    }

    // Draws text with a soft dark stroke behind it (P/L/R halo).
    inline void drawTrackedWithHalo (juce::Graphics& g, const juce::String& glyphText,
                                     const juce::Font& font, juce::Colour colour,
                                     juce::Colour haloColour, float trackingPx,
                                     juce::Rectangle<float> area)
    {
        auto glyphs = layoutTracked (glyphText, font, trackingPx, area, juce::Justification::centred);

        if (glyphs.getNumGlyphs() == 0)
            return;

        juce::Path path;
        glyphs.createPath (path);

        g.setColour (haloColour);
        g.strokePath (path, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

        g.setColour (colour);
        glyphs.draw (g);
    }
}
