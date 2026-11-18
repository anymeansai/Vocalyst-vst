# Vocalyst to-do

Collected for the next build session. Nothing here is started yet.

## 1. Turn on license activation (plug-in locked until activated)

Activation code already exists in `Source/Core/License.*` but is switched off. Going live:

- [ ] `SERVER_BASE_URL = "https://anymeans-store.selfiat-marketing.workers.dev"`
- [ ] `PRODUCT_ID = "prod_Ve87yi93nh2Rth"` (Vocalyst). A key unlocks only its own package.
- [ ] 403: show the server's error text (today it shows a fixed "That key isn't valid for this product.").
- [ ] Check what `activationToken` the server returns. The plug-in currently expects a signed RS256 token and
      checks it with a public key (`PUBLIC_KEY_MODULUS_HEX`). Either get that public key from the server, or
      change the check to match the server's token. Without one of these, activation can't be verified offline.
- [ ] Vocalyst Tune has no product ID in the store list. Decide: sold separately (needs its own ID) or
      included with Vocalyst (current behaviour: a Vocalyst key also unlocks Tune).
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
