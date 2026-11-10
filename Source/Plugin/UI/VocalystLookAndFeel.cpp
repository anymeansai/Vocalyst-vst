#include "VocalystLookAndFeel.h"
#include <BinaryData.h>
#include <atomic>

namespace vocalyst::ui
{

//==============================================================================
namespace fonts
{
    static juce::Typeface::Ptr load (const void* data, size_t size) { return juce::Typeface::createSystemTypefaceFor (data, size); }
    juce::Typeface::Ptr regular()  { static juce::Typeface::Ptr t = load (BinaryData::InterRegular_ttf,  (size_t) BinaryData::InterRegular_ttfSize);  return t; }
    juce::Typeface::Ptr medium()   { static juce::Typeface::Ptr t = load (BinaryData::InterMedium_ttf,   (size_t) BinaryData::InterMedium_ttfSize);   return t; }
    juce::Typeface::Ptr semibold() { static juce::Typeface::Ptr t = load (BinaryData::InterSemiBold_ttf, (size_t) BinaryData::InterSemiBold_ttfSize); return t; }
    juce::Typeface::Ptr bold()     { static juce::Typeface::Ptr t = load (BinaryData::InterBold_ttf,     (size_t) BinaryData::InterBold_ttfSize);     return t; }
}

//==============================================================================
static Theme makeMetal()
{
    Theme t; t.id = ThemeId::BrushedMetal; t.name = "Brushed Metal"; t.metal = true; t.light = true;
    t.cardRadius = 8.f; t.pillRadius = 6.f; t.tileRadius = 7.f;
    t.bg = juce::Colour (0xffb8bcc1); t.header = juce::Colour (0xffd3d6da); t.surface = juce::Colour (0xffcbcfd3); t.surface2 = juce::Colour (0xffe6e8eb);
    t.tile = juce::Colour (0xffe2e4e7); t.border = juce::Colour (0x5a000000); t.text = juce::Colour (0xff1b1e22); t.dim = juce::Colour (0xff4a4f56);
    t.accent = juce::Colour (0xff1f2327); t.onAccent = juce::Colour (0xffffb45c); t.accentSoft = juce::Colour (0x14000000); t.accentLine = juce::Colour (0x59000000);
    t.accent2 = juce::Colour (0xffff9f1a);
    t.on = juce::Colour (0xffffb000); t.arc = juce::Colour (0xffff9f1a); t.track = juce::Colour (0xff5d6268);
    t.cap1 = juce::Colour (0xff5a5e63); t.cap2 = juce::Colour (0xff121416); t.pointer = juce::Colours::white;
    t.meterLo = juce::Colour (0xff39c26b); t.meterMid = juce::Colour (0xffffd23f); t.meterHi = juce::Colour (0xffff4d4d);
    t.danger = juce::Colour (0xffc9302c); t.ok = juce::Colour (0xff2fa866);
    t.cClean = juce::Colour (0xff2f6fd6); t.cTone = juce::Colour (0xff2ca58d); t.cDyn = juce::Colour (0xffe07b22); t.cColor = juce::Colour (0xffc9302c);
    t.cMod = juce::Colour (0xff7b5fd6); t.cSpace = juce::Colour (0xff2f8fd6);
    return t;
}

static Theme makeWhite()
{
    Theme t; t.id = ThemeId::White; t.name = "White"; t.light = true;
    t.cardRadius = 18.f; t.pillRadius = 999.f; t.tileRadius = 14.f;
    t.bg = juce::Colour (0xfff4f4f6); t.header = juce::Colours::white; t.surface = juce::Colours::white; t.surface2 = juce::Colour (0xfff3f3f6);
    t.tile = juce::Colours::white; t.border = juce::Colour (0xffe6e6ec); t.text = juce::Colour (0xff121214); t.dim = juce::Colour (0xff7a7a86);
    t.accent = juce::Colour (0xff121214); t.onAccent = juce::Colours::white; t.accentSoft = juce::Colour (0xfff0efff); t.accentLine = juce::Colour (0xffd6d3ff);
    t.accent2 = juce::Colour (0xff5b5bd6);
    t.on = juce::Colour (0xff30c48d); t.arc = juce::Colour (0xff5b5bd6); t.track = juce::Colour (0xffe6e6ec);
    t.cap1 = juce::Colours::white; t.cap2 = juce::Colour (0xfff0f0f4); t.pointer = juce::Colour (0xff121214);
    t.meterLo = juce::Colour (0xff30c48d); t.meterMid = juce::Colour (0xfff5c542); t.meterHi = juce::Colour (0xffef5a5a);
    t.danger = juce::Colour (0xffef5a5a); t.ok = juce::Colour (0xff30c48d);
    t.cClean = juce::Colour (0xff5b5bd6); t.cTone = juce::Colour (0xff30c48d); t.cDyn = juce::Colour (0xfff59e0b); t.cColor = juce::Colour (0xffef5a5a);
    t.cMod = juce::Colour (0xff8b5cf6); t.cSpace = juce::Colour (0xff3b82f6);
    return t;
}

static Theme makeDark()
{
    Theme t; t.id = ThemeId::Dark; t.name = "Dark";
    t.cardRadius = 18.f; t.pillRadius = 999.f; t.tileRadius = 14.f;
    t.bg = juce::Colour (0xff0f1012); t.header = juce::Colour (0xff151619); t.surface = juce::Colour (0xff17181c); t.surface2 = juce::Colour (0xff202126);
    t.tile = juce::Colour (0xff1c1d22); t.border = juce::Colour (0xff26272e); t.text = juce::Colour (0xfff2f2f5); t.dim = juce::Colour (0xff8a8b97);
    t.accent = juce::Colour (0xfff2f2f5); t.onAccent = juce::Colour (0xff121214); t.accentSoft = juce::Colour (0xff1d1d33); t.accentLine = juce::Colour (0xff3c3b7a);
    t.accent2 = juce::Colour (0xff7b7bff);
    t.on = juce::Colour (0xff30c48d); t.arc = juce::Colour (0xff7b7bff); t.track = juce::Colour (0xff2b2c34);
    t.cap1 = juce::Colour (0xff2a2b31); t.cap2 = juce::Colour (0xff17181d); t.pointer = juce::Colour (0xfff2f2f5);
    t.meterLo = juce::Colour (0xff30c48d); t.meterMid = juce::Colour (0xfff5c542); t.meterHi = juce::Colour (0xffef5a5a);
    t.danger = juce::Colour (0xffef5a5a); t.ok = juce::Colour (0xff30c48d);
    t.cClean = juce::Colour (0xff8a8aff); t.cTone = juce::Colour (0xff30c48d); t.cDyn = juce::Colour (0xfff59e0b); t.cColor = juce::Colour (0xffef5a5a);
    t.cMod = juce::Colour (0xffa78bfa); t.cSpace = juce::Colour (0xff60a5fa);
    return t;
}

static const Theme& themeTable (int i)
{
    static const Theme table[3] = { makeMetal(), makeWhite(), makeDark() };
    return table[juce::jlimit (0, 2, i)];
}

static std::atomic<int> activeTheme { (int) ThemeId::Dark };

const Theme& theme()                 { return themeTable (activeTheme.load()); }
const Theme& themeFor (ThemeId id)   { return themeTable ((int) id); }
void setTheme (ThemeId id)           { activeTheme.store ((int) id); }
ThemeId currentThemeId()             { return (ThemeId) activeTheme.load(); }
juce::StringArray themeNames()       { return { "Brushed Metal", "White", "Dark" }; }

juce::Colour categoryAccent (ModuleCategory c)
{
    auto& t = theme();
    switch (c)
    {
        case ModuleCategory::Clean:      return t.cClean;
        case ModuleCategory::Dynamics:   return t.cDyn;
        case ModuleCategory::Tone:       return t.cTone;
        case ModuleCategory::Color:      return t.cColor;
        case ModuleCategory::Modulation: return t.cMod;
        case ModuleCategory::Space:      return t.cSpace;
        case ModuleCategory::NumCategories:
        default:                         return t.dim;
    }
}

//==============================================================================
// Brushed aluminium grain: long streaks along X, fine variation along Y.
juce::Image brushedTexture()
{
    static const juce::Image tex = []
    {
        const int w = 1400, h = 900;
        juce::Image img (juce::Image::ARGB, w, h, true);
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
        juce::Random rng (0x5eed);
        for (int y = 0; y < h; ++y)
        {
            float slow = rng.nextFloat(), mid = rng.nextFloat();
            for (int x = 0; x < w; ++x)
            {
                slow += 0.012f * (rng.nextFloat() - slow);     // long streak
                mid  += 0.12f  * (rng.nextFloat() - mid);      // short streak
                const float grain = (slow - 0.5f) * 0.9f + (mid - 0.5f) * 0.5f + (rng.nextFloat() - 0.5f) * 0.12f;
                const float a = juce::jlimit (0.f, 1.f, std::abs (grain) * 0.75f);
                const juce::uint8 alpha = (juce::uint8) (a * 255.f);
                const juce::uint8 v = grain > 0.f ? 255 : 0;
                bd.setPixelColour (x, y, juce::Colour (v, v, v, alpha));
            }
        }
        return img;
    }();
    return tex;
}

static void fillMetal (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour top, juce::Colour bottom, float grainAlpha)
{
    g.setGradientFill (juce::ColourGradient (top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false));
    g.fillRect (r);
    g.setOpacity (grainAlpha);
    const auto tex = brushedTexture();
    // tile the texture without scaling so the grain stays crisp
    for (float y = r.getY(); y < r.getBottom(); y += (float) tex.getHeight())
        for (float x = r.getX(); x < r.getRight(); x += (float) tex.getWidth())
            g.drawImageAt (tex, (int) x, (int) y);
    g.setOpacity (1.f);
}

void drawWindowBackground (juce::Graphics& g, juce::Rectangle<int> bounds)
{
    auto& t = theme();
    auto r = bounds.toFloat();
    if (t.metal)
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (bounds);
        // chassis: light falloff from top to bottom with a soft band in the middle
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd9dce0), 0.f, r.getY(), juce::Colour (0xffb0b4b9), 0.f, r.getBottom(), false));
        g.fillRect (r);
        g.setOpacity (0.55f);
        const auto tex = brushedTexture();
        for (float y = r.getY(); y < r.getBottom(); y += (float) tex.getHeight())
            for (float x = r.getX(); x < r.getRight(); x += (float) tex.getWidth())
                g.drawImageAt (tex, (int) x, (int) y);
        g.setOpacity (1.f);
        return;
    }
    g.setColour (t.bg);
    g.fillRect (r);
}

static void drawScrew (juce::Graphics& g, float cx, float cy)
{
    juce::Rectangle<float> r (cx - 6.f, cy - 6.f, 12.f, 12.f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff4f5f6), r.getX() + 3.f, r.getY() + 3.f, juce::Colour (0xff5c6167), r.getRight(), r.getBottom(), true));
    g.fillEllipse (r);
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.drawEllipse (r, 1.f);
    g.setColour (juce::Colour (0xff3a3e43));
    const float c = std::cos (-0.5f) * 3.5f, sn = std::sin (-0.5f) * 3.5f;
    g.drawLine (cx - c, cy - sn, cx + c, cy + sn, 1.8f);
}

void drawBar (juce::Graphics& g, juce::Rectangle<int> bounds, bool top)
{
    auto& t = theme();
    auto r = bounds.toFloat();
    if (t.metal)
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (bounds);
        fillMetal (g, r, top ? juce::Colour (0xffe4e6e9) : juce::Colour (0xffcfd2d6), top ? juce::Colour (0xffc4c8cd) : juce::Colour (0xffb3b7bc), 0.5f);
        g.setColour (juce::Colours::white.withAlpha (0.7f));
        g.drawHorizontalLine (bounds.getY(), r.getX(), r.getRight());
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawHorizontalLine (bounds.getBottom() - 1, r.getX(), r.getRight());
        if (! top) { g.setColour (juce::Colours::black.withAlpha (0.25f)); g.drawHorizontalLine (bounds.getY(), r.getX(), r.getRight()); }
        // chassis screws in the outer corners
        const float sy = top ? r.getY() + 10.f : r.getBottom() - 10.f;
        drawScrew (g, r.getX() + 10.f, sy);
        drawScrew (g, r.getRight() - 10.f, sy);
        return;
    }
    g.setColour (t.header);
    g.fillRect (r);
    g.setColour (t.border);
    if (top) g.drawHorizontalLine (bounds.getBottom() - 1, r.getX(), r.getRight());
    else     g.drawHorizontalLine (bounds.getY(), r.getX(), r.getRight());
}

void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, bool screws)
{
    auto& t = theme();
    juce::Path shape;
    shape.addRoundedRectangle (r, t.cardRadius);
    if (t.metal)
    {
        juce::DropShadow (juce::Colours::black.withAlpha (0.28f), 12, { 0, 6 }).drawForPath (g, shape);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (shape);
            fillMetal (g, r, juce::Colour (0xffd6d9dd), juce::Colour (0xffbec2c7), 0.6f);
            // bevel: light top edge, dark bottom edge
            g.setColour (juce::Colours::white.withAlpha (0.8f));
            g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + t.cardRadius, r.getRight() - t.cardRadius);
            g.setColour (juce::Colours::black.withAlpha (0.25f));
            g.drawHorizontalLine ((int) r.getBottom() - 2, r.getX() + t.cardRadius, r.getRight() - t.cardRadius);
        }
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.strokePath (shape, juce::PathStrokeType (1.f));
        if (screws && r.getWidth() > 80.f && r.getHeight() > 50.f)
        {
            drawScrew (g, r.getX() + 13.f, r.getY() + 13.f);
            drawScrew (g, r.getRight() - 13.f, r.getY() + 13.f);
            drawScrew (g, r.getX() + 13.f, r.getBottom() - 13.f);
            drawScrew (g, r.getRight() - 13.f, r.getBottom() - 13.f);
        }
        return;
    }
    if (t.light)
        juce::DropShadow (juce::Colour (0x14121214), 22, { 0, 10 }).drawForPath (g, shape);
    else
        juce::DropShadow (juce::Colours::black.withAlpha (0.35f), 22, { 0, 10 }).drawForPath (g, shape);
    g.setColour (t.surface);
    g.fillPath (shape);
    g.setColour (t.border);
    g.strokePath (shape, juce::PathStrokeType (1.f));
}

void drawText (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> area, juce::Justification just, juce::Colour colour, const juce::Font& f)
{
    g.setFont (f);
    if (theme().metal)
    {
        g.setColour (juce::Colours::white.withAlpha (0.65f));
        g.drawText (text, area.translated (0, 1), just);
    }
    g.setColour (colour);
    g.drawText (text, area, just);
}

void drawSectionLabel (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> area, juce::Justification just)
{
    drawText (g, text.toUpperCase(), area, just, theme().dim, fontLabel (10.5f));
}

void drawLogoMark (juce::Graphics& g, juce::Rectangle<float> r)
{
    auto& t = theme();
    const float rad = r.getWidth() * 0.28f;
    if (t.metal)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffafbfc), r.getX(), r.getY(), juce::Colour (0xffb4b9bf), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setColour (juce::Colour (0xff2a2e33));
        g.drawRoundedRectangle (r, rad, 1.f);
    }
    else
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff7a7aff), r.getX(), r.getY(), juce::Colour (0xff4b4bd0), r.getRight(), r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
    }
    juce::Path v;
    const float x0 = r.getX() + r.getWidth() * 0.3f, x1 = r.getRight() - r.getWidth() * 0.3f, y0 = r.getY() + r.getHeight() * 0.33f, y1 = r.getBottom() - r.getHeight() * 0.3f;
    v.startNewSubPath (x0, y0); v.lineTo (r.getCentreX(), y1); v.lineTo (x1, y0);
    g.setColour (t.metal ? juce::Colour (0xff1b1e22) : juce::Colours::white);
    g.strokePath (v, juce::PathStrokeType (r.getWidth() * 0.095f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void drawLamp (juce::Graphics& g, juce::Rectangle<float> r, bool on, juce::Colour colour)
{
    auto& t = theme();
    if (t.metal)
    {
        g.setColour (juce::Colour (0xff2a2e33));
        g.fillEllipse (r.expanded (2.f));
        g.setColour (juce::Colours::white.withAlpha (0.5f));
        g.drawEllipse (r.expanded (2.5f), 1.f);
        if (on)
        {
            g.setColour (colour.withAlpha (0.45f));
            g.fillEllipse (r.expanded (4.f));
            g.setGradientFill (juce::ColourGradient (colour.brighter (0.7f), r.getX() + r.getWidth() * 0.4f, r.getY() + r.getHeight() * 0.35f, colour.darker (0.35f), r.getRight(), r.getBottom(), true));
        }
        else
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a5e63), r.getX(), r.getY(), juce::Colour (0xff2a2d31), r.getRight(), r.getBottom(), true));
        g.fillEllipse (r);
        return;
    }
    if (on)
    {
        g.setColour (colour.withAlpha (t.light ? 0.18f : 0.22f));
        g.fillEllipse (r.expanded (4.f));
        g.setColour (colour);
    }
    else
        g.setColour (t.surface2.contrasting (0.15f));
    g.fillEllipse (r);
}

void drawLcdBox (juce::Graphics& g, juce::Rectangle<float> r)
{
    auto& t = theme();
    if (t.metal)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0c0e10), 0.f, r.getY(), juce::Colour (0xff1b1f23), 0.f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.f);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (r, 4.f, 1.f);
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.drawHorizontalLine ((int) r.getBottom(), r.getX() + 3.f, r.getRight() - 3.f);
        return;
    }
    const float rad = t.light ? r.getHeight() * 0.5f : r.getHeight() * 0.5f;
    g.setColour (t.light ? juce::Colours::white : t.surface2);
    g.fillRoundedRectangle (r, rad);
    g.setColour (t.border);
    g.drawRoundedRectangle (r, rad, 1.f);
}

juce::Colour lcdTextColour() { return theme().metal ? juce::Colour (0xffffb45c) : theme().text; }

void drawSegmentTrack (juce::Graphics& g, juce::Rectangle<float> r)
{
    auto& t = theme();
    const float rad = juce::jmin (t.pillRadius, r.getHeight() * 0.5f);
    if (t.metal)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a1d21), 0.f, r.getY(), juce::Colour (0xff24282d), 0.f, r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.drawRoundedRectangle (r, rad, 1.f);
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.drawHorizontalLine ((int) r.getBottom(), r.getX() + rad, r.getRight() - rad);
        return;
    }
    g.setColour (t.surface2);
    g.fillRoundedRectangle (r, rad);
    g.setColour (t.border);
    g.drawRoundedRectangle (r, rad, 1.f);
}

//==============================================================================
VocalystLookAndFeel::VocalystLookAndFeel()
{
    setDefaultSansSerifTypeface (fonts::regular());
    applyTheme();
}

void VocalystLookAndFeel::applyTheme()
{
    auto& t = theme();
    setColour (juce::ResizableWindow::backgroundColourId, t.bg);
    setColour (juce::Label::textColourId, t.text);
    setColour (juce::Slider::textBoxTextColourId, lcdTextColour());
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::rotarySliderFillColourId, t.arc);
    setColour (juce::Slider::rotarySliderOutlineColourId, t.track);
    setColour (juce::Slider::thumbColourId, t.text);
    setColour (juce::TextButton::buttonColourId, t.surface2);
    setColour (juce::TextButton::buttonOnColourId, t.accent);
    setColour (juce::TextButton::textColourOffId, t.text);
    setColour (juce::TextButton::textColourOnId, t.onAccent);
    setColour (juce::ComboBox::backgroundColourId, t.surface2);
    setColour (juce::ComboBox::textColourId, t.text);
    setColour (juce::ComboBox::outlineColourId, t.border);
    setColour (juce::ComboBox::arrowColourId, t.dim);
    setColour (juce::PopupMenu::backgroundColourId, t.metal ? juce::Colour (0xff1f2327) : t.surface2);
    setColour (juce::PopupMenu::textColourId, t.metal ? juce::Colour (0xffeef0f3) : t.text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, t.metal ? juce::Colour (0xff3a3f45) : t.accent2);
    setColour (juce::PopupMenu::highlightedTextColourId, t.metal ? juce::Colour (0xffffb45c) : juce::Colours::white);
    setColour (juce::PopupMenu::headerTextColourId, t.metal ? juce::Colour (0xff8d939b) : t.dim);
    setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::backgroundColourId, t.light ? juce::Colours::white : t.bg);
    setColour (juce::TextEditor::textColourId, t.text);
    setColour (juce::TextEditor::outlineColourId, t.border);
    setColour (juce::TextEditor::focusedOutlineColourId, t.accent2);
    setColour (juce::TextEditor::highlightColourId, t.accent2.withAlpha (0.35f));
    setColour (juce::AlertWindow::backgroundColourId, t.surface);
    setColour (juce::AlertWindow::textColourId, t.text);
    setColour (juce::AlertWindow::outlineColourId, t.border);
    setColour (juce::ScrollBar::thumbColourId, t.border);
    setColour (juce::ToggleButton::textColourId, t.text);
    setColour (juce::ToggleButton::tickColourId, t.accent2);
    setColour (juce::TooltipWindow::backgroundColourId, t.metal ? juce::Colour (0xff1f2327) : t.surface2);
    setColour (juce::TooltipWindow::textColourId, t.metal ? juce::Colour (0xffeef0f3) : t.text);
    setColour (juce::TooltipWindow::outlineColourId, t.border);
}

//==============================================================================
void VocalystLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float startAngle, float endAngle, juce::Slider& s)
{
    auto& t = theme();
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.f);
    const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
    bounds = bounds.withSizeKeepingCentre (size, size);
    const auto centre = bounds.getCentre();
    const float radius = size * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);
    const juce::Colour arcColour = s.isEnabled() ? s.findColour (juce::Slider::rotarySliderFillColourId) : t.dim;
    const double mn = s.getMinimum(), mx = s.getMaximum();
    const bool bipolar = mn < 0.0 && mx > 0.0;
    const float zeroAngle = bipolar ? startAngle + (float) ((0.0 - mn) / (mx - mn)) * (endAngle - startAngle) : startAngle;
    const bool small = size < 48.f;

    auto drawArc = [&] (float arcR, float lineW)
    {
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.f, startAngle, endAngle, true);
        g.setColour (t.track);
        g.strokePath (track, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        if (std::abs (angle - zeroAngle) > 0.001f)
        {
            juce::Path value;
            value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.f, juce::jmin (zeroAngle, angle), juce::jmax (zeroAngle, angle), true);
            g.setColour (arcColour);
            g.strokePath (value, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    };

    if (t.metal)
    {
        // tick marks
        if (! small)
        {
            g.setColour (juce::Colour (0xff3a3e43));
            for (int i = 0; i <= 10; ++i)
            {
                const float a = startAngle + (endAngle - startAngle) * (float) i / 10.f;
                const float r0 = radius - 1.f, r1 = radius + 2.5f;
                g.drawLine (centre.x + r0 * std::sin (a), centre.y - r0 * std::cos (a), centre.x + r1 * std::sin (a), centre.y - r1 * std::cos (a), 1.2f);
            }
        }
        const float lineW = small ? 2.5f : 4.f;
        drawArc (radius - (small ? 3.f : 7.f), lineW);
        // chrome collar
        auto collar = bounds.reduced (small ? 5.f : 12.f);
        juce::DropShadow (juce::Colours::black.withAlpha (0.45f), (int) (small ? 4 : 8), { 0, (int) (small ? 2 : 5) }).drawForRectangle (g, collar.toNearestInt());
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff6f6f7), collar.getX(), collar.getY(), juce::Colour (0xff8e949a), collar.getRight(), collar.getBottom(), false));
        g.fillEllipse (collar);
        // spun highlights
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        juce::Path hl; hl.addCentredArc (centre.x, centre.y, collar.getWidth() * 0.5f - 1.5f, collar.getHeight() * 0.5f - 1.5f, 0.f, 3.6f, 5.2f, true);
        g.strokePath (hl, juce::PathStrokeType (2.f));
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        juce::Path dk; dk.addCentredArc (centre.x, centre.y, collar.getWidth() * 0.5f - 1.5f, collar.getHeight() * 0.5f - 1.5f, 0.f, 0.4f, 2.0f, true);
        g.strokePath (dk, juce::PathStrokeType (2.f));
        g.setColour (juce::Colours::black.withAlpha (0.3f));
        g.drawEllipse (collar, 1.f);
        // soft-touch cap
        auto cap = collar.reduced (small ? 3.f : 7.f);
        g.setGradientFill (juce::ColourGradient (t.cap1, cap.getX() + cap.getWidth() * 0.42f, cap.getY() + cap.getHeight() * 0.3f, t.cap2, cap.getRight(), cap.getBottom(), true));
        g.fillEllipse (cap);
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.drawEllipse (cap.reduced (0.5f), 1.f);
        // pointer
        const float pr = cap.getWidth() * 0.5f;
        g.setColour (t.pointer);
        g.drawLine (centre.x + pr * 0.45f * std::sin (angle), centre.y - pr * 0.45f * std::cos (angle), centre.x + pr * 0.9f * std::sin (angle), centre.y - pr * 0.9f * std::cos (angle), small ? 2.f : 3.f);
        return;
    }

    // White / Dark: thin arc + domed cap
    const float lineW = small ? 2.5f : 4.5f;
    drawArc (radius - lineW * 0.5f, lineW);
    auto cap = bounds.reduced (small ? 5.f : 11.f);
    if (t.light) juce::DropShadow (juce::Colour (0x22121214), (int) (small ? 4 : 10), { 0, (int) (small ? 2 : 6) }).drawForRectangle (g, cap.toNearestInt());
    else         juce::DropShadow (juce::Colours::black.withAlpha (0.5f), (int) (small ? 4 : 10), { 0, (int) (small ? 2 : 6) }).drawForRectangle (g, cap.toNearestInt());
    g.setGradientFill (juce::ColourGradient (t.cap1, 0.f, cap.getY(), t.cap2, 0.f, cap.getBottom(), false));
    g.fillEllipse (cap);
    g.setColour (t.light ? t.border : juce::Colour (0xff2e2f37));
    g.drawEllipse (cap, 1.f);
    const float pr = cap.getWidth() * 0.5f;
    g.setColour (t.pointer);
    g.drawLine (centre.x + pr * 0.45f * std::sin (angle), centre.y - pr * 0.45f * std::cos (angle), centre.x + pr * 0.88f * std::sin (angle), centre.y - pr * 0.88f * std::cos (angle), small ? 2.f : 3.f);
}

static bool buttonIsActive (juce::Button& b)
{
    if (auto* pill = dynamic_cast<PillButton*> (&b)) if (pill->isActive()) return true;
    return b.getToggleState();
}

void VocalystLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bgColour, bool highlighted, bool down)
{
    auto& t = theme();
    auto bounds = b.getLocalBounds().toFloat().reduced (0.5f);
    const float r = juce::jmin (t.pillRadius, bounds.getHeight() * 0.5f);
    const bool active = buttonIsActive (b);
    const bool primary = bgColour == t.accent2 || b.getProperties()["primary"];
    if (b.getProperties()["ghost"])   // text-only button (tile close): just a hover halo
    {
        if (highlighted || down) { g.setColour (t.text.withAlpha (down ? 0.18f : 0.1f)); g.fillRoundedRectangle (bounds, r); }
        return;
    }
    if (b.getProperties()["segment"])   // one segment of a grouped switch (the owner draws the track)
    {
        if (active)
        {
            if (t.metal)
            {
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff474d54), 0.f, bounds.getY(), juce::Colour (0xff2e3236), 0.f, bounds.getBottom(), false));
                g.fillRoundedRectangle (bounds, r);
                g.setColour (juce::Colours::white.withAlpha (0.14f));
                g.drawRoundedRectangle (bounds, r, 1.f);
            }
            else
            {
                g.setColour (t.accent);
                g.fillRoundedRectangle (bounds, r);
            }
        }
        else if (highlighted || down)
        {
            g.setColour ((t.metal ? juce::Colours::white : t.text).withAlpha (down ? 0.12f : 0.07f));
            g.fillRoundedRectangle (bounds, r);
        }
        return;
    }
    if (t.metal)
    {
        if (active || primary)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3f45), 0.f, bounds.getY(), juce::Colour (0xff1b1e22), 0.f, bounds.getBottom(), false));
            g.fillRoundedRectangle (bounds, r);
            g.setColour (juce::Colour (0xff0d0f11));
            g.drawRoundedRectangle (bounds, r, 1.f);
            g.setColour (juce::Colours::white.withAlpha (0.12f));
            g.drawHorizontalLine ((int) bounds.getY() + 1, bounds.getX() + r, bounds.getRight() - r);
        }
        else
        {
            juce::Colour top = juce::Colour (0xfff2f3f5), bot = juce::Colour (0xffcfd3d8);
            if (down) { top = top.darker (0.15f); bot = bot.darker (0.15f); }
            else if (highlighted) { top = juce::Colours::white; bot = bot.brighter (0.05f); }
            g.setGradientFill (juce::ColourGradient (top, 0.f, bounds.getY(), bot, 0.f, bounds.getBottom(), false));
            g.fillRoundedRectangle (bounds, r);
            g.setColour (juce::Colours::black.withAlpha (0.4f));
            g.drawRoundedRectangle (bounds, r, 1.f);
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.drawHorizontalLine ((int) bounds.getY() + 1, bounds.getX() + r, bounds.getRight() - r);
        }
        return;
    }
    juce::Colour c = active ? t.accent : (primary ? t.accent2 : bgColour);
    if (bgColour != t.surface2 && ! active && ! primary) c = bgColour;   // custom tinted buttons keep their colour
    if (down) c = c.contrasting (0.08f);
    else if (highlighted) c = c.contrasting (0.04f);
    if (primary && ! t.metal)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff7a7aff), bounds.getX(), bounds.getY(), juce::Colour (0xff4b4bd0), bounds.getRight(), bounds.getBottom(), false));
        g.fillRoundedRectangle (bounds, r);
        return;
    }
    g.setColour (c);
    g.fillRoundedRectangle (bounds, r);
    if (! active)
    {
        g.setColour (t.border);
        g.drawRoundedRectangle (bounds, r, 1.f);
    }
}

void VocalystLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    auto& t = theme();
    const bool active = buttonIsActive (b);
    const bool primary = b.findColour (juce::TextButton::buttonColourId) == t.accent2 || b.getProperties()["primary"];
    g.setFont (getTextButtonFont (b, b.getHeight()));
    juce::Colour c = t.text;
    if (t.metal) c = (active || primary) ? juce::Colour (0xffffb45c) : juce::Colour (0xff1b1e22);
    else if (active) c = t.onAccent;
    else if (primary) c = juce::Colours::white;
    if (b.getProperties()["ghost"]) c = t.dim;
    const bool segment = b.getProperties()["segment"];
    if (segment && ! active) c = t.metal ? juce::Colour (0xffc9ced4) : t.dim;
    if (! b.isEnabled()) c = c.withAlpha (0.4f);
    if (t.metal && ! (active || primary) && ! b.getProperties()["ghost"] && ! segment)
    {
        g.setColour (juce::Colours::white.withAlpha (0.7f));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 0).translated (0, 1), juce::Justification::centred, 1);
    }
    g.setColour (c);
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 0), juce::Justification::centred, 1);
}

void VocalystLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    // power lamp
    auto r = b.getLocalBounds().toFloat();
    const float s = juce::jmin (r.getWidth(), r.getHeight()) - 6.f;
    drawLamp (g, r.withSizeKeepingCentre (s, s), b.getToggleState(), theme().on);
}

void VocalystLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto& t = theme();
    auto r = juce::Rectangle<float> (0.f, 0.f, (float) w, (float) h).reduced (0.5f);
    const float rad = juce::jmin (t.pillRadius, r.getHeight() * 0.5f);
    if (t.metal)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff2f3f5), 0.f, r.getY(), juce::Colour (0xffcfd3d8), 0.f, r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.drawRoundedRectangle (r, rad, 1.f);
    }
    else
    {
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, rad);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (r, rad, 1.f);
    }
    juce::Path arrow;
    const float ax = (float) w - 14.f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.f, ay - 2.f, ax + 4.f, ay - 2.f, ax, ay + 3.f);
    g.setColour (t.metal ? juce::Colour (0xff1b1e22) : box.findColour (juce::ComboBox::arrowColourId));
    g.fillPath (arrow);
}

void VocalystLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (10, 1, box.getWidth() - 28, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void VocalystLookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    // slider value readouts get an LCD / pill box; everything else is plain text
    if (dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr && ! label.isBeingEdited())
    {
        auto r = label.getLocalBounds().toFloat().reduced (2.f, 1.f);
        drawLcdBox (g, r);
        g.setColour (lcdTextColour());
        g.setFont (label.getFont());
        g.drawText (label.getText(), label.getLocalBounds(), juce::Justification::centred);
        return;
    }
    LookAndFeel_V4::drawLabel (g, label);
}

void VocalystLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.setColour (findColour (juce::PopupMenu::backgroundColourId));
    g.fillRoundedRectangle (0.f, 0.f, (float) w, (float) h, 8.f);
    g.setColour (theme().metal ? juce::Colours::black : theme().border);
    g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1.f, (float) h - 1.f, 8.f, 1.f);
}

juce::Label* VocalystLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (font (12.f, true));
    l->setJustificationType (juce::Justification::centred);
    l->setColour (juce::Label::textColourId, lcdTextColour());
    l->setColour (juce::Label::outlineWhenEditingColourId, theme().accent2);
    l->setColour (juce::Label::backgroundWhenEditingColourId, theme().light ? juce::Colours::white : theme().bg);
    l->setColour (juce::Label::textWhenEditingColourId, theme().text);
    return l;
}

void VocalystLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    auto track = r.withSizeKeepingCentre ((float) w, 5.f);
    g.setColour (theme().track);
    g.fillRoundedRectangle (track, 2.5f);
    g.setColour (s.findColour (juce::Slider::rotarySliderFillColourId));
    g.fillRoundedRectangle (track.withWidth (pos - (float) x), 2.5f);
    g.setColour (theme().metal ? juce::Colour (0xff1b1e22) : theme().text);
    g.fillEllipse (juce::Rectangle<float> (14.f, 14.f).withCentre ({ pos, r.getCentreY() }));
}

void VocalystLookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool, bool)
{
    juce::Rectangle<float> thumb = vertical ? juce::Rectangle<float> ((float) x + 2.f, (float) thumbStart, (float) w - 4.f, (float) thumbSize)
                                            : juce::Rectangle<float> ((float) thumbStart, (float) y + 2.f, (float) thumbSize, (float) h - 4.f);
    g.setColour (theme().metal ? juce::Colour (0x66000000) : theme().border);
    g.fillRoundedRectangle (thumb, 3.f);
}

void VocalystLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    juce::Rectangle<float> r (0.f, 0.f, (float) w, (float) h);
    g.setColour (findColour (juce::TooltipWindow::backgroundColourId));
    g.fillRoundedRectangle (r, 6.f);
    g.setColour (findColour (juce::TooltipWindow::outlineColourId));
    g.drawRoundedRectangle (r.reduced (0.5f), 6.f, 1.f);
    g.setColour (findColour (juce::TooltipWindow::textColourId));
    g.setFont (font (12.f));
    g.drawFittedText (text, r.reduced (8, 4).toNearestInt(), juce::Justification::centredLeft, 3);
}

//==============================================================================
Knob::Knob (const juce::String& titleStr, juce::RangedAudioParameter* param, AccentFn accent)
    : titleText (titleStr), accentFn (std::move (accent))
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 18);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setPopupDisplayEnabled (false, false, nullptr);
    addAndMakeVisible (slider);
    title.setText (titleStr, juce::dontSendNotification);
    title.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (title);
    if (param != nullptr)
        attachment = std::make_unique<juce::SliderParameterAttachment> (*param, slider);
    else
        setEnabled (false);
    lookAndFeelChanged();
}

void Knob::lookAndFeelChanged()
{
    auto& t = theme();
    slider.setColour (juce::Slider::rotarySliderFillColourId, accentFn ? accentFn() : t.arc);
    if (t.metal)
    {
        title.setFont (fontLabel (largeTitle ? 12.f : 10.5f));
        title.setText (titleText.toUpperCase(), juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, largeTitle ? t.text : juce::Colour (0xff2b2f34));
    }
    else
    {
        title.setFont (largeTitle ? font (14.f, true) : fontMedium (12.f));
        title.setText (titleText, juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, largeTitle ? t.text : t.dim);
    }
    repaint();
}

void Knob::resized()
{
    auto r = getLocalBounds();
    title.setBounds (r.removeFromTop (16));
    slider.setBounds (r);
}

} // namespace vocalyst::ui
