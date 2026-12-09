#pragma once
#include "License.h"

// Once-a-day check for a newer build on the AnyMeans store:
//   GET {SERVER_BASE_URL}/api/version?product=<PRODUCT_ID>
//   -> {"ok":true,"product":"Vocalyst","latestVersion":"1.4.0","downloadUrl":"...","downloadUrlMac":"...",
//       "notesUrl":"...","message":null}
// Runs on its own thread with a 5 s timeout, never touches the audio thread, and fails silently.
namespace vocalyst::update
{

#ifndef VOCALYST_VERSION_STRING
 #define VOCALYST_VERSION_STRING "0.0.0"
#endif
inline constexpr const char* THIS_VERSION = VOCALYST_VERSION_STRING;
inline constexpr juce::int64 CHECK_INTERVAL_MS = 24 * 60 * 60 * 1000;
inline constexpr int TIMEOUT_MS = 5000;

struct Info
{
    juce::String product, latestVersion, downloadUrl, downloadUrlMac, notesUrl, message;

    bool valid() const                       { return latestVersion.isNotEmpty(); }
    juce::String text() const;               // server message, else "<product> <version> is available"
    juce::String urlForThisPlatform() const; // macOS: downloadUrlMac, Windows: downloadUrl; https only, else empty
    juce::String toJson() const;
    static Info fromJson (const juce::String&);
};

// Numeric comparison of dotted versions ("1.10.0" > "1.9.2", "v1.2" == "1.2.0"). <0, 0 or >0.
int compareVersions (const juce::String& a, const juce::String& b);
// The server's reply; an empty Info for anything but ok:true with a version.
Info parseReply (const juce::String& body);
bool isDue (juce::int64 lastCheckMs, juce::int64 nowMs);
bool shouldShow (const Info&, const juce::String& currentVersion, const juce::String& dismissedVersion);

using Fetch = std::function<license::Response (const juce::String& url, license::InFlight*)>;
license::Response httpGet (const juce::String& url, license::InFlight*);   // 5 s timeout, https only
Info fetchLatest (const juce::String& serverBaseUrl, const juce::String& productId, const Fetch&, license::InFlight*);

// Where the check keeps its state. Called on the message thread only.
struct Storage
{
    virtual ~Storage() = default;
    virtual bool enabled() = 0;    // the "Check for updates" setting
    virtual juce::int64 lastCheckMs() = 0;
    virtual void setLastCheckMs (juce::int64) = 0;
    virtual juce::String cachedJson() = 0;
    virtual void setCachedJson (const juce::String&) = 0;
    virtual juce::String dismissedVersion() = 0;
    virtual void setDismissedVersion (const juce::String&) = 0;
};
Storage& settingsStorage();   // the shared Vocalyst settings file

// Message thread: start() reports an update through onUpdate (also on the message thread), at most once.
class Checker : private juce::Thread
{
public:
    Checker (juce::String productId, juce::String currentVersion, Storage& = settingsStorage(),
             Fetch = httpGet, juce::String serverBaseUrl = license::SERVER_BASE_URL);
    ~Checker() override;

    void start (std::function<void (const Info&)> onUpdate, juce::int64 nowMs = juce::Time::currentTimeMillis());
    void dismiss (const juce::String& version)   { storage.setDismissedVersion (version); }

private:
    void run() override;
    void deliver (const Info&);

    juce::String productId, currentVersion, serverBaseUrl;
    Storage& storage;
    Fetch fetch;
    license::InFlight inFlight;
    std::function<void (const Info&)> callback;
    JUCE_DECLARE_WEAK_REFERENCEABLE (Checker)
};

} // namespace vocalyst::update
