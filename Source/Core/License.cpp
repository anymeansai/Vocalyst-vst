#include "License.h"
#include "SharedKey.h"
#include "Ed25519.h"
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
    c.publicKeyHex = PUBLIC_KEY_HEX;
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
static bool hexToBytes (const juce::String& hex, juce::uint8* out, int numBytes)
{
    const auto h = hex.trim().toLowerCase();
    if (h.length() != numBytes * 2 || ! h.containsOnly ("0123456789abcdef")) return false;
    for (int i = 0; i < numBytes; ++i) out[i] = (juce::uint8) h.substring (2 * i, 2 * i + 2).getHexValue32();
    return true;
}

static juce::StringArray splitKeepingEmpty (const juce::String& s, juce::juce_wchar sep)
{
    juce::StringArray parts;
    int start = 0;
    for (;;)
    {
        const int i = s.indexOfChar (start, sep);
        if (i < 0) { parts.add (s.substring (start)); return parts; }
        parts.add (s.substring (start, i));
        start = i + 1;
    }
}

bool verifyLicense (const juce::String& license, const juce::String& signatureBase64, const juce::String& publicKeyHex,
                    const juce::StringArray& acceptedProducts, const juce::String& expectedKey, const juce::String& expectedMachineId)
{
    juce::uint8 pk[32];
    if (! hexToBytes (publicKeyHex, pk, 32)) return false;

    juce::MemoryOutputStream sigBytes;
    if (! juce::Base64::convertFromBase64 (sigBytes, signatureBase64.trim()) || sigBytes.getDataSize() != 64) return false;
    if (! crypto::ed25519Verify (static_cast<const juce::uint8*> (sigBytes.getData()), license.toRawUTF8(), license.getNumBytesAsUTF8(), pk))
        return false;

    const auto f = splitKeepingEmpty (license, '|');
    const auto key = normaliseKey (expectedKey).removeCharacters ("-");
    return f.size() == 5
        && f[0] == "AMLIC1"
        && acceptedProducts.contains (f[1])
        && key.isNotEmpty() && f[2] == key
        && expectedMachineId.isNotEmpty() && f[3].equalsIgnoreCase (expectedMachineId)
        && f[4].isNotEmpty();
}

void InFlight::cancel()
{
    const std::lock_guard<std::mutex> g (mutex);
    cancelled = true;
    if (stream != nullptr) stream->cancel();
}

Response httpPostJson (const juce::String& url, const juce::String& jsonBody, InFlight* registry)
{
    const bool secure = url.startsWithIgnoreCase ("https://");
    const bool local = url.startsWithIgnoreCase ("http://localhost") || url.startsWithIgnoreCase ("http://127.0.0.1");
    if (! secure && ! local) return {};

    juce::WebInputStream ws (juce::URL (url).withPOSTData (jsonBody), true);
    ws.withExtraHeaders ("Content-Type: application/json\r\nAccept: application/json")
      .withConnectionTimeout (10000)
      .withNumRedirectsToFollow (3);
    if (registry != nullptr)
    {
        const std::lock_guard<std::mutex> g (registry->mutex);
        if (registry->cancelled) return {};
        registry->stream = &ws;
    }
    Response r;
    if (ws.connect (nullptr))
    {
        r.status = ws.getStatusCode();
        if (! ws.isError()) r.body = ws.readEntireStreamAsString();
    }
    else r.status = ws.getStatusCode();   // 0 when nothing answered
    if (registry != nullptr)
    {
        const std::lock_guard<std::mutex> g (registry->mutex);
        registry->stream = nullptr;
    }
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

Manager::Manager (Config c) : config (std::move (c))
{
    transport = [this] (const juce::String& url, const juce::String& body) { return httpPostJson (url, body, &inFlight); };
    refresh();
}

Manager::~Manager()
{
    // never hang (or kill a thread) at host quit or plug-in unload because the network is slow:
    // a request in flight is cancelled and returns at once
    inFlight.cancel();
    pool.removeAllJobs (true, 3000);
}

juce::String Manager::stamp() const
{
    juce::StringArray products (config.productId);
    products.addArray (config.alsoUnlockedBy);
    juce::String s;
    for (auto& p : products)
    {
        const auto f = fileFor (p);
        s << (f.existsAsFile() ? juce::String (f.getLastModificationTime().toMilliseconds()) + ":" + juce::String (f.getSize()) : juce::String ("-")) << ";";
    }
    return s;
}

bool Manager::refreshIfChanged (int minIntervalMs)
{
    if (! enabled()) return false;
    const auto nowMs = juce::Time::getMillisecondCounter();
    if (minIntervalMs > 0 && nowMs - lastCheckMs.load() < (juce::uint32) minIntervalMs) return false;
    lastCheckMs.store (nowMs);
    const auto s = stamp();
    {
        const juce::ScopedLock sl (lock);
        if (s == lastStamp) return false;
    }
    refresh();
    return true;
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
    s.token = json["activationToken"].toString();
    s.license = json["license"].toString();
    s.signature = json["signature"].toString();
    s.machine = json["machineId"].toString();
    s.product = product;
    // bound to this computer: a file copied from another machine (or by Migration Assistant) does not unlock,
    // and the licence must carry the server's signature (a hand-written file does not unlock either)
    s.valid = s.key.isNotEmpty() && s.machine == machineId()
           && verifyLicense (s.license, s.signature, config.publicKeyHex, { product }, s.key, s.machine);
    return s;
}

bool Manager::save (const Stored& s) const
{
    config.directory.createDirectory();
    return fileFor (s.product).replaceWithText (toJson ({ { "key", s.key }, { "activationToken", s.token }, { "license", s.license },
                                                          { "signature", s.signature }, { "machineId", s.machine }, { "productId", s.product } }));
}

void Manager::refresh()
{
    if (! enabled()) { isUnlocked.store (true); return; }
    const auto s = stamp();   // taken first: a change after this point is caught by the next check
    auto mine = load (config.productId);
    bool ok = mine.valid;
    for (auto& partner : config.alsoUnlockedBy)
        if (! ok) ok = load (partner).valid;
    {
        const juce::ScopedLock sl (lock);
        own = mine;
        lastStamp = s;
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

    if (reply.status == 200 && json.isObject() && (bool) json["ok"])
    {
        Stored s;
        s.key = key; s.machine = machineId(); s.product = config.productId;
        s.token = json["activationToken"].toString();
        s.license = json["license"].toString();
        s.signature = json["signature"].toString();
        if (! verifyLicense (s.license, s.signature, config.publicKeyHex, { config.productId }, s.key, s.machine))
            return { false, "The server's reply could not be verified. Please try again, or contact " + config.supportEmail + "." };
        s.valid = true;
        if (! save (s))
            return { false, "The activation could not be saved on this computer. Check that your user folder is writable and try again." };
        refresh();
        return { true, "Activated. Thank you!" };
    }
    if (reply.status == 409)   // every machine slot of this key is taken
        return { false, (serverText.isNotEmpty() ? serverText : juce::String ("This key is already active on other computers."))
                        + " Deactivate it on one of them first, or contact " + config.supportEmail + "." };
    if (reply.status == 403)   // invalid key, or a key for another plug-in
        return { false, serverText.isNotEmpty() ? serverText : juce::String ("That key isn't valid for this product.") };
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
                                  toJson ({ { "key", mine.key }, { "machineId", machineId() } }));
    if (reply.status == 0)   // keep the local activation: deleting it now would strand the seat on the server
        return { false, juce::String::fromUTF8 ("Couldn't reach the server \xe2\x80\x94 your activation is unchanged. Check your connection and try again.") };

    const auto json = juce::JSON::parse (reply.body);
    const auto code = json.isObject() ? json["code"].toString() : juce::String();
    // Freed: the server confirms, or it already holds no seat for this computer (a reply lost after
    // an earlier deactivation, or the other Vocalyst plug-in deactivated first). Anything else,
    // including a 404 from a wrong address, keeps the local activation.
    const bool freed = (reply.status == 200 && json.isObject() && (bool) json["ok"])
                    || (reply.status == 403 && (code == "not_active_here" || code == "unknown_key"))
                    || reply.status == 410;
    if (freed)
    {
        const auto file = fileFor (config.productId);
        file.deleteFile();
        refresh();
        if (file.existsAsFile())
            return { false, "Deactivated on the server, but " + file.getFullPathName() + " could not be removed. Delete it by hand." };
        return { true, "Deactivated. You can now activate on another computer." };
    }
    refresh();   // the file may have changed under us (another plug-in)
    const auto serverText = errorTextOf (json);
    if (serverText.isNotEmpty()) return { false, serverText };
    return { false, "Something went wrong (error " + juce::String (reply.status) + "). Please try again." };
}

void Manager::activate (const juce::String& typedKey, std::function<void (Result)> done)
{
    pool.addJob ([this, typedKey, cb = std::move (done)]
    {
        const auto result = activateBlocking (typedKey);
        juce::MessageManager::callAsync ([cb, result] { if (cb) cb (result); });
    });
}

void Manager::deactivate (std::function<void (Result)> done)
{
    pool.addJob ([this, cb = std::move (done)]
    {
        const auto result = deactivateBlocking();
        juce::MessageManager::callAsync ([cb, result] { if (cb) cb (result); });
    });
}

//==============================================================================
static std::unique_ptr<Manager>& sharedSlot() { static std::unique_ptr<Manager> m; return m; }

Manager& shared (const juce::String& productId, const juce::StringArray& alsoUnlockedBy)
{
    machineId();   // its cached value is created first, so it outlives the shared manager
    auto& slot = sharedSlot();
    if (slot == nullptr) slot = std::make_unique<Manager> (Config::forProduct (productId, alsoUnlockedBy));
    return *slot;
}

void setSharedConfigForTesting (const Config& c)
{
    machineId();
    sharedSlot() = std::make_unique<Manager> (c);
}

} // namespace vocalyst::license
