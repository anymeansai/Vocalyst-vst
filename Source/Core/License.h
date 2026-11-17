#pragma once
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <atomic>
#include <functional>

namespace vocalyst::license
{

//==============================================================================
// LAUNCH CONSTANTS: swap these when the store goes live (see docs/LICENSING.md).
// While SERVER_BASE_URL is empty, licensing is switched off and the plug-ins run unlocked.
inline constexpr const char* SERVER_BASE_URL         = "";                 // e.g. "https://license.example.com"
inline constexpr const char* PRODUCT_ID              = "vocalyst";         // Vocalyst
inline constexpr const char* PRODUCT_ID_TUNE         = "vocalyst-tune";    // Vocalyst Tune (also unlocked by a Vocalyst activation)
// RSA public key that signs activation tokens (hex). Empty modulus = tokens are stored but not signature-checked.
inline constexpr const char* PUBLIC_KEY_MODULUS_HEX  = "";
inline constexpr const char* PUBLIC_KEY_EXPONENT_HEX = "10001";
inline constexpr const char* SUPPORT_EMAIL           = "support@anymeansaudio.com";
//==============================================================================

struct Config
{
    juce::String serverBaseUrl, productId;
    juce::StringArray alsoUnlockedBy;          // other products whose activation on this computer unlocks this one
    juce::String publicKeyModulusHex, publicKeyExponentHex, supportEmail;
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
// Token = RS256 JWT (header.payload.signature) whose payload carries "machineId" and "productId".
bool verifyToken (const juce::String& token, const juce::String& modulusHex, const juce::String& exponentHex,
                  const juce::String& expectedMachineId, const juce::String& expectedProductId);
// Blocking HTTPS POST with a JSON body. Only https:// (or http://localhost for development) is allowed.
Response httpPostJson (const juce::String& url, const juce::String& jsonBody);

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

    void refresh();                  // re-read the stored activation (another plug-in window may have changed it)

    Result activateBlocking (const juce::String& typedKey);
    Result deactivateBlocking();
    // Run on a background thread; the callback arrives on the message thread.
    void activate (const juce::String& typedKey, std::function<void (Result)> done);
    void deactivate (std::function<void (Result)> done);

    void setTransport (Transport t)  { transport = std::move (t); }

private:
    struct Stored { juce::String key, token, machine, product; bool valid = false; };
    juce::File fileFor (const juce::String& product) const;
    Stored load (const juce::String& product) const;
    bool save (const Stored&) const;

    Config config;
    Transport transport;
    std::atomic<bool> isUnlocked { true };
    juce::CriticalSection lock;
    Stored own;
    juce::ThreadPool pool { 1 };
};

// One manager per plug-in binary.
Manager& shared (const juce::String& productId, const juce::StringArray& alsoUnlockedBy = {});
// Tests and the screenshot tool: replace the shared manager's configuration before any processor exists.
void setSharedConfigForTesting (const Config&);

} // namespace vocalyst::license
