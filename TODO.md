# Vocalyst to-do

Collected for the next build session. Nothing here is started yet.

## 1. Turn on license activation (plug-in locked until activated)

Activation code already exists in `Source/Core/License.*` but is switched off. Going live:

- [ ] `SERVER_BASE_URL = "https://anymeans-store.selfiat-marketing.workers.dev"`
- [ ] `PRODUCT_ID = "prod_Ve87yi93nh2Rth"` (Vocalyst). A key unlocks only its own package.
- [ ] 403: show the server's error text (today it shows a fixed "That key isn't valid for this product.").
- [ ] Token check (updated by Nova, supersedes the HMAC note): the Worker returns a signed license in the
      "AMLIC1" format with a top-level Ed25519 signature. Verify it offline with this public key:
      `7acdbd078095b8d36a9c91dfaa2166c820fbb382bc71d8659bfd1153231e2307` (32 bytes hex, Ed25519).
      Replace the RS256/JWT check (`PUBLIC_KEY_MODULUS_HEX` etc.) and its tests. JUCE has no Ed25519, so vendor
      a small public-domain verifier (e.g. Monocypher or TweetNaCl, verify only).
      NEEDED FIRST: the exact AMLIC1 layout (fields, encoding, which bytes are signed). That spec is not in this
      repo; ask Nova (the user's other AI) for it, plus one real example token.
- [ ] Test key for live testing: `AF8JB-EA2A0-X5ZPJ-N6W6C` (live in KV). Deactivate after each test so it keeps
      its slots. The build container can't reach the Worker yet (network policy blocks
      `anymeans-store.selfiat-marketing.workers.dev`); that host needs allowing for the live test.
- [ ] Keys allow 2 machines each (server-side). 409 = both slots used: keep showing the server text, and change
      the hint to "deactivate on one of your other computers or contact support@anymeansaudio.com".
- [ ] Vocalyst Tune licensing: TBD (separate product or included with Vocalyst). Until decided, leave
      the current behaviour (a Vocalyst key also unlocks Tune).
- [ ] Test the full flow against the live server: activate, 409 (other machine), 403 (wrong key),
      offline retry, deactivate, re-activate on a second machine.

Rest of the spec (already built, keep as is): key window on first run (XXXXX-XXXXX-XXXXX-XXXXX), SHA-256 hashed
machine ID, POST `{key, machineId, productId}` to `/api/activate`, save token + key and run offline after,
409 shows server text plus "deactivate on the old computer or contact support@anymeansaudio.com",
"Couldn't reach the server — check your connection and try again." with retry, Deactivate in Settings posts
`{key, machineId}` to `/api/deactivate` and removes the local token.

## 2. Formant engine review

- [ ] Run the independent code review of `Source/DSP/FormantShifter.*` (last attempt stopped on the usage limit).

## 3. Release

- [ ] Publish v1.3.0 (Vocalyst Tune, Modern engine, closed-source license) once the list above is done.
