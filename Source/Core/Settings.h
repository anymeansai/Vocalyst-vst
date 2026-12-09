#pragma once
#include <juce_data_structures/juce_data_structures.h>

namespace vocalyst
{

// Per-machine user settings (theme, interface size, start page ...). Shared by every instance.
class Settings : public juce::ChangeBroadcaster
{
public:
    static Settings& get();

    enum StartPage { PagePresets = 0, PageMix = 1, PageTune = 2, PageLastUsed = 3 };
    enum DefaultMode { ModeSimple = 0, ModeAdvanced = 1, ModeLastUsed = 2 };

    int   theme() const            { return props.getIntValue ("theme", 2); }           // 0 metal, 1 white, 2 dark
    float uiScale() const          { return (float) props.getDoubleValue ("uiScale", 1.0); }
    int   startPage() const        { return props.getIntValue ("startPage", PageLastUsed); }
    int   defaultMode() const      { return props.getIntValue ("defaultMode", ModeLastUsed); }
    bool  metersOnOpen() const     { return props.getBoolValue ("metersOnOpen", false); }
    bool  tooltips() const         { return props.getBoolValue ("tooltips", true); }
    bool  autoKeyLinkDefault() const { return props.getBoolValue ("autoKeyLink", false); }
    bool  gainMatchDefault() const { return props.getBoolValue ("gainMatch", false); }
    bool  liveDefault() const      { return props.getBoolValue ("live", false); }
    bool  updateCheck() const      { return props.getBoolValue ("updateCheck", true); }

    void setTheme (int v)              { set ("theme", v); }
    void setUiScale (float v)          { set ("uiScale", (double) v); }
    void setStartPage (int v)          { set ("startPage", v); }
    void setDefaultMode (int v)        { set ("defaultMode", v); }
    void setMetersOnOpen (bool v)      { set ("metersOnOpen", v); }
    void setTooltips (bool v)          { set ("tooltips", v); }
    void setAutoKeyLinkDefault (bool v){ set ("autoKeyLink", v); }
    void setGainMatchDefault (bool v)  { set ("gainMatch", v); }
    void setLiveDefault (bool v)       { set ("live", v); }
    void setUpdateCheck (bool v)       { set ("updateCheck", v); }
    // update check (no change message: nothing on screen depends on these)
    juce::int64  updateLastCheckMs() const          { return props.getValue ("updateLastCheck", "0").getLargeIntValue(); }
    juce::String updateCache() const                { return props.getValue ("updateCache"); }
    juce::String updateDismissed() const            { return props.getValue ("updateDismissed"); }
    void setUpdateLastCheckMs (juce::int64 v)       { setQuietly ("updateLastCheck", juce::String (v)); }
    void setUpdateCache (const juce::String& v)     { setQuietly ("updateCache", v); }
    void setUpdateDismissed (const juce::String& v) { setQuietly ("updateDismissed", v); }

    void resetToDefaults();
    bool reloadIfChanged();            // another plugin window saved the file: re-read it (returns true when it did)

    juce::File file() const            { return props.getFile(); }

private:
    Settings();
    template <typename T> void set (const juce::String& key, T value)
    {
        props.setValue (key, juce::var (value));
        save();
        sendChangeMessage();
    }
    void setQuietly (const juce::String& key, const juce::String& value) { props.setValue (key, value); save(); }
    void save();
    juce::PropertiesFile props;
    juce::Time lastSeen;
};

} // namespace vocalyst
