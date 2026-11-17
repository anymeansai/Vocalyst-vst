#include "License.h"
#include "SharedKey.h"
#include <juce_cryptography/juce_cryptography.h>

namespace vocalyst::license
{

//==============================================================================
Config Config::forProduct (const juce::String& product, const juce::StringArray& partners)
{
    Config c;
    c.serverBaseUrl = juce::String (SERVER_BASE_URL).trim().trimCharactersAtEnd ("/");
    c.productId = product;
    c.alsoUnlockedBy = partners;
    c.publicKeyModulusHex = PUBLIC_KEY_MODULUS_HEX;
    c.publicKeyExponentHex = PUBLIC_KEY_EXPONENT_HEX;
    c.supportEmail = SUPPORT_EMAIL;
    c.directory = sharedkey::vocalystDataDirectory();
    return c;
}

juce::String machineId()
{
    static const juce::String id = []
    {
        auto raw = juce::SystemStats::getUniqueDeviceID();
        if (raw.isEmpty()) raw = juce::SystemStats::getComputerName() + "|" + juce::SystemStats::getOperatingSystemName();
        const juce::String salted = "vocalyst-machine-v1:" + raw;
        return juce::SHA256 (salted.toRawUTF8(), salted.getNumBytesAsUTF8()).toHexString().toLowerCase();
    }();
    return id;
}

juce::String normaliseKey (const juce::String& typed)
{
    const auto raw = typed.toUpperCase().retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
    if (raw.length() != 20) return {};
    if (typed.trim().removeCharacters (" -\t").length() != 20) return {};   // stray punctuation is not silently dropped
    return raw.substring (0, 5) + "-" + raw.substring (5, 10) + "-" + raw.substring (10, 15) + "-" + raw.substring (15, 20);
}

//==============================================================================
static juce::MemoryBlock base64UrlDecode (juce::String s)
{
    s = s.replaceCharacter ('-', '+').replaceCharacter ('_', '/');
    while (s.length() % 4 != 0) s << "=";
    juce::MemoryOutputStream out;
    if (! juce::Base64::convertFromBase64 (out, s)) return {};
    return out.getMemoryBlock();
}

// RSASSA-PKCS1-v1_5 with SHA-256: the scheme every JWT library calls RS256.
static bool verifyRs256 (const juce::String& signingInput, const juce::MemoryBlock& signature,
                         const juce::String& modulusHex, const juce::String& exponentHex)
{
    juce::BigInteger n, e;
    n.parseString (modulusHex.removeCharacters (" :\n\r\t"), 16);
    e.parseString (exponentHex.removeCharacters (" :\n\r\t"), 16);
    if (n.isZero() || e.isZero()) return false;
    const int k = (n.getHighestBit() + 8) / 8;                      // modulus length in bytes
    if (k < 62 || (int) signature.getSize() != k) return false;

    // big-endian signature bytes -> integer
    juce::MemoryBlock le (signature.getSize());
    for (size_t i = 0; i < signature.getSize(); ++i) le[i] = signature[signature.getSize() - 1 - i];
    juce::BigInteger s;
    s.loadFromMemoryBlock (le);
    if (s.compare (n) >= 0) return false;
    s.exponentModulo (e, n);

    // integer -> big-endian encoded message of k bytes
    const auto mLe = s.toMemoryBlock();
    if ((int) mLe.getSize() > k) return false;
    std::vector<juce::uint8> em ((size_t) k, 0);
    for (size_t i = 0; i < mLe.getSize(); ++i) em[(size_t) k - 1 - i] = (juce::uint8) mLe[i];

    static const juce::uint8 digestInfo[19] = { 0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0x04, 0x20 };
    const juce::SHA256 hash (signingInput.toRawUTF8(), signingInput.getNumBytesAsUTF8());
    const auto digest = hash.getRawData();
    if (digest.getSize() != 32) return false;

    std::vector<juce::uint8> expected ((size_t) k, 0xff);
    expected[0] = 0x00; expected[1] = 0x01;
    const size_t tail = 19 + 32;
    expected[(size_t) k - tail - 1] = 0x00;
    for (size_t i = 0; i < 19; ++i) expected[(size_t) k - tail + i] = digestInfo[i];
    for (size_t i = 0; i < 32; ++i) expected[(size_t) k - 32 + i] = (juce::uint8) digest[i];

    juce::uint8 diff = 0;
    for (size_t i = 0; i < (size_t) k; ++i) diff = (juce::uint8) (diff | (em[i] ^ expected[i]));
    return diff == 0;
}

bool verifyToken (const juce::String& token, const juce::String& modulusHex, const juce::String& exponentHex,
                  const juce::String& expectedMachineId, const juce::String& expectedProductId)
{
    juce::StringArray parts;
    parts.addTokens (token.trim(), ".", "");
    if (parts.size() != 3) return false;
    if (! verifyRs256 (parts[0] + "." + parts[1], base64UrlDecode (parts[2]), modulusHex, exponentHex)) return false;
    const auto payload = juce::JSON::parse (base64UrlDecode (parts[1]).toString());
    if (! payload.isObject()) return false;
    return payload["machineId"].toString() == expectedMachineId
        && payload["productId"].toString() == expectedProductId;
}

Response httpPostJson (const juce::String& url, const juce::String& jsonBody)
{
    const bool secure = url.startsWithIgnoreCase ("https://");
    const bool local = url.startsWithIgnoreCase ("http://localhost") || url.startsWithIgnoreCase ("http://127.0.0.1");
    if (! secure && ! local) return {};
    int status = 0;
    auto stream = juce::URL (url).withPOSTData (jsonBody).createInputStream (
        juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inPostData)
            .withExtraHeaders ("Content-Type: application/json\r\nAccept: application/json")
            .withConnectionTimeoutMs (10000)
            .withStatusCode (&status)
            .withNumRedirectsToFollow (3)
            .withHttpRequestCmd ("POST"));
    if (stream == nullptr) return {};
    Response r;
    r.body = stream->readEntireStreamAsString();
    r.status = status;
    return r;
}

//==============================================================================
static juce::String errorTextOf (const juce::var& json)
{
    if (! json.isObject()) return {};
    for (const char* field : { "error", "message" })
    {
        const auto v = json[field];
        if (v.isString() && v.toString().trim().isNotEmpty()) return v.toString().trim();
    }
    return {};
}

static juce::String toJson (std::initializer_list<std::pair<const char*, juce::String>> fields)
{
    auto* obj = new juce::DynamicObject();
    for (auto& f : fields) obj->setProperty (f.first, f.second);
    return juce::JSON::toString (juce::var (obj), true);
}

Manager::Manager (Config c) : config (std::move (c)), transport (httpPostJson)
{
    refresh();
}

Manager::~Manager()
{
    pool.removeAllJobs (true, 12000);
}

juce::File Manager::fileFor (const juce::String& product) const
{
    return config.directory.getChildFile ("license-" + juce::File::createLegalFileName (product) + ".json");
}

Manager::Stored Manager::load (const juce::String& product) const
{
    Stored s;
    const auto f = fileFor (product);
    if (! f.existsAsFile()) return s;
    const auto json = juce::JSON::parse (f.loadFileAsString());
    if (! json.isObject()) return s;
    s.key = json["key"].toString();
    s.token = json["token"].toString();
    s.machine = json["machineId"].toString();
    s.product = product;
    // bound to this computer: a file copied from another machine (or by Migration Assistant) does not unlock
    s.valid = s.token.isNotEmpty() && s.key.isNotEmpty() && s.machine == machineId();
    if (s.valid && config.publicKeyModulusHex.isNotEmpty())
        s.valid = verifyToken (s.token, config.publicKeyModulusHex, config.publicKeyExponentHex, machineId(), product);
    return s;
}

bool Manager::save (const Stored& s) const
{
    config.directory.createDirectory();
    return fileFor (s.product).replaceWithText (toJson ({ { "key", s.key }, { "token", s.token }, { "machineId", s.machine }, { "productId", s.product } }));
}

void Manager::refresh()
{
    if (! enabled()) { isUnlocked.store (true); return; }
    auto mine = load (config.productId);
    bool ok = mine.valid;
    for (auto& partner : config.alsoUnlockedBy)
        if (! ok) ok = load (partner).valid;
    {
        const juce::ScopedLock sl (lock);
        own = mine;
    }
    isUnlocked.store (ok);
}

bool Manager::hasOwnActivation() const
{
    const juce::ScopedLock sl (lock);
    return own.valid;
}

juce::String Manager::maskedKey() const
{
    const juce::ScopedLock sl (lock);
    if (! own.valid || own.key.length() < 23) return {};
    return own.key.substring (0, 5) + "-*****-*****-" + own.key.substring (18);
}

Result Manager::activateBlocking (const juce::String& typedKey)
{
    if (! enabled()) return { true, "No activation is needed." };
    const auto key = normaliseKey (typedKey);
    if (key.isEmpty()) return { false, "Enter the key as XXXXX-XXXXX-XXXXX-XXXXX." };

    const auto reply = transport (config.serverBaseUrl + "/api/activate",
                                  toJson ({ { "key", key }, { "machineId", machineId() }, { "productId", config.productId } }));
    if (reply.status == 0)
        return { false, juce::String::fromUTF8 ("Couldn't reach the server \xe2\x80\x94 check your connection and try again.") };

    const auto json = juce::JSON::parse (reply.body);
    const auto serverText = errorTextOf (json);

    if (reply.status == 200 && json.isObject() && (bool) json["ok"] && json["activationToken"].toString().isNotEmpty())
    {
        Stored s;
        s.key = key; s.token = json["activationToken"].toString(); s.machine = machineId(); s.product = config.productId; s.valid = true;
        if (config.publicKeyModulusHex.isNotEmpty()
            && ! verifyToken (s.token, config.publicKeyModulusHex, config.publicKeyExponentHex, machineId(), config.productId))
            return { false, "The server's reply could not be verified. Please contact " + config.supportEmail + "." };
        if (! save (s))
            return { false, "The activation could not be saved on this computer. Check that your user folder is writable and try again." };
        refresh();
        return { true, "Activated. Thank you!" };
    }
    if (reply.status == 409)
        return { false, (serverText.isNotEmpty() ? serverText : juce::String ("This key is already active on another computer."))
                        + " Deactivate it on the old computer first, or contact " + config.supportEmail + "." };
    if (reply.status == 403)
        return { false, "That key isn't valid for this product." };
    if (serverText.isNotEmpty()) return { false, serverText };
    return { false, "Something went wrong (error " + juce::String (reply.status) + "). Please try again." };
}

Result Manager::deactivateBlocking()
{
    Stored mine;
    {
        const juce::ScopedLock sl (lock);
        mine = own;
    }
    if (! enabled() || ! mine.valid) return { false, "This computer has no activation to remove." };

    const auto reply = transport (config.serverBaseUrl + "/api/deactivate",
                                  toJson ({ { "key", mine.key }, { "machineId", machineId() }, { "productId", config.productId }, { "activationToken", mine.token } }));
    if (reply.status == 0)   // keep the local activation: deleting it now would strand the seat on the server
        return { false, juce::String::fromUTF8 ("Couldn't reach the server \xe2\x80\x94 your activation is unchanged. Check your connection and try again.") };

    // 404 / 410: the server no longer knows this activation, so the local copy is stale either way
    if (reply.status == 200 || reply.status == 404 || reply.status == 410)
    {
        fileFor (config.productId).deleteFile();
        refresh();
        return { true, "Deactivated. You can now activate on another computer." };
    }
    const auto serverText = errorTextOf (juce::JSON::parse (reply.body));
    if (serverText.isNotEmpty()) return { false, serverText };
    return { false, "Something went wrong (error " + juce::String (reply.status) + "). Please try again." };
}

void Manager::activate (const juce::String& typedKey, std::function<void (Result)> done)
{
    pool.addJob ([this, typedKey, done = std::move (done)]
    {
        const auto r = activateBlocking (typedKey);
        juce::MessageManager::callAsync ([done, r] { if (done) done (r); });
    });
}

void Manager::deactivate (std::function<void (Result)> done)
{
    pool.addJob ([this, done = std::move (done)]
    {
        const auto r = deactivateBlocking();
        juce::MessageManager::callAsync ([done, r] { if (done) done (r); });
    });
}

//==============================================================================
static std::unique_ptr<Manager>& sharedSlot() { static std::unique_ptr<Manager> m; return m; }

Manager& shared (const juce::String& productId, const juce::StringArray& alsoUnlockedBy)
{
    auto& slot = sharedSlot();
    if (slot == nullptr) slot = std::make_unique<Manager> (Config::forProduct (productId, alsoUnlockedBy));
    return *slot;
}

void setSharedConfigForTesting (const Config& c)
{
    sharedSlot() = std::make_unique<Manager> (c);
}

} // namespace vocalyst::license
