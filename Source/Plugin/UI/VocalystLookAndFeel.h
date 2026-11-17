#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../../Core/ModuleRegistry.h"
#include <functional>

namespace vocalyst::ui
{

//==============================================================================
// Themes: one set of tokens, three skins. Everything in the UI reads colours through theme().
enum class ThemeId : int { BrushedMetal = 0, White = 1, Dark = 2 };

struct Theme
{
    ThemeId id = ThemeId::Dark;
    juce::String name;
    bool metal = false;      // brushed aluminium chassis, screws, engraved text, chrome knobs, LCD readouts
    bool light = false;      // light surfaces (shadows and dims adapt)
    float cardRadius = 12.f, pillRadius = 8.f, tileRadius = 10.f;

    juce::Colour bg, header, surface, surface2, tile, border, text, dim;
    juce::Colour accent, onAccent, accentSoft, accentLine, accent2;
    juce::Colour on, arc, track, cap1, cap2, pointer;
    juce::Colour meterLo, meterMid, meterHi, danger, ok;
    juce::Colour cClean, cTone, cDyn, cColor, cMod, cSpace;
};

const Theme& theme();                       // active theme
void setTheme (ThemeId id);                 // switch (UI must call sendLookAndFeelChange + repaint)
ThemeId currentThemeId();
juce::StringArray themeNames();
const Theme& themeFor (ThemeId id);

//==============================================================================
// Colour tokens (kept as functions so existing code keeps working and follows the active theme)
namespace colours
{
    inline juce::Colour bg()         { return theme().bg; }
    inline juce::Colour panel()      { return theme().surface; }
    inline juce::Colour panelLight() { return theme().surface2; }
    inline juce::Colour outline()    { return theme().border; }
    inline juce::Colour accent()     { return theme().accent; }
    inline juce::Colour accent2()    { return theme().accent2; }
    inline juce::Colour text()       { return theme().text; }
    inline juce::Colour textDim()    { return theme().dim; }
    inline juce::Colour danger()     { return theme().danger; }
    inline juce::Colour ok()         { return theme().ok; }
}

juce::Colour categoryAccent (ModuleCategory c);   // category colour in the active theme

//==============================================================================
// Embedded Inter typeface (SIL OFL) so the UI looks identical on every platform.
namespace fonts
{
    juce::Typeface::Ptr regular();
    juce::Typeface::Ptr medium();
    juce::Typeface::Ptr semibold();
    juce::Typeface::Ptr bold();
}

inline juce::Font font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (bold ? fonts::semibold() : fonts::regular()).withHeight (height));
}
inline juce::Font fontMedium (float height) { return juce::Font (juce::FontOptions (fonts::medium()).withHeight (height)); }
inline juce::Font fontBold (float height)   { return juce::Font (juce::FontOptions (fonts::bold()).withHeight (height)); }
// Small uppercase label style used for section headings
inline juce::Font fontLabel (float height)  { return fontMedium (height).withExtraKerningFactor (0.10f); }

//==============================================================================
// Shared drawing helpers used by every page
void drawWindowBackground (juce::Graphics&, juce::Rectangle<int> bounds, int headerHeight = 0, int footerHeight = 0);   // chassis / page background (bars cast shadows)
void drawBar (juce::Graphics&, juce::Rectangle<int> bounds, bool top);                      // header (top) / footer bar
void drawPanel (juce::Graphics&, juce::Rectangle<float> bounds, bool screws = false);       // card (pages draw it behind child panels so shadows are not clipped)
void drawSectionLabel (juce::Graphics&, const juce::String& text, juce::Rectangle<int> area,
                       juce::Justification just = juce::Justification::centredLeft);
void drawText (juce::Graphics&, const juce::String& text, juce::Rectangle<int> area, juce::Justification just,
               juce::Colour colour, const juce::Font& f);                                   // engraved on metal
void drawLogoMark (juce::Graphics&, juce::Rectangle<float> bounds);
void drawLamp (juce::Graphics&, juce::Rectangle<float> bounds, bool on, juce::Colour colour);
void drawLcdBox (juce::Graphics&, juce::Rectangle<float> bounds);                            // value readout background
void drawSegmentTrack (juce::Graphics&, juce::Rectangle<float> bounds);                      // pill behind a group of "segment" buttons
juce::Colour lcdTextColour();
juce::Image brushedTexture();                                                                // cached grain image

//==============================================================================
class VocalystLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VocalystLookAndFeel();
    void applyTheme();   // re-read the active theme into LookAndFeel colours

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& bg, bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (14.f); }
    juce::Font getTextButtonFont (juce::TextButton& b, int) override { return b.getProperties()["segment"] ? font (11.5f, true).withExtraKerningFactor (0.07f) : font (12.5f, true).withExtraKerningFactor (0.05f); }
    juce::Font getPopupMenuFont() override { return font (14.f); }
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }
    void drawLabel (juce::Graphics&, juce::Label&) override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float min, float max, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool mouseOver, bool down) override;
    int getDefaultScrollbarWidth() override { return 8; }
    void drawTooltip (juce::Graphics&, const juce::String& text, int w, int h) override;
};

//==============================================================================
// Rotary knob bound to a parameter, with a title above and value readout below.
class Knob : public juce::Component
{
public:
    using AccentFn = std::function<juce::Colour()>;
    Knob (const juce::String& title, juce::RangedAudioParameter* param, AccentFn accent = {});
    void resized() override;
    void lookAndFeelChanged() override;
    void setAccent (AccentFn fn) { accentFn = std::move (fn); lookAndFeelChanged(); }
    void setLargeTitle (bool large) { largeTitle = large; lookAndFeelChanged(); }
    juce::Slider slider;
    juce::Label  title;
private:
    juce::String titleText;
    AccentFn accentFn;
    bool largeTitle = false;
    std::unique_ptr<juce::SliderParameterAttachment> attachment;
};

// Small square button with a drawn gear glyph
class GearButton : public juce::Button
{
public:
    GearButton() : juce::Button ("Settings") { setTooltip ("Settings: theme, interface size, start page ..."); }
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

// Stereo peak meter: LED ladder on metal, gradient bars otherwise.
class LevelMeter : public juce::Component
{
public:
    void setLevels (float l, float r) { lv[0] = juce::jmax (l, lv[0] * 0.85f); lv[1] = juce::jmax (r, lv[1] * 0.85f); repaint(); }
    void paint (juce::Graphics&) override;
private:
    float lv[2] { 0.f, 0.f };
};

// Flat text button with an "active" highlight (tabs, segmented switches)
class PillButton : public juce::TextButton
{
public:
    explicit PillButton (const juce::String& buttonText) : juce::TextButton (buttonText) {}
    void setActive (bool a) { active = a; repaint(); }
    bool isActive() const { return active; }
private:
    bool active = false;
};

} // namespace vocalyst::ui
