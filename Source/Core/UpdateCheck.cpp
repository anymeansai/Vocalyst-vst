#include "UpdateCheck.h"
#include "Settings.h"

namespace vocalyst::update
{

static juce::String field (const juce::var& json, const char* name)
{
    const auto v = json[name];
    return v.isString() ? v.toString().trim() : juce::String();
}

juce::String Info::text() const
{
    if (message.isNotEmpty()) return message.substring (0, 140);
    return (product.isNotEmpty() ? product : juce::String ("Vocalyst")) + " " + latestVersion + " is available";
}

juce::String Info::urlForThisPlatform() const
{
    // the installer for this platform; none (button hidden) when the server has no link for it
   #if JUCE_MAC
    const auto& u = downloadUrlMac;
   #elif JUCE_WINDOWS
    const auto& u = downloadUrl;
   #else
    const juce::String u;   // no Linux installer on the store
   #endif
    return u.startsWithIgnoreCase ("https://") ? u : juce::String();
}

juce::String Info::toJson() const
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("product", product);
    o->setProperty ("latestVersion", latestVersion);
    o->setProperty ("downloadUrl", downloadUrl);
    o->setProperty ("downloadUrlMac", downloadUrlMac);
    o->setProperty ("notesUrl", notesUrl);
    o->setProperty ("message", message);
    return juce::JSON::toString (juce::var (o), true);
}

Info Info::fromJson (const juce::String& text)
{
    const auto j = juce::JSON::parse (text);
    Info i;
    if (! j.isObject()) return i;
    i.product = field (j, "product");
    i.latestVersion = field (j, "latestVersion");
    i.downloadUrl = field (j, "downloadUrl");
    i.downloadUrlMac = field (j, "downloadUrlMac");
    i.notesUrl = field (j, "notesUrl");
    i.message = field (j, "message");
    return i;
}

int compareVersions (const juce::String& a, const juce::String& b)
{
    auto parts = [] (juce::String s)
    {
        s = s.trim().trimCharactersAtStart ("vV").upToFirstOccurrenceOf ("-", false, false).upToFirstOccurrenceOf ("+", false, false);
        juce::Array<juce::int64> out;
        for (auto& t : juce::StringArray::fromTokens (s, ".", ""))
            out.add (t.containsOnly ("0123456789") && t.isNotEmpty() ? t.getLargeIntValue() : 0);
        return out;
    };
    const auto pa = parts (a), pb = parts (b);
    for (int i = 0; i < juce::jmax (pa.size(), pb.size()); ++i)
    {
        const auto x = i < pa.size() ? pa[i] : 0, y = i < pb.size() ? pb[i] : 0;
        if (x != y) return x < y ? -1 : 1;
    }
    return 0;
}

Info parseReply (const juce::String& body)
{
    const auto j = juce::JSON::parse (body);
    if (! j.isObject() || ! j["ok"].isBool() || ! (bool) j["ok"]) return {};
    auto i = Info::fromJson (body);
    if (! i.latestVersion.containsAnyOf ("0123456789") || i.latestVersion.length() > 32)
        return {};   // null (unreleased), empty or garbage: no update
    return i;
}

bool isDue (juce::int64 lastCheckMs, juce::int64 nowMs)
{
    // a clock that went backwards (lastCheck in the future) also allows a check
    return lastCheckMs <= 0 || nowMs - lastCheckMs >= CHECK_INTERVAL_MS || nowMs < lastCheckMs;
}

bool shouldShow (const Info& i, const juce::String& currentVersion, const juce::String& dismissedVersion)
{
    return i.valid()
        && compareVersions (i.latestVersion, currentVersion) > 0
        && (dismissedVersion.isEmpty() || compareVersions (i.latestVersion, dismissedVersion) != 0);
}

license::Response httpGet (const juce::String& url, license::InFlight* registry)
{
    if (! url.startsWithIgnoreCase ("https://") && ! url.startsWithIgnoreCase ("http://127.0.0.1")
        && ! url.startsWithIgnoreCase ("http://localhost"))
        return {};
    juce::WebInputStream ws (juce::URL (url), false);
    ws.withExtraHeaders ("Accept: application/json").withConnectionTimeout (TIMEOUT_MS).withNumRedirectsToFollow (3);
    if (registry != nullptr)
    {
        const std::lock_guard<std::mutex> g (registry->mutex);
        if (registry->cancelled) return {};
        registry->stream = &ws;
    }
    license::Response r;
    if (ws.connect (nullptr))
    {
        r.status = ws.getStatusCode();
        if (! ws.isError()) r.body = ws.readEntireStreamAsString().substring (0, 16384);
    }
    if (registry != nullptr)
    {
        const std::lock_guard<std::mutex> g (registry->mutex);
        registry->stream = nullptr;
    }
    return r;
}

Info fetchLatest (const juce::String& serverBaseUrl, const juce::String& productId, const Fetch& fetch, license::InFlight* registry)
{
    if (serverBaseUrl.isEmpty() || productId.isEmpty() || fetch == nullptr) return {};
    const auto url = serverBaseUrl.trimCharactersAtEnd ("/") + "/api/version?product=" + juce::URL::addEscapeChars (productId, true);
    const auto reply = fetch (url, registry);
    if (reply.status != 200) return {};
    return parseReply (reply.body);
}

//==============================================================================
namespace
{
struct SettingsStorage final : Storage
{
    bool enabled() override                                   { return Settings::get().updateCheck(); }
    juce::int64 lastCheckMs() override                        { return Settings::get().updateLastCheckMs(); }
    void setLastCheckMs (juce::int64 v) override              { Settings::get().setUpdateLastCheckMs (v); }
    juce::String cachedJson() override                        { return Settings::get().updateCache(); }
    void setCachedJson (const juce::String& s) override       { Settings::get().setUpdateCache (s); }
    juce::String dismissedVersion() override                  { return Settings::get().updateDismissed(); }
    void setDismissedVersion (const juce::String& v) override { Settings::get().setUpdateDismissed (v); }
};
}

Storage& settingsStorage()
{
    static SettingsStorage s;
    return s;
}

Checker::Checker (juce::String product, juce::String current, Storage& st, Fetch f, juce::String base)
    : juce::Thread ("Vocalyst update check"), productId (std::move (product)), currentVersion (std::move (current)),
      serverBaseUrl (std::move (base)), storage (st), fetch (std::move (f))
{
}

Checker::~Checker()
{
    inFlight.cancel();      // a slow server never holds up closing the editor
    stopThread (TIMEOUT_MS + 1000);
}

void Checker::start (std::function<void (const Info&)> onUpdate, juce::int64 nowMs)
{
    if (isThreadRunning() || serverBaseUrl.isEmpty() || ! storage.enabled()) return;   // switched off: no check at all
    callback = std::move (onUpdate);

    if (! isDue (storage.lastCheckMs(), nowMs))
    {
        deliver (Info::fromJson (storage.cachedJson()));   // checked recently: what we learned then still counts
        return;
    }
    storage.setLastCheckMs (nowMs);   // at most once a day, even when this attempt fails
    startThread (juce::Thread::Priority::low);
}

void Checker::run()
{
    const auto info = fetchLatest (serverBaseUrl, productId, fetch, &inFlight);
    if (! info.valid() || threadShouldExit()) return;
    juce::WeakReference<Checker> safe (this);
    juce::MessageManager::callAsync ([safe, info]
    {
        if (auto* c = safe.get())
        {
            c->storage.setCachedJson (info.toJson());
            c->deliver (info);
        }
    });
}

void Checker::deliver (const Info& info)
{
    if (callback != nullptr && storage.enabled() && shouldShow (info, currentVersion, storage.dismissedVersion()))
        callback (info);
}

} // namespace vocalyst::update
