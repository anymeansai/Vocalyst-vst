#pragma once
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <atomic>
#include <mutex>
#include <functional>

namespace vocalyst::license
{

//==============================================================================
// STORE CONSTANTS (AnyMeans store, spec: docs/LICENSING.md). An empty SERVER_BASE_URL switches licensing off.
inline constexpr const char* SERVER_BASE_URL = "https://anymeans-store.selfiat-marketing.workers.dev";
inline constexpr const char* PRODUCT_ID      = "prod_Ve87yi93nh2Rth";   // Vocalyst. Vocalyst Tune has no product of its own yet (TBD): it uses the Vocalyst key.
// Ed25519 public key (raw 32 bytes, hex) that signs AMLIC1 licences
inline constexpr const char* PUBLIC_KEY_HEX  = "7acdbd078095b8d36a9c91dfaa2166c820fbb382bc71d8659bfd1153231e2307";
inline constexpr const char* SUPPORT_EMAIL   = "support@anymeansaudio.com";
//==============================================================================

struct Config
{
    juce::String serverBaseUrl, productId;
    juce::StringArray alsoUnlockedBy;          // other products whose licence on this computer also unlocks this one
    juce::String publicKeyHex, supportEmail;
    juce::File directory;                      // where license-<product>.json lives (never settings.xml: "reset" must not wipe it)

    static Config forProduct (const juce::String& productId, const juce::StringArray& alsoUnlockedBy = {});
};

struct Response { int status = 0; juce::String body; };   // status 0 = the server could not be reached
using Transport = std::function<Response (const juce::String& url, const juce::String& jsonBody)>;
struct Result { bool ok = false; juce::String message; };

// SHA-256 (hex) of the operating system's device identifier. The raw identifier never leaves this function.
juce::String machineId();
// "abcde12345fghij67890" or "abcde-12345-fghij-67890" -> "ABCDE-12345-FGHIJ-67890"; empty when malformed.
juce::String normaliseKey (const juce::String& typed);
// Signed licence: license = "AMLIC1|<productId>|<KEY, 20 chars, no dashes>|<machineId>|<ISO 8601 time>" and
// signatureBase64 = Ed25519 signature over its UTF-8 bytes. True only when the signature verifies with the
// public key and every field matches: version, an accepted product, the key and this computer.
bool verifyLicense (const juce::String& license, const juce::String& signatureBase64, const juce::String& publicKeyHex,
                    const juce::StringArray& acceptedProducts, const juce::String& expectedKey, const juce::String& expectedMachineId);
// Lets another thread cancel a request that is waiting on the network (plug-in unload, host quit).
struct InFlight
{
    std::mutex mutex;
    juce::WebInputStream* stream = nullptr;
    bool cancelled = false;
    void cancel();
};

// Blocking HTTPS POST with a JSON body. Only https:// (or http://localhost for development) is allowed.
// status 0 = nothing answered.
Response httpPostJson (const juce::String& url, const juce::String& jsonBody, InFlight* registry = nullptr);

//==============================================================================
class Manager
{
public:
    explicit Manager (Config);
    ~Manager();

    bool enabled() const            { return config.serverBaseUrl.isNotEmpty(); }   // false = licensing off, everything unlocked
    bool unlocked() const           { return isUnlocked.load(); }                    // safe on the audio thread
    bool hasOwnActivation() const;   // this product (not a bundle partner) is activated here
    juce::String maskedKey() const;  // "ABCDE-*****-*****-67890"
    const Config& getConfig() const  { return config; }

    void refresh();                  // re-read the stored activation
    // Cheap check (message thread, e.g. a processor timer): re-reads the activation when its file was
    // created, changed or removed by another plug-in or window. At most once per minIntervalMs.
    bool refreshIfChanged (int minIntervalMs = 1000);

    Result activateBlocking (const juce::String& typedKey);
    Result deactivateBlocking();
    // Run on a background thread; the callback arrives on the message thread.
    void activate (const juce::String& typedKey, std::function<void (Result)> done);
    void deactivate (std::function<void (Result)> done);

    void setTransport (Transport t)  { transport = std::move (t); }

private:
    struct Stored { juce::String key, token, license, signature, machine, product; bool valid = false; };
    juce::File fileFor (const juce::String& product) const;
    Stored load (const juce::String& product) const;
    bool save (const Stored&) const;

    juce::String stamp() const;      // existence, time and size of the files that can unlock this product

    Config config;
    Transport transport;
    std::atomic<bool> isUnlocked { true };
    juce::CriticalSection lock;
    Stored own;
    juce::String lastStamp;
    std::atomic<juce::uint32> lastCheckMs { 0 };
    InFlight inFlight;
    juce::ThreadPool pool { 1 };
};

// One manager per plug-in binary.
Manager& shared (const juce::String& productId, const juce::StringArray& alsoUnlockedBy = {});
// Tests and the screenshot tool: replace the shared manager's configuration before any processor exists.
void setSharedConfigForTesting (const Config&);

} // namespace vocalyst::license
