# Vocalyst to-do

Collected for the next build session. Nothing here is started yet.

## 1. Turn on license activation (plug-in locked until activated)

Activation code already exists in `Source/Core/License.*` but is switched off. Going live:

- [ ] `SERVER_BASE_URL = "https://anymeans-store.selfiat-marketing.workers.dev"`
- [ ] `PRODUCT_ID = "prod_Ve87yi93nh2Rth"` (Vocalyst). A key unlocks only its own package.
- [ ] 403: show the server's error text (today it shows a fixed "That key isn't valid for this product.").
- [ ] Token check: the server's `activationToken` is a 64-character hex HMAC-SHA256 of key + machine ID,
      signed with a server-only secret. Do NOT verify it offline. Store it after a successful activation and
      treat a stored token whose saved machine ID matches this computer as activated. The server re-checks the
      key on activate and deactivate. Remove the RS256/public-key verification (`PUBLIC_KEY_*`) and its tests,
      and accept only a 64-hex-char token from the server.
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
