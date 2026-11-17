#include "VocalystLookAndFeel.h"
#include <BinaryData.h>
#include <atomic>
#include <map>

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
    t.cardRadius = 9.f; t.pillRadius = 7.f; t.tileRadius = 8.f;
    t.bg = juce::Colour (0xffb8bcc1); t.header = juce::Colour (0xffd6d9dd); t.surface = juce::Colour (0xffcbcfd3); t.surface2 = juce::Colour (0xffe3e5e8);
    t.tile = juce::Colour (0xffe1e3e6); t.border = juce::Colour (0x59000000); t.text = juce::Colour (0xff17191c); t.dim = juce::Colour (0xff42474d);
    t.accent = juce::Colour (0xff1c2024); t.onAccent = juce::Colour (0xffffb84d); t.accentSoft = juce::Colour (0x14000000); t.accentLine = juce::Colour (0x59000000);
    t.accent2 = juce::Colour (0xffff9a1f);
    t.on = juce::Colour (0xffffb000); t.arc = juce::Colour (0xffff9a1f); t.track = juce::Colour (0xff5d6268);
    t.cap1 = juce::Colour (0xff5a5e63); t.cap2 = juce::Colour (0xff121416); t.pointer = juce::Colours::white;
    t.meterLo = juce::Colour (0xff3fd16f); t.meterMid = juce::Colour (0xffffd23f); t.meterHi = juce::Colour (0xffff4d4d);
    t.danger = juce::Colour (0xffc9302c); t.ok = juce::Colour (0xff2fa866);
    t.cClean = juce::Colour (0xff2f6fd6); t.cTone = juce::Colour (0xff2ca58d); t.cDyn = juce::Colour (0xffe07b22); t.cColor = juce::Colour (0xffc9302c);
    t.cMod = juce::Colour (0xff7b5fd6); t.cSpace = juce::Colour (0xff2f8fd6);
    return t;
}

static Theme makeWhite()
{
    Theme t; t.id = ThemeId::White; t.name = "White"; t.light = true;
    t.cardRadius = 18.f; t.pillRadius = 999.f; t.tileRadius = 14.f;
    t.bg = juce::Colour (0xfff3f3f6); t.header = juce::Colours::white; t.surface = juce::Colours::white; t.surface2 = juce::Colour (0xfff2f2f6);
    t.tile = juce::Colours::white; t.border = juce::Colour (0xffe6e6ec); t.text = juce::Colour (0xff121214); t.dim = juce::Colour (0xff6b6b79);
    t.accent = juce::Colour (0xff121214); t.onAccent = juce::Colours::white; t.accentSoft = juce::Colour (0xfff0efff); t.accentLine = juce::Colour (0xffd6d3ff);
    t.accent2 = juce::Colour (0xff5b5bd6);
    t.on = juce::Colour (0xff2fc38c); t.arc = juce::Colour (0xff5b5bd6); t.track = juce::Colour (0xffdcdce4);
    t.cap1 = juce::Colours::white; t.cap2 = juce::Colour (0xffeeeef3); t.pointer = juce::Colour (0xff121214);
    t.meterLo = juce::Colour (0xff2fc38c); t.meterMid = juce::Colour (0xfff5c542); t.meterHi = juce::Colour (0xffef5a5a);
    t.danger = juce::Colour (0xffef5a5a); t.ok = juce::Colour (0xff2fc38c);
    t.cClean = juce::Colour (0xff5b5bd6); t.cTone = juce::Colour (0xff2fc38c); t.cDyn = juce::Colour (0xfff59e0b); t.cColor = juce::Colour (0xffef5a5a);
    t.cMod = juce::Colour (0xff8b5cf6); t.cSpace = juce::Colour (0xff3b82f6);
    return t;
}

static Theme makeDark()
{
    Theme t; t.id = ThemeId::Dark; t.name = "Dark";
    t.cardRadius = 18.f; t.pillRadius = 999.f; t.tileRadius = 14.f;
    t.bg = juce::Colour (0xff0e0f12); t.header = juce::Colour (0xff141519); t.surface = juce::Colour (0xff1a1b20); t.surface2 = juce::Colour (0xff24252c);
    t.tile = juce::Colour (0xff212228); t.border = juce::Colour (0xff30313a); t.text = juce::Colour (0xfff3f3f6); t.dim = juce::Colour (0xff8f9099);
    t.accent = juce::Colour (0xfff3f3f6); t.onAccent = juce::Colour (0xff121214); t.accentSoft = juce::Colour (0xff1d1d33); t.accentLine = juce::Colour (0xff3c3b7a);
    t.accent2 = juce::Colour (0xff7d7dff);
    t.on = juce::Colour (0xff2fd996); t.arc = juce::Colour (0xff7d7dff); t.track = juce::Colour (0xff30313a);
    t.cap1 = juce::Colour (0xff34363e); t.cap2 = juce::Colour (0xff1e1f25); t.pointer = juce::Colour (0xfff3f3f6);
    t.meterLo = juce::Colour (0xff2fd996); t.meterMid = juce::Colour (0xfff5c542); t.meterHi = juce::Colour (0xffff5c5c);
    t.danger = juce::Colour (0xffff5c5c); t.ok = juce::Colour (0xff2fd996);
    t.cClean = juce::Colour (0xff8a8aff); t.cTone = juce::Colour (0xff2fd996); t.cDyn = juce::Colour (0xfff59e0b); t.cColor = juce::Colour (0xffff5c5c);
    t.cMod = juce::Colour (0xffa78bfa); t.cSpace = juce::Colour (0xff60a5fa);
    return t;
}

static const Theme& themeTable (int i)
{
    static const Theme table[3] = { makeMetal(), makeWhite(), makeDark() };
    return table[juce::jlimit (0, 2, i)];
}

static std::atomic<int> activeTheme { (int) ThemeId::Dark };

// Pre-rendered chrome (knob bodies, panels, chassis) keyed by theme + geometry.
static std::map<juce::String, juce::Image>& imageCache() { static std::map<juce::String, juce::Image> m; return m; }

const Theme& theme()                 { return themeTable (activeTheme.load()); }
const Theme& themeFor (ThemeId id)   { return themeTable ((int) id); }
void setTheme (ThemeId id)           { activeTheme.store ((int) id); imageCache().clear(); }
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

static const juce::Colour kWhite = juce::Colours::white, kBlack = juce::Colours::black;
static juce::Colour alpha (juce::Colour c, float a) { return c.withAlpha (a); }
static const juce::String kSep = "  -  ";
static juce::String middleDot() { return juce::String::charToString ((juce::juce_wchar) 0xB7); }
static juce::String prettify (const juce::String& s) { return s.contains (kSep) ? s.replace (kSep, "  " + middleDot() + "  ") : s; }

//==============================================================================
// Brushed aluminium: long satin hairlines along X, softened over two rows, with a few
// faint scratches. Low amplitude: the sheet's tone comes from the gradients drawn under it.
juce::Image brushedTexture()
{
    static const juce::Image tex = []
    {
        const int w = 1600, h = 1000;
        juce::Image img (juce::Image::ARGB, w, h, true);
        juce::Random rng (0x5eed);
        std::vector<float> prevRow ((size_t) w, 0.f), row ((size_t) w, 0.f);
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
        {
            float rowAmp = 0.5f + 0.5f * rng.nextFloat();
            if (rng.nextFloat() < 0.015f) rowAmp = 1.25f;              // a scratch
            const float bias = (rng.nextFloat() - 0.5f) * 0.12f;        // whole-row tint
            float vlong = 0.5f, mid = 0.5f;
            for (int x = 0; x < w; ++x)
            {
                vlong += 0.0012f * (rng.nextFloat() - vlong);            // very long streak
                mid   += 0.015f  * (rng.nextFloat() - mid);              // shorter streak
                row[(size_t) x] = ((vlong - 0.5f) * 1.1f + (mid - 0.5f) * 0.55f) * rowAmp + bias;
            }
            for (int x = 0; x < w; ++x)
            {
                const float grain = y == 0 ? row[(size_t) x] : 0.65f * row[(size_t) x] + 0.35f * prevRow[(size_t) x];
                const float a = juce::jlimit (0.f, 0.45f, std::abs (grain) * 0.42f);
                const juce::uint8 v = grain > 0.f ? 255 : 0;
                bd.setPixelColour (x, y, juce::Colour (v, v, v, (juce::uint8) (a * 255.f)));
            }
            std::swap (row, prevRow);
        }
        return img;
    }();
    return tex;
}

static void tileTexture (juce::Graphics& g, juce::Rectangle<float> r, float opacity)
{
    const auto tex = brushedTexture();
    g.setOpacity (opacity);
    for (float y = r.getY(); y < r.getBottom(); y += (float) tex.getHeight())
        for (float x = r.getX(); x < r.getRight(); x += (float) tex.getWidth())
            g.drawImageAt (tex, (int) x, (int) y);
    g.setOpacity (1.f);
}

static void sheenBand (juce::Graphics& g, juce::Rectangle<float> r, float sheen, float pos)
{
    if (sheen <= 0.f) return;
    juce::ColourGradient s (alpha (kWhite, 0.f), r.getX(), r.getY(), alpha (kWhite, 0.f), r.getX(), r.getBottom(), false);
    s.addColour (juce::jlimit (0.01, 0.98, (double) pos), alpha (kWhite, sheen));
    s.addColour (juce::jlimit (0.02, 0.99, (double) pos + 0.3), alpha (kWhite, 0.f));
    g.setGradientFill (s);
    g.fillRect (r);
}

// Metal sheet: vertical tone, a soft anisotropic sheen band, hairline grain.
static void paintBrushed (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour top, juce::Colour bottom, float grain, float sheen, float sheenPos = 0.22f)
{
    g.setGradientFill (juce::ColourGradient (top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false));
    g.fillRect (r);
    sheenBand (g, r, sheen, sheenPos);
    tileTexture (g, r, grain);
}

// Conic "spun" shading used for chrome rings: two or four bright lobes, biased to 12 o'clock.
static void fillSpun (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour dark, juce::Colour light, float rippleAmount = 0.1f, int lobeCount = 2)
{
    const int segments = 120;
    const float twoPi = juce::MathConstants<float>::twoPi;
    for (int i = 0; i < segments; ++i)
    {
        const float a0 = twoPi * (float) i / (float) segments;
        const float a1 = a0 + twoPi / (float) segments * 1.2f;
        const float lobes = 0.5f + 0.5f * std::cos (lobeCount == 4 ? 4.f * a0 : 2.f * (a0 + juce::MathConstants<float>::pi * 0.25f));
        const float ripple = 0.5f + 0.5f * std::sin (23.f * a0 + 1.3f) * std::sin (7.f * a0);
        const float topBias = 0.5f + 0.5f * std::cos (a0);
        const float m = juce::jlimit (0.f, 1.f, 0.12f + 0.60f * lobes + 0.18f * topBias + rippleAmount * ripple);
        juce::Path wedge;
        wedge.addPieSegment (r, a0, a1, 0.f);
        g.setColour (dark.interpolatedWith (light, m));
        g.fillPath (wedge);
    }
}

// Slot-head machine screw with a lit lower lip.
static void drawScrew (juce::Graphics& g, float cx, float cy, float angle, float R = 6.f)
{
    juce::Rectangle<float> r (cx - R, cy - R, 2.f * R, 2.f * R);
    g.setColour (alpha (kWhite, 0.7f));
    g.drawEllipse (r.translated (0.f, 1.f), 1.f);
    juce::ColourGradient head (juce::Colour (0xfff4f5f6), cx - 0.10f * R, cy - 0.15f * R, juce::Colour (0xff5c6167), cx + R, cy + R, true);
    head.addColour (0.55, juce::Colour (0xff9ea3a9));
    g.setGradientFill (head);
    g.fillEllipse (r);
    g.setColour (alpha (kBlack, 0.35f));
    g.drawEllipse (r.reduced (0.5f), 1.f);
    juce::Path slot;
    slot.addRectangle (-0.65f * R, -1.f, 1.3f * R, 2.f);
    slot.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
    g.setColour (alpha (kWhite, 0.45f));
    g.fillPath (slot, juce::AffineTransform::translation (0.f, 1.f));
    g.setColour (juce::Colour (0xff3a3e43));
    g.fillPath (slot);
}

//==============================================================================
void drawWindowBackground (juce::Graphics& g, juce::Rectangle<int> bounds, int headerHeight, int footerHeight)
{
    auto& t = theme();
    const juce::String key = "bg:" + juce::String ((int) t.id) + ":" + juce::String (bounds.getWidth()) + "x" + juce::String (bounds.getHeight()) + ":" + juce::String (headerHeight) + ":" + juce::String (footerHeight);
    auto& img = imageCache()[key];
    if (! img.isValid())
    {
        img = juce::Image (juce::Image::ARGB, juce::jmax (1, bounds.getWidth()), juce::jmax (1, bounds.getHeight()), true);
        juce::Graphics gi (img);
        auto r = img.getBounds().toFloat();
        if (t.metal)
        {
            // one calm sheet of satin aluminium: broad tone bands, then grain and a sheen
            juce::ColourGradient sheet (juce::Colour (0xffd9dce0), 0.f, r.getY(), juce::Colour (0xffbabec3), 0.f, r.getBottom(), false);
            sheet.addColour (0.22, juce::Colour (0xffb5b9be));
            sheet.addColour (0.50, juce::Colour (0xffc9ccd1));
            sheet.addColour (0.78, juce::Colour (0xffa7abb0));
            gi.setGradientFill (sheet); gi.fillRect (r);
            tileTexture (gi, r, 0.9f);
            sheenBand (gi, r, 0.12f, 0.28f);
            gi.setGradientFill (juce::ColourGradient (alpha (kWhite, 0.08f), r.getX(), r.getY(), alpha (kWhite, 0.f), r.getCentreX(), r.getBottom(), true));
            gi.fillRect (r);
        }
        else if (t.light)
        {
            gi.setGradientFill (juce::ColourGradient (juce::Colour (0xfff6f6f8), 0.f, r.getY(), juce::Colour (0xffeeeef2), 0.f, r.getBottom(), false));
            gi.fillRect (r);
        }
        else
        {
            juce::ColourGradient v (juce::Colour (0xff111218), r.getCentreX(), r.getY() + r.getHeight() * 0.3f, juce::Colour (0xff0b0c0f), r.getX(), r.getBottom(), true);
            gi.setGradientFill (v); gi.fillRect (r);
        }
        // bars cast a soft shadow on the page
        const float sh = t.metal ? 0.25f : (t.light ? 0.05f : 0.18f);
        if (headerHeight > 0)
        {
            gi.setGradientFill (juce::ColourGradient (alpha (kBlack, sh), 0.f, (float) headerHeight, alpha (kBlack, 0.f), 0.f, (float) headerHeight + 10.f, false));
            gi.fillRect (0.f, (float) headerHeight, r.getWidth(), 10.f);
        }
        if (footerHeight > 0)
        {
            const float y = r.getBottom() - (float) footerHeight;
            gi.setGradientFill (juce::ColourGradient (alpha (kBlack, sh * 0.7f), 0.f, y, alpha (kBlack, 0.f), 0.f, y - 8.f, false));
            gi.fillRect (0.f, y - 8.f, r.getWidth(), 8.f);
        }
    }
    g.setOpacity (1.f);
    g.drawImageAt (img, bounds.getX(), bounds.getY());
}

void drawBar (juce::Graphics& g, juce::Rectangle<int> bounds, bool top)
{
    auto& t = theme();
    const juce::String key = "bar:" + juce::String ((int) t.id) + ":" + juce::String (bounds.getWidth()) + "x" + juce::String (bounds.getHeight()) + (top ? ":t" : ":b");
    auto& img = imageCache()[key];
    if (! img.isValid())
    {
        img = juce::Image (juce::Image::ARGB, juce::jmax (1, bounds.getWidth()), juce::jmax (1, bounds.getHeight()), true);
        juce::Graphics gi (img);
        auto r = img.getBounds().toFloat();
        if (t.metal)
        {
            paintBrushed (gi, r, top ? juce::Colour (0xffe6e8eb) : juce::Colour (0xffd3d6da), top ? juce::Colour (0xffc3c7cc) : juce::Colour (0xffafb4b9), 0.8f, 0.2f, 0.2f);
            gi.setColour (alpha (kWhite, 0.8f)); gi.drawHorizontalLine (0, r.getX(), r.getRight());
            gi.setColour (alpha (kBlack, 0.4f)); gi.drawHorizontalLine ((int) r.getBottom() - 1, r.getX(), r.getRight());
            if (! top) { gi.setColour (alpha (kBlack, 0.3f)); gi.drawHorizontalLine (0, r.getX(), r.getRight()); gi.setColour (alpha (kWhite, 0.5f)); gi.drawHorizontalLine (1, r.getX(), r.getRight()); }
        }
        else if (t.light)
        {
            gi.setGradientFill (juce::ColourGradient (kWhite, 0.f, r.getY(), juce::Colour (0xfffbfbfd), 0.f, r.getBottom(), false));
            gi.fillRect (r);
            gi.setColour (t.border);
            gi.drawHorizontalLine (top ? (int) r.getBottom() - 1 : 0, r.getX(), r.getRight());
        }
        else
        {
            gi.setGradientFill (juce::ColourGradient (juce::Colour (0xff17181d), 0.f, r.getY(), juce::Colour (0xff121317), 0.f, r.getBottom(), false));
            gi.fillRect (r);
            gi.setColour (alpha (kWhite, 0.07f)); gi.drawHorizontalLine (0, r.getX(), r.getRight());
            gi.setColour (alpha (kBlack, 0.6f)); gi.drawHorizontalLine (top ? (int) r.getBottom() - 1 : 0, r.getX(), r.getRight());
        }
    }
    g.setOpacity (1.f);
    g.drawImageAt (img, bounds.getX(), bounds.getY());
}

static void renderPanel (juce::Graphics& gi, juce::Rectangle<float> r, bool screws)
{
    auto& t = theme();
    juce::Path shape; shape.addRoundedRectangle (r, t.cardRadius);
    if (t.metal)
    {
        juce::DropShadow (alpha (kBlack, 0.28f), 16, { 0, 8 }).drawForPath (gi, shape);
        {
            juce::Graphics::ScopedSaveState ss (gi);
            gi.reduceClipRegion (shape);
            paintBrushed (gi, r, juce::Colour (0xffd4d7db), juce::Colour (0xffbdc1c6), 0.85f, 0.18f, 0.10f);
            gi.setColour (alpha (kWhite, 0.8f));  gi.fillRect (r.getX() + t.cardRadius, r.getY() + 1.f, r.getWidth() - 2.f * t.cardRadius, 1.f);
            gi.setColour (alpha (kBlack, 0.25f)); gi.fillRect (r.getX() + t.cardRadius, r.getBottom() - 2.5f, r.getWidth() - 2.f * t.cardRadius, 1.f);
        }
        gi.setColour (alpha (kBlack, 0.35f));
        gi.strokePath (shape, juce::PathStrokeType (1.f));
        if (screws && r.getWidth() > 80.f && r.getHeight() > 50.f)
        {
            drawScrew (gi, r.getX() + 13.f, r.getY() + 13.f, -0.52f);
            drawScrew (gi, r.getRight() - 13.f, r.getY() + 13.f, 0.35f);
            drawScrew (gi, r.getX() + 13.f, r.getBottom() - 13.f, -1.10f);
            drawScrew (gi, r.getRight() - 13.f, r.getBottom() - 13.f, 0.70f);
        }
        return;
    }
    if (t.light)
    {
        juce::DropShadow (juce::Colour (0x0e121214), 36, { 0, 12 }).drawForPath (gi, shape);
        juce::DropShadow (juce::Colour (0x10121214), 4, { 0, 1 }).drawForPath (gi, shape);
        gi.setGradientFill (juce::ColourGradient (kWhite, 0.f, r.getY(), juce::Colour (0xfffbfbfd), 0.f, r.getBottom(), false));
        gi.fillPath (shape);
        gi.setColour (juce::Colour (0xffe6e6ec));
        gi.strokePath (shape, juce::PathStrokeType (1.f));
        return;
    }
    juce::DropShadow (alpha (kBlack, 0.38f), 24, { 0, 10 }).drawForPath (gi, shape);
    gi.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d1e24), 0.f, r.getY(), juce::Colour (0xff191a1f), 0.f, r.getBottom(), false));
    gi.fillPath (shape);
    {
        juce::Graphics::ScopedSaveState ss (gi);
        gi.reduceClipRegion (shape);
        gi.setColour (alpha (kWhite, 0.10f));
        gi.fillRect (r.getX() + t.cardRadius * 0.5f, r.getY() + 1.f, r.getWidth() - t.cardRadius, 1.f);
    }
    gi.setColour (alpha (kWhite, 0.09f));
    gi.strokePath (shape, juce::PathStrokeType (1.f));
}

void drawPanel (juce::Graphics& g, juce::Rectangle<float> rf, bool screws)
{
    auto& t = theme();
    auto r = rf.toNearestInt();
    if (r.isEmpty()) return;
    const int m = 44;   // shadow margin
    const juce::String key = "panel:" + juce::String ((int) t.id) + ":" + juce::String (r.getWidth()) + "x" + juce::String (r.getHeight()) + (screws ? ":s" : ":n");
    auto& img = imageCache()[key];
    if (! img.isValid())
    {
        img = juce::Image (juce::Image::ARGB, r.getWidth() + 2 * m, r.getHeight() + 2 * m, true);
        juce::Graphics gi (img);
        renderPanel (gi, juce::Rectangle<float> ((float) m, (float) m, (float) r.getWidth(), (float) r.getHeight()), screws);
    }
    g.setOpacity (1.f);
    g.drawImageAt (img, r.getX() - m, r.getY() - m);
}

// Engraving only works at display sizes: small text stays crisp.
static bool engraves (const juce::Font& f) { return theme().metal && f.getHeight() >= 13.f; }

void drawText (juce::Graphics& g, const juce::String& rawText, juce::Rectangle<int> area, juce::Justification just, juce::Colour colour, const juce::Font& f)
{
    const auto text = prettify (rawText);
    g.setFont (f);
    if (engraves (f))
    {
        g.setColour (alpha (kWhite, 0.45f));
        g.drawText (text, area.translated (0, 1), just);
    }
    g.setColour (colour);
    g.drawText (text, area, just);
}

// "HEADING  -  hint" becomes tracked caps, a middle dot, and a sentence-case hint.
void drawSectionLabel (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> area, juce::Justification just)
{
    auto& t = theme();
    const int sep = text.indexOf (kSep);
    if (sep < 0 || ! just.testFlags (juce::Justification::left))
    {
        drawText (g, text.toUpperCase(), area, just, t.dim, fontLabel (12.f));
        return;
    }
    const juce::String head = text.substring (0, sep).toUpperCase(), hint = text.substring (sep + kSep.length());
    const auto headFont = fontLabel (12.f);
    const int wHead = (int) std::ceil (juce::GlyphArrangement::getStringWidth (headFont, head));
    drawText (g, head, area, just, t.dim, headFont);
    int x = area.getX() + wHead + 7;
    g.setFont (fontMedium (12.f));
    g.setColour (alpha (t.dim, 0.6f));
    g.drawText (middleDot(), x, area.getY(), 8, area.getHeight(), juce::Justification::centredLeft);
    x += 13;
    g.setFont (font (12.f));
    g.setColour (t.dim);
    g.drawText (hint, x, area.getY(), juce::jmax (0, area.getRight() - x), area.getHeight(), juce::Justification::centredLeft, true);
}

void drawLogoMark (juce::Graphics& g, juce::Rectangle<float> r)
{
    auto& t = theme();
    const float rad = r.getWidth() * 0.28f;
    juce::Path shape; shape.addRoundedRectangle (r, rad);
    if (t.metal)
    {
        juce::DropShadow (alpha (kBlack, 0.35f), 5, { 0, 2 }).drawForPath (g, shape);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (shape);
            fillSpun (g, r.expanded (r.getWidth() * 0.25f), juce::Colour (0xff8a9096), juce::Colour (0xfffdfdfe), 0.05f, 4);
        }
        g.setColour (alpha (kBlack, 0.45f));
        g.strokePath (shape, juce::PathStrokeType (1.f));
    }
    else
    {
        if (t.light) juce::DropShadow (juce::Colour (0x405b5bd6), 12, { 0, 5 }).drawForPath (g, shape);
        else         juce::DropShadow (juce::Colour (0x597d7dff), 14, { 0, 5 }).drawForPath (g, shape);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff7e7eff), r.getX(), r.getY(), juce::Colour (0xff4f4fd4), r.getRight(), r.getBottom(), false));
        g.fillPath (shape);
    }
    juce::Path v;
    const float x0 = r.getX() + r.getWidth() * 0.3f, x1 = r.getRight() - r.getWidth() * 0.3f, y0 = r.getY() + r.getHeight() * 0.33f, y1 = r.getBottom() - r.getHeight() * 0.3f;
    v.startNewSubPath (x0, y0); v.lineTo (r.getCentreX(), y1); v.lineTo (x1, y0);
    const juce::PathStrokeType stroke (r.getWidth() * 0.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    if (t.metal) { g.setColour (alpha (kWhite, 0.5f)); g.strokePath (v, stroke, juce::AffineTransform::translation (0.f, 1.f)); }
    g.setColour (t.metal ? juce::Colour (0xff17191c) : kWhite);
    g.strokePath (v, stroke);
}

void drawLamp (juce::Graphics& g, juce::Rectangle<float> r, bool on, juce::Colour colour)
{
    auto& t = theme();
    const auto c = r.getCentre();
    const float R = r.getWidth() * 0.5f;
    if (t.metal)
    {
        // dark bezel with a lit lip, recess, lensed LED
        g.setColour (juce::Colour (0xff2a2e33)); g.fillEllipse (r.expanded (3.f));
        g.setColour (alpha (kWhite, 0.5f));       g.drawEllipse (r.expanded (3.5f), 1.f);
        g.setColour (juce::Colour (0xff15181b)); g.fillEllipse (r.expanded (1.f));
        if (on)
        {
            const float G = R + 4.f;
            juce::ColourGradient halo (alpha (colour, 0.55f), c.x, c.y, alpha (colour, 0.f), c.x + G, c.y, true);
            g.setGradientFill (halo); g.fillEllipse (r.expanded (4.f));
            juce::ColourGradient led (juce::Colour (0xffffe2a8), r.getX() + 0.40f * r.getWidth(), r.getY() + 0.35f * r.getHeight(), colour.darker (0.5f), r.getX() + 0.40f * r.getWidth() + 0.6f * r.getWidth(), r.getY() + 0.35f * r.getHeight(), true);
            led.addColour (0.55, colour);
            g.setGradientFill (led);
        }
        else
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff585d63), r.getX(), r.getY(), juce::Colour (0xff24272b), r.getRight(), r.getBottom(), true));
        g.fillEllipse (r);
        {
            juce::Graphics::ScopedSaveState ss (g);
            juce::Path lens; lens.addEllipse (r); g.reduceClipRegion (lens);
            g.setGradientFill (juce::ColourGradient (alpha (kBlack, 0.f), c.x, c.y - 0.5f * r.getHeight(), alpha (kBlack, 0.35f), c.x, c.y - 0.5f * r.getHeight() + 1.1f * r.getHeight(), true));
            g.fillEllipse (r);
        }
        g.setColour (alpha (kWhite, on ? 0.55f : 0.25f));
        g.fillEllipse (r.getX() + r.getWidth() * 0.28f, r.getY() + r.getHeight() * 0.16f, r.getWidth() * 0.3f, r.getHeight() * 0.22f);
        return;
    }
    if (on)
    {
        const float G = R + 7.f;
        juce::ColourGradient halo (alpha (colour, 0.38f), c.x, c.y, alpha (colour, 0.f), c.x + G, c.y, true);
        g.setGradientFill (halo); g.fillEllipse (r.expanded (7.f));
        g.setGradientFill (juce::ColourGradient (colour.brighter (0.25f), 0.f, r.getY(), colour, 0.f, r.getBottom(), false));
        g.fillEllipse (r);
        return;
    }
    g.setColour (t.light ? juce::Colour (0xffd4d4dc) : juce::Colour (0xff2f3037));
    g.fillEllipse (r);
    g.setColour (t.light ? juce::Colour (0xffc4c4cc) : juce::Colour (0xff3a3b43));
    g.drawEllipse (r.reduced (0.5f), 1.f);
}

void drawLcdBox (juce::Graphics& g, juce::Rectangle<float> r)
{
    auto& t = theme();
    if (t.metal)
    {
        const float rad = 6.f;
        juce::Path shape; shape.addRoundedRectangle (r, rad);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0c0e10), 0.f, r.getY(), juce::Colour (0xff1b1f23), 0.f, r.getBottom(), false));
        g.fillPath (shape);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (shape);
            g.setGradientFill (juce::ColourGradient (alpha (kBlack, 0.55f), 0.f, r.getY(), alpha (kBlack, 0.f), 0.f, r.getY() + 3.f, false));
            g.fillRect (r.withHeight (3.f));
            g.setGradientFill (juce::ColourGradient (alpha (kWhite, 0.11f), 0.f, r.getY(), alpha (kWhite, 0.01f), 0.f, r.getCentreY(), false));
            g.fillRect (r.withHeight (r.getHeight() * 0.5f));
        }
        g.setColour (kBlack);
        g.strokePath (shape, juce::PathStrokeType (1.f));
        g.setColour (alpha (kWhite, 0.5f));
        g.fillRect (r.getX() + rad, r.getBottom(), r.getWidth() - 2.f * rad, 1.f);   // lit lower lip
        return;
    }
    const float rad = r.getHeight() * 0.5f;
    if (t.light)
    {
        g.setColour (juce::Colour (0x10121214)); g.fillRoundedRectangle (r.translated (0.f, 1.f), rad);
        g.setColour (kWhite); g.fillRoundedRectangle (r, rad);
        g.setColour (juce::Colour (0xffe2e2e8)); g.drawRoundedRectangle (r, rad, 1.f);
        return;
    }
    // dark: raised pill, lighter than the card
    juce::Path shape; shape.addRoundedRectangle (r, rad);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b2c33), 0.f, r.getY(), juce::Colour (0xff24252b), 0.f, r.getBottom(), false));
    g.fillPath (shape);
    g.setColour (alpha (kWhite, 0.07f)); g.strokePath (shape, juce::PathStrokeType (1.f));
    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (shape);
    g.setColour (alpha (kWhite, 0.08f));
    g.fillRect (r.getX() + rad * 0.6f, r.getY() + 1.f, r.getWidth() - rad * 1.2f, 1.f);
}

juce::Colour lcdTextColour() { return theme().metal ? juce::Colour (0xffffb84d) : theme().text; }

void drawSegmentTrack (juce::Graphics& g, juce::Rectangle<float> r)
{
    auto& t = theme();
    const float rad = juce::jmin (t.pillRadius, r.getHeight() * 0.5f);
    juce::Path shape; shape.addRoundedRectangle (r, rad);
    if (t.metal)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2e33), 0.f, r.getY(), juce::Colour (0xff15181b), 0.f, r.getBottom(), false));
        g.fillPath (shape);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (shape);
            g.setGradientFill (juce::ColourGradient (alpha (kBlack, 0.8f), 0.f, r.getY(), alpha (kBlack, 0.f), 0.f, r.getY() + 2.f, false));
            g.fillRect (r.withHeight (2.f));
        }
        g.setColour (juce::Colour (0xff0d0f11)); g.strokePath (shape, juce::PathStrokeType (1.f));
        g.setColour (alpha (kWhite, 0.6f));
        g.fillRect (r.getX() + rad, r.getBottom(), r.getWidth() - 2.f * rad, 1.f);   // lit lip
        return;
    }
    g.setColour (t.light ? juce::Colour (0xffededf2) : juce::Colour (0xff202129));
    g.fillPath (shape);
    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (shape);
    g.setGradientFill (juce::ColourGradient (alpha (kBlack, t.light ? 0.03f : 0.2f), 0.f, r.getY(), alpha (kBlack, 0.f), 0.f, r.getY() + 4.f, false));
    g.fillRect (r.withHeight (4.f));
    if (! t.light) { g.setColour (alpha (kWhite, 0.08f)); g.strokePath (shape, juce::PathStrokeType (1.f)); }
}

//==============================================================================
// Knob body: everything that does not depend on the value, rendered once per size.
static const juce::Image& knobBody (int size, bool small)
{
    auto& t = theme();
    const juce::String key = "knob:" + juce::String ((int) t.id) + ":" + juce::String (size) + (small ? ":s" : ":l");
    auto& img = imageCache()[key];
    if (img.isValid()) return img;

    const int pad = juce::jmax (8, size / 4);
    img = juce::Image (juce::Image::ARGB, size + 2 * pad, size + 2 * pad, true);
    juce::Graphics g (img);
    const float s = (float) size;
    juce::Rectangle<float> K ((float) pad, (float) pad, s, s);
    const auto c = K.getCentre();
    const float R = s * 0.5f;

    if (t.metal)
    {
        auto collar = K.reduced (small ? 5.f : s * 0.11f);
        auto cap = small ? collar.reduced (1.5f) : collar.reduced (s * 0.065f);
        juce::Path collarPath; collarPath.addEllipse (collar);
        juce::DropShadow (alpha (kBlack, 0.45f), juce::jmax (3, (int) (s * 0.10f)), { 0, juce::jmax (2, (int) (s * 0.06f)) }).drawForPath (g, collarPath);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (collarPath);
            fillSpun (g, collar, juce::Colour (0xff8a9096), juce::Colour (0xfffafbfc), 0.10f, 4);
        }
        g.setColour (alpha (kBlack, 0.30f)); g.drawEllipse (collar, 1.f);
        g.setColour (alpha (kBlack, 0.60f)); g.drawEllipse (cap.expanded (0.3f), 1.2f);   // groove
        // matte rubber cap lit from above
        const float capR = cap.getWidth() * 0.5f;
        juce::ColourGradient capFill (juce::Colour (0xff5a5e63), c.x - 0.08f * R, c.y - 0.20f * R, juce::Colour (0xff121416), c.x - 0.08f * R + capR, c.y - 0.20f * R, true);
        capFill.addColour (0.55, juce::Colour (0xff2a2d31));
        g.setGradientFill (capFill);
        g.fillEllipse (cap);
        {
            juce::Graphics::ScopedSaveState ss (g);
            juce::Path capPath; capPath.addEllipse (cap); g.reduceClipRegion (capPath);
            g.setGradientFill (juce::ColourGradient (alpha (kBlack, 0.f), c.x, c.y - 0.45f * R, alpha (kBlack, 0.70f), c.x, c.y - 0.45f * R + 1.1f * capR, true));
            g.fillEllipse (cap);
            juce::Path topArc; topArc.addCentredArc (c.x, c.y, capR - 0.5f, capR - 0.5f, 0.f, -0.9f, 0.9f, true);
            g.setColour (alpha (kWhite, 0.18f)); g.strokePath (topArc, juce::PathStrokeType (1.f));
        }
        return img;
    }

    auto cap = K.reduced (small ? 5.f : s * 0.1f);
    juce::Path capPath; capPath.addEllipse (cap);
    if (t.light)
    {
        juce::DropShadow (juce::Colour (0x2b121214), juce::jmax (6, (int) (s * 0.24f)), { 0, juce::jmax (3, (int) (s * 0.10f)) }).drawForPath (g, capPath);
        juce::DropShadow (juce::Colour (0x12121214), 3, { 0, 1 }).drawForPath (g, capPath);
        g.setGradientFill (juce::ColourGradient (kWhite, 0.f, cap.getY(), juce::Colour (0xffeeeef3), 0.f, cap.getBottom(), false));
        g.fillEllipse (cap);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (capPath);
            g.setGradientFill (juce::ColourGradient (alpha (kWhite, 0.7f), c.x - R * 0.3f, c.y - R * 0.5f, alpha (kWhite, 0.f), c.x + R * 0.2f, c.y + R * 0.3f, true));
            g.fillEllipse (cap);
            juce::Path rim; rim.addCentredArc (c.x, c.y, cap.getWidth() * 0.5f - 1.f, cap.getHeight() * 0.5f - 1.f, 0.f, 2.0f, 4.3f, true);
            g.setColour (alpha (kBlack, 0.05f)); g.strokePath (rim, juce::PathStrokeType (1.5f));
        }
        g.setColour (juce::Colour (0xffdddde5)); g.drawEllipse (cap, 1.f);
        return img;
    }
    // dark: one flat matte disc with a soft light from the top left
    juce::DropShadow (alpha (kBlack, 0.55f), juce::jmax (4, (int) (s * 0.20f)), { 0, juce::jmax (2, (int) (s * 0.09f)) }).drawForPath (g, capPath);
    g.setGradientFill (juce::ColourGradient (t.cap1, c.x - R * 0.35f, c.y - R * 0.45f, t.cap2, c.x + R * 0.6f, c.y + R * 0.8f, true));
    g.fillEllipse (cap);
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (capPath);
        g.setGradientFill (juce::ColourGradient (alpha (kWhite, 0.10f), c.x, cap.getY(), alpha (kWhite, 0.f), c.x, c.y, false));
        g.fillEllipse (cap.getX() + cap.getWidth() * 0.12f, cap.getY() + cap.getHeight() * 0.03f, cap.getWidth() * 0.76f, cap.getHeight() * 0.46f);
        juce::Path shade; shade.addCentredArc (c.x, c.y, cap.getWidth() * 0.5f - 1.5f, cap.getHeight() * 0.5f - 1.5f, 0.f, 2.0f, 4.3f, true);
        g.setColour (alpha (kBlack, 0.25f)); g.strokePath (shade, juce::PathStrokeType (2.f));
    }
    g.setColour (alpha (kWhite, 0.10f)); g.drawEllipse (cap.reduced (0.5f), 1.f);
    return img;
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
    setColour (juce::PopupMenu::backgroundColourId, t.metal ? juce::Colour (0xff1c2024) : (t.light ? kWhite : juce::Colour (0xff202127)));
    setColour (juce::PopupMenu::textColourId, t.metal ? juce::Colour (0xffeef0f3) : t.text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, t.metal ? juce::Colour (0xff363b41) : t.accent2);
    setColour (juce::PopupMenu::highlightedTextColourId, t.metal ? juce::Colour (0xffffb84d) : kWhite);
    setColour (juce::PopupMenu::headerTextColourId, t.metal ? juce::Colour (0xff8d939b) : t.dim);
    setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::backgroundColourId, t.light ? kWhite : t.bg);
    setColour (juce::TextEditor::textColourId, t.text);
    setColour (juce::TextEditor::outlineColourId, t.border);
    setColour (juce::TextEditor::focusedOutlineColourId, t.accent2);
    setColour (juce::TextEditor::highlightColourId, alpha (t.accent2, 0.35f));
    setColour (juce::AlertWindow::backgroundColourId, t.surface);
    setColour (juce::AlertWindow::textColourId, t.text);
    setColour (juce::AlertWindow::outlineColourId, t.border);
    setColour (juce::ScrollBar::thumbColourId, t.border);
    setColour (juce::ToggleButton::textColourId, t.text);
    setColour (juce::ToggleButton::tickColourId, t.accent2);
    setColour (juce::TooltipWindow::backgroundColourId, t.metal ? juce::Colour (0xff1c2024) : (t.light ? kWhite : juce::Colour (0xff202127)));
    setColour (juce::TooltipWindow::textColourId, t.metal ? juce::Colour (0xffeef0f3) : t.text);
    setColour (juce::TooltipWindow::outlineColourId, t.border);
}

//==============================================================================
static void strokePointer (juce::Graphics& g, juce::Point<float> centre, float angle, float r0, float r1, float width, juce::Colour colour, float glowAlpha)
{
    juce::Path p;
    p.startNewSubPath (centre.x + r0 * std::sin (angle), centre.y - r0 * std::cos (angle));
    p.lineTo (centre.x + r1 * std::sin (angle), centre.y - r1 * std::cos (angle));
    if (glowAlpha > 0.f)
    {
        g.setColour (alpha (colour, glowAlpha));
        g.strokePath (p, juce::PathStrokeType (width + 2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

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

    auto drawArc = [&] (float arcR, float lineW, juce::PathStrokeType::EndCapStyle cap)
    {
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.f, startAngle, endAngle, true);
        g.setColour (t.track);
        g.strokePath (track, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, cap));
        if (std::abs (angle - zeroAngle) > 0.001f)
        {
            juce::Path value;
            value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.f, juce::jmin (zeroAngle, angle), juce::jmax (zeroAngle, angle), true);
            g.setColour (arcColour);
            g.strokePath (value, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, cap));
        }
    };

    const auto& body = knobBody ((int) std::round (size), small);
    const int pad = (body.getWidth() - (int) std::round (size)) / 2;

    if (t.metal)
    {
        if (! small)
        {
            g.setColour (juce::Colour (0xff3a3e43));
            for (int i = 0; i <= 10; ++i)
            {
                const float a = startAngle + (endAngle - startAngle) * (float) i / 10.f;
                const float r0 = radius + 4.5f, r1 = radius + 7.5f;
                g.drawLine (centre.x + r0 * std::sin (a), centre.y - r0 * std::cos (a), centre.x + r1 * std::sin (a), centre.y - r1 * std::cos (a), 1.f);
            }
        }
        if (small) drawArc (radius - 3.25f, 3.5f, juce::PathStrokeType::butt);
        else       drawArc (radius - 7.f, 7.f, juce::PathStrokeType::butt);
        g.setOpacity (1.f);
        g.drawImageAt (body, (int) std::round (bounds.getX()) - pad, (int) std::round (bounds.getY()) - pad);
        const float capR = small ? radius - 6.5f : radius - size * 0.175f;
        strokePointer (g, centre, angle, capR * (small ? 0.30f : 0.38f), capR * 0.86f, small ? 2.f : 3.f, t.pointer, 0.35f);
        return;
    }

    const float lineW = small ? 2.5f : 4.5f;
    drawArc (radius - lineW * 0.5f, lineW, juce::PathStrokeType::rounded);
    g.setOpacity (1.f);
    g.drawImageAt (body, (int) std::round (bounds.getX()) - pad, (int) std::round (bounds.getY()) - pad);
    const float capR = small ? radius - 5.f : radius - size * 0.1f;
    strokePointer (g, centre, angle, capR * 0.45f, capR * 0.82f, small ? 2.f : 2.5f, t.pointer, 0.f);
}

static bool buttonIsActive (juce::Button& b)
{
    if (auto* pill = dynamic_cast<PillButton*> (&b)) if (pill->isActive()) return true;
    return b.getToggleState();
}

static void fillKeycap (juce::Graphics& g, juce::Rectangle<float> bounds, float r, bool dark, bool highlighted, bool down)
{
    juce::Path shape; shape.addRoundedRectangle (bounds, r);
    if (dark)
    {
        juce::DropShadow (alpha (kBlack, 0.35f), 4, { 0, 2 }).drawForPath (g, shape);
        g.setGradientFill (juce::ColourGradient (down ? juce::Colour (0xff2b2f34) : juce::Colour (0xff474c52), 0.f, bounds.getY(), juce::Colour (0xff181b1e), 0.f, bounds.getBottom(), false));
        g.fillPath (shape);
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (shape);
        g.setColour (alpha (kWhite, 0.14f)); g.fillRect (bounds.getX() + r * 0.6f, bounds.getY() + 1.f, bounds.getWidth() - r * 1.2f, 1.f);
        g.setColour (alpha (kBlack, 0.9f)); g.strokePath (shape, juce::PathStrokeType (1.5f));
        return;
    }
    juce::DropShadow (alpha (kBlack, 0.28f), 4, { 0, 2 }).drawForPath (g, shape);
    juce::Colour top = juce::Colour (0xfff9fafb), bot = juce::Colour (0xffc6cad0);
    if (down) { top = top.darker (0.18f); bot = bot.darker (0.18f); }
    else if (highlighted) { top = kWhite; bot = bot.brighter (0.08f); }
    g.setGradientFill (juce::ColourGradient (top, 0.f, bounds.getY(), bot, 0.f, bounds.getBottom(), false));
    g.fillPath (shape);
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (shape);
        g.setColour (alpha (kWhite, 0.95f)); g.fillRect (bounds.getX() + r * 0.6f, bounds.getY() + 1.f, bounds.getWidth() - r * 1.2f, 1.f);
        g.setColour (alpha (kBlack, 0.12f)); g.fillRect (bounds.getX() + r * 0.6f, bounds.getBottom() - 2.f, bounds.getWidth() - r * 1.2f, 1.f);
    }
    g.setColour (alpha (kBlack, 0.5f));
    g.strokePath (shape, juce::PathStrokeType (1.f));
}

static void fillPill (juce::Graphics& g, juce::Rectangle<float> bounds, float r, juce::Colour fill, bool light, bool outlined, bool highlighted, bool down)
{
    juce::Path shape; shape.addRoundedRectangle (bounds, r);
    juce::Colour c = fill;
    if (down) c = c.contrasting (0.1f); else if (highlighted) c = c.contrasting (0.05f);
    if (light && outlined) juce::DropShadow (juce::Colour (0x0f121214), 3, { 0, 1 }).drawForPath (g, shape);
    g.setGradientFill (juce::ColourGradient (c.brighter (light ? 0.02f : 0.08f), 0.f, bounds.getY(), c, 0.f, bounds.getBottom(), false));
    g.fillPath (shape);
    if (outlined)
    {
        g.setColour (light ? juce::Colour (0xffe2e2e8) : alpha (kWhite, 0.09f));
        g.strokePath (shape, juce::PathStrokeType (1.f));
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (shape);
        g.setColour (alpha (kWhite, light ? 0.8f : 0.06f));
        g.fillRect (bounds.getX() + r * 0.6f, bounds.getY() + 1.f, bounds.getWidth() - r * 1.2f, 1.f);
    }
}

static void fillPrimary (juce::Graphics& g, juce::Rectangle<float> bounds, float r, bool light, bool down)
{
    juce::Path shape; shape.addRoundedRectangle (bounds, r);
    if (light) juce::DropShadow (juce::Colour (0x405b5bd6), 16, { 0, 6 }).drawForPath (g, shape);
    else       juce::DropShadow (juce::Colour (0x597d7dff), 18, { 0, 6 }).drawForPath (g, shape);
    const juce::Colour top = light ? (down ? juce::Colour (0xff6060e6) : juce::Colour (0xff7676ff)) : (down ? juce::Colour (0xff7474f0) : juce::Colour (0xff8a8aff));
    const juce::Colour bot = light ? (down ? juce::Colour (0xff4b4bcc) : juce::Colour (0xff5656d9)) : (down ? juce::Colour (0xff5252d4) : juce::Colour (0xff6161e6));
    g.setGradientFill (juce::ColourGradient (top, 0.f, bounds.getY(), bot, 0.f, bounds.getBottom(), false));
    g.fillPath (shape);
}

void VocalystLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bgColour, bool highlighted, bool down)
{
    auto& t = theme();
    auto bounds = b.getLocalBounds().toFloat().reduced (1.f);
    const float r = juce::jmin (t.pillRadius, bounds.getHeight() * 0.5f);
    const bool active = buttonIsActive (b);
    const bool primary = bgColour == t.accent2 || b.getProperties()["primary"];
    if (b.getProperties()["ghost"])   // text-only button (tile close): just a hover halo
    {
        if (highlighted || down) { g.setColour (alpha (t.text, down ? 0.18f : 0.1f)); g.fillRoundedRectangle (bounds, r); }
        return;
    }
    if (b.getProperties()["segment"])   // one segment of a grouped switch (the owner draws the track)
    {
        if (active)
        {
            juce::Path shape; shape.addRoundedRectangle (bounds, r);
            if (t.metal)
            {
                juce::DropShadow (alpha (kBlack, 0.5f), 3, { 0, 1 }).drawForPath (g, shape);
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff454a51), 0.f, bounds.getY(), juce::Colour (0xff2a2e33), 0.f, bounds.getBottom(), false));
                g.fillPath (shape);
                juce::Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (shape);
                g.setColour (alpha (kWhite, 0.12f)); g.fillRect (bounds.getX() + r * 0.6f, bounds.getY() + 1.f, bounds.getWidth() - r * 1.2f, 1.f);
            }
            else if (t.light)
            {
                juce::DropShadow (juce::Colour (0x26121214), 6, { 0, 2 }).drawForPath (g, shape);
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2a30), 0.f, bounds.getY(), juce::Colour (0xff121214), 0.f, bounds.getBottom(), false));
                g.fillPath (shape);
            }
            else
            {
                juce::DropShadow (alpha (kBlack, 0.35f), 6, { 0, 2 }).drawForPath (g, shape);
                g.setGradientFill (juce::ColourGradient (kWhite, 0.f, bounds.getY(), juce::Colour (0xffe4e4ea), 0.f, bounds.getBottom(), false));
                g.fillPath (shape);
            }
        }
        else if (highlighted || down)
        {
            g.setColour ((t.metal ? kWhite : t.text).withAlpha (down ? 0.12f : 0.07f));
            g.fillRoundedRectangle (bounds, r);
        }
        return;
    }
    if (t.metal)
    {
        fillKeycap (g, bounds, r, active || primary, highlighted, down);
        return;
    }
    if (primary) { fillPrimary (g, bounds, r, t.light, down); return; }
    if (active)
    {
        juce::Path shape; shape.addRoundedRectangle (bounds, r);
        if (t.light) juce::DropShadow (juce::Colour (0x26121214), 6, { 0, 2 }).drawForPath (g, shape);
        else         juce::DropShadow (alpha (kBlack, 0.35f), 6, { 0, 2 }).drawForPath (g, shape);
        g.setGradientFill (juce::ColourGradient (t.accent.brighter (t.light ? 0.25f : 0.f), 0.f, bounds.getY(), t.accent.darker (t.light ? 0.f : 0.08f), 0.f, bounds.getBottom(), false));
        g.fillPath (shape);
        return;
    }
    juce::Colour c = bgColour;
    if (c == t.surface2) c = t.light ? kWhite : juce::Colour (0xff26272e);
    fillPill (g, bounds, r, c, t.light, true, highlighted, down);
}

void VocalystLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down)
{
    auto& t = theme();
    const bool active = buttonIsActive (b);
    const bool primary = b.findColour (juce::TextButton::buttonColourId) == t.accent2 || b.getProperties()["primary"];
    const bool segment = b.getProperties()["segment"];
    const bool ghost = b.getProperties()["ghost"];
    auto area = b.getLocalBounds().reduced (3, 0);
    if (down && t.metal) area = area.translated (0, 1);
    juce::Colour c = t.text;
    if (t.metal) c = (active || primary) ? juce::Colour (0xffffb84d) : juce::Colour (0xff17191c);
    else if (active) c = t.onAccent;
    else if (primary) c = kWhite;
    if (ghost) c = t.dim;
    if (segment && ! active) c = t.metal ? juce::Colour (0xffb8bec5) : t.dim;
    if (! b.isEnabled()) c = c.withAlpha (0.4f);

    const auto text = b.getButtonText();
    if (text == "<" || text == ">")   // preset prev / next: stroked chevrons
    {
        const float cx = (float) b.getWidth() * 0.5f, cy = (float) b.getHeight() * 0.5f + (down && t.metal ? 1.f : 0.f);
        const float d = text == "<" ? 1.f : -1.f;
        juce::Path chev;
        chev.startNewSubPath (cx + 2.5f * d, cy - 4.5f); chev.lineTo (cx - 1.5f * d, cy); chev.lineTo (cx + 2.5f * d, cy + 4.5f);
        const juce::PathStrokeType stroke (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        if (t.metal) { g.setColour (alpha (kWhite, 0.5f)); g.strokePath (chev, stroke, juce::AffineTransform::translation (0.f, 1.f)); }
        g.setColour (c);
        g.strokePath (chev, stroke);
        return;
    }
    g.setFont (getTextButtonFont (b, b.getHeight()));
    if (t.metal && ! ghost && ! segment && ! (active || primary))
    {
        g.setColour (alpha (kWhite, 0.5f));
        g.drawFittedText (text, area.translated (0, 1), juce::Justification::centred, 1);
    }
    g.setColour (c);
    g.drawFittedText (text, area, juce::Justification::centred, 1);
}

void VocalystLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const float s = juce::jmin (r.getWidth(), r.getHeight()) - 10.f;   // 5 px margin for the halo
    drawLamp (g, r.withSizeKeepingCentre (s, s), b.getToggleState(), theme().on);
}

void VocalystLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool down, int, int, int, int, juce::ComboBox& box)
{
    auto& t = theme();
    auto r = juce::Rectangle<float> (0.f, 0.f, (float) w, (float) h).reduced (1.f);
    const float rad = juce::jmin (t.pillRadius, r.getHeight() * 0.5f);
    if (t.metal) fillKeycap (g, r, rad, false, box.isMouseOver(), down);
    else         fillPill (g, r, rad, t.light ? kWhite : juce::Colour (0xff26272e), t.light, true, box.isMouseOver(), down);
    const float ax = (float) w - 15.f, ay = (float) h * 0.5f;
    juce::Path chev; chev.startNewSubPath (ax - 3.5f, ay - 2.f); chev.lineTo (ax, ay + 2.f); chev.lineTo (ax + 3.5f, ay - 2.f);
    const juce::PathStrokeType stroke (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    if (t.metal) { g.setColour (alpha (kWhite, 0.4f)); g.strokePath (chev, stroke, juce::AffineTransform::translation (0.f, 1.f)); }
    g.setColour (t.metal ? juce::Colour (0xff17191c) : alpha (t.text, 0.55f));
    g.strokePath (chev, stroke);
}

void VocalystLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (10, 1, box.getWidth() - 28, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void VocalystLookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    // slider value readouts get an LCD / pill box; section headings get the heading + hint treatment
    if (dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr && ! label.isBeingEdited())
    {
        auto r = label.getLocalBounds().toFloat().reduced (2.f, 1.f);
        drawLcdBox (g, r);
        g.setFont (label.getFont());
        g.setColour (lcdTextColour());
        g.drawText (label.getText(), label.getLocalBounds(), juce::Justification::centred);
        return;
    }
    auto area = label.getBorderSize().subtractedFrom (label.getLocalBounds());
    if (label.getProperties()["section"])
    {
        drawSectionLabel (g, label.getText(), area, label.getJustificationType());
        return;
    }
    if (label.isBeingEdited()) { LookAndFeel_V4::drawLabel (g, label); return; }
    const auto text = prettify (label.getText());
    const int lines = juce::jmax (1, (int) ((float) area.getHeight() / label.getFont().getHeight()));
    g.setFont (label.getFont());
    if (engraves (label.getFont()) && label.isEnabled())
    {
        g.setColour (alpha (kWhite, 0.40f));
        g.drawFittedText (text, area.translated (0, 1), label.getJustificationType(), lines, label.getMinimumHorizontalScale());
    }
    g.setColour (label.findColour (juce::Label::textColourId).withMultipliedAlpha (label.isEnabled() ? 1.f : 0.5f));
    g.drawFittedText (text, area, label.getJustificationType(), lines, label.getMinimumHorizontalScale());
}

void VocalystLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    juce::Rectangle<float> r (0.f, 0.f, (float) w, (float) h);
    const float rad = theme().metal ? 8.f : 14.f;
    g.setColour (findColour (juce::PopupMenu::backgroundColourId));
    g.fillRoundedRectangle (r, rad);
    g.setColour (theme().metal ? kBlack : (theme().light ? juce::Colour (0xffe4e4ea) : alpha (kWhite, 0.1f)));
    g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.f);
}

juce::Label* VocalystLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (font (13.5f, true));
    l->setJustificationType (juce::Justification::centred);
    l->setColour (juce::Label::textColourId, lcdTextColour());
    l->setColour (juce::Label::outlineWhenEditingColourId, theme().accent2);
    l->setColour (juce::Label::backgroundWhenEditingColourId, theme().light ? kWhite : theme().bg);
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
    g.setColour (theme().metal ? juce::Colour (0xff17191c) : theme().text);
    g.fillEllipse (juce::Rectangle<float> (14.f, 14.f).withCentre ({ pos, r.getCentreY() }));
}

void VocalystLookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool, bool)
{
    juce::Rectangle<float> thumb = vertical ? juce::Rectangle<float> ((float) x + (float) (w - 3) * 0.5f, (float) thumbStart, 3.f, (float) thumbSize)
                                            : juce::Rectangle<float> ((float) thumbStart, (float) y + (float) (h - 3) * 0.5f, (float) thumbSize, 3.f);
    g.setColour (theme().metal ? alpha (kBlack, 0.22f) : (theme().light ? juce::Colour (0xffd9d9e0) : alpha (kWhite, 0.12f)));
    g.fillRoundedRectangle (thumb, 1.5f);
}

void VocalystLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    juce::Rectangle<float> r (0.f, 0.f, (float) w, (float) h);
    const float rad = theme().metal ? 7.f : 10.f;
    juce::Path shape; shape.addRoundedRectangle (r.reduced (1.f), rad);
    g.setColour (findColour (juce::TooltipWindow::backgroundColourId));
    g.fillPath (shape);
    g.setColour (findColour (juce::TooltipWindow::outlineColourId));
    g.strokePath (shape, juce::PathStrokeType (1.f));
    g.setColour (findColour (juce::TooltipWindow::textColourId));
    g.setFont (font (12.f));
    g.drawFittedText (text, r.reduced (9, 5).toNearestInt(), juce::Justification::centredLeft, 3);
}

//==============================================================================
void GearButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto& t = theme();
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const float rad = juce::jmin (t.pillRadius, r.getHeight() * 0.5f);
    if (t.metal)
    {
        g.setGradientFill (juce::ColourGradient (down ? juce::Colour (0xffd5d8dc) : juce::Colour (0xfff2f3f5), 0.f, r.getY(), juce::Colour (0xffcfd3d8), 0.f, r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.drawRoundedRectangle (r, rad, 1.f);
    }
    else
    {
        g.setColour (down ? t.surface2.contrasting (0.08f) : (highlighted ? t.surface2.contrasting (0.04f) : t.surface2));
        g.fillRoundedRectangle (r, rad);
        g.setColour (t.border);
        g.drawRoundedRectangle (r, rad, 1.f);
    }
    // gear
    auto c = r.getCentre();
    const float R = r.getHeight() * 0.26f, rIn = R * 0.55f;
    juce::Path gear;
    for (int i = 0; i < 8; ++i)
    {
        const float a0 = (float) i / 8.f * juce::MathConstants<float>::twoPi;
        const float a1 = a0 + 0.22f, a2 = a0 + 0.39f, a3 = a0 + 0.61f;
        auto pt = [&] (float a, float rad2) { return juce::Point<float> (c.x + rad2 * std::cos (a), c.y + rad2 * std::sin (a)); };
        if (i == 0) gear.startNewSubPath (pt (a0, R * 0.78f)); else gear.lineTo (pt (a0, R * 0.78f));
        gear.lineTo (pt (a1, R)); gear.lineTo (pt (a2, R)); gear.lineTo (pt (a3, R * 0.78f));
    }
    gear.closeSubPath();
    gear.addEllipse (c.x - rIn, c.y - rIn, rIn * 2.f, rIn * 2.f);
    gear.setUsingNonZeroWinding (false);
    g.setColour (t.metal ? juce::Colour (0xff1b1e22) : t.text);
    g.fillPath (gear);
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto& t = theme();
    auto r = getLocalBounds().toFloat();
    const float gap = 3.f;
    const float h = (r.getHeight() - gap) * 0.5f;
    for (int ch = 0; ch < 2; ++ch)
    {
        auto bar = juce::Rectangle<float> (r.getX(), r.getY() + (float) ch * (h + gap), r.getWidth(), h);
        const float db = juce::Decibels::gainToDecibels (lv[ch], -60.f);
        const float frac = juce::jlimit (0.f, 1.f, (db + 60.f) / 60.f);
        if (t.metal)
        {
            // segmented LED ladder in a dark well
            drawLcdBox (g, bar);
            const int segs = 24;
            const float segW = bar.getWidth() / (float) segs;
            for (int i = 0; i < segs; ++i)
            {
                const float f = (float) i / (float) segs;
                juce::Colour c = f < 0.6f ? t.meterLo : (f < 0.85f ? t.meterMid : t.meterHi);
                auto seg = juce::Rectangle<float> (bar.getX() + (float) i * segW + 1.f, bar.getY() + 2.f, segW - 2.f, bar.getHeight() - 4.f);
                if (f < frac)
                {
                    g.setColour (c.withAlpha (0.25f)); g.fillRect (seg.expanded (1.f, 1.5f));
                    g.setGradientFill (juce::ColourGradient (c.brighter (0.6f), 0.f, seg.getY(), c, 0.f, seg.getBottom(), false));
                }
                else
                    g.setColour (c.withAlpha (0.14f));
                g.fillRect (seg);
            }
            continue;
        }
        drawLcdBox (g, bar);
        const float w = juce::jmax (bar.getHeight(), bar.getWidth() * frac);
        juce::ColourGradient grad (t.meterLo, bar.getX(), 0.f, t.meterHi, bar.getRight(), 0.f, false);
        grad.addColour (0.7, t.meterMid);
        if (! t.light) { g.setColour (t.meterLo.withAlpha (0.25f)); g.fillRoundedRectangle (bar.withWidth (w).expanded (0.f, 1.5f), bar.getHeight() * 0.5f); }
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bar.withWidth (w).reduced (1.f), bar.getHeight() * 0.5f - 1.f);
    }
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
    const bool compact = ! largeTitle && getHeight() > 0 && getHeight() < 70;   // footer-sized knobs
    if (t.metal || compact)
    {
        title.setFont (fontLabel (largeTitle ? 12.f : (compact ? 10.f : 12.f)));
        title.setText (titleText.toUpperCase(), juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, t.metal ? (largeTitle ? t.text : juce::Colour (0xff1f2327)) : t.dim);
    }
    else
    {
        title.setFont (largeTitle ? font (14.f, true) : fontMedium (14.f));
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
    lookAndFeelChanged();
}

} // namespace vocalyst::ui
