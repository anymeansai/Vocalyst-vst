# License activation

Vocalyst is sold through the AnyMeans store. Until a key is activated on a computer, the
plug-ins show an activation window and pass audio through unprocessed.

## Constants (`Source/Core/License.h`)

| Constant | Value |
| --- | --- |
| `SERVER_BASE_URL` | `https://anymeans-store.selfiat-marketing.workers.dev` (empty = licensing off, everything unlocked) |
| `PRODUCT_ID` | `prod_Ve87yi93nh2Rth` (Vocalyst) |
| `PUBLIC_KEY_HEX` | `7acdbd078095b8d36a9c91dfaa2166c820fbb382bc71d8659bfd1153231e2307` (Ed25519, raw 32 bytes) |
| `SUPPORT_EMAIL` | `support@anymeansaudio.com` |

Vocalyst Tune has no store product yet (TBD). For now it activates with a Vocalyst key and shares
Vocalyst's activation on the same computer: activating or deactivating in either plug-in does both.

## What the plug-in does

- **Not activated:** the editor shows the activation window and audio passes through unprocessed
  (time-aligned, never muted). Sessions load normally. The user can always retry.
- **Activate:** `POST /api/activate` with `{"key", "machineId", "productId"}`. The key is sent
  upper-cased with dashes.
- **On 200** the reply carries `activationToken`, `license` and `signature`. The plug-in verifies
  the licence (below) before saving key, token, licence and signature to
  `license-<productId>.json` in the Vocalyst app-data folder
  (`~/Library/Application Support/Vocalyst`, `%APPDATA%\Vocalyst`, `~/.config/Vocalyst`). It is
  separate from `settings.xml`, so "Reset to defaults" does not remove it. After that the
  plug-in never needs the network again.
- **409** (every machine slot of the key is taken; keys allow 2 computers): the server's text, then
  "Deactivate it on one of them first, or contact support@anymeansaudio.com."
- **403** (invalid key, or a key for another plug-in): the server's text.
- **No answer:** "Couldn't reach the server — check your connection and try again."
- **Deactivate** (Settings > License): `POST /api/deactivate` with `{"key", "machineId"}`. The local
  activation is deleted only after the server confirms (200, or 404/410 when it no longer knows
  it), so a failed request cannot strand a seat.
- **Machine id:** SHA-256 of the operating system's device identifier with a fixed salt. The raw
  identifier is never sent or stored.
- Requests run on a background thread with a 10 second timeout. HTTPS only (`http://localhost` is
  accepted for development).

## Signed licence (AMLIC1)

```
license   = AMLIC1|<productId>|<KEY: 20 chars, upper-case, no dashes>|<machineId>|<ISO 8601 signing time>
signature = base64( Ed25519 signature over the UTF-8 bytes of license )
```

Checked offline on every launch. The plug-in is activated only when all hold:

1. the signature verifies with `PUBLIC_KEY_HEX`,
2. there are exactly 5 fields and the first is `AMLIC1`,
3. the product is one this plug-in accepts (Vocalyst: its own),
4. the key matches the stored key,
5. the machine id matches this computer.

A file copied from another computer, a hand-edited file, or a licence for another package does
not unlock. The Ed25519 and SHA-512 code is in `Source/Core/Ed25519.*` (TweetNaCl arithmetic,
public domain), checked in the tests against RFC 8032, FIPS 180-4 and a real licence signed by
the live store.

## Testing against the live store

The AnyMeans Store connector has `test_activate` / `test_deactivate` for AnyMeans test keys
(buyer support@anymeansaudio.com). Always deactivate after a test so the key keeps its slots.
