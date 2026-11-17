# License activation

Vocalyst and Vocalyst Tune ship with activation built in but switched off. While
`SERVER_BASE_URL` in `Source/Core/License.h` is empty, the plug-ins run unlocked and never
contact a server.

## Going live

Edit the constants at the top of `Source/Core/License.h` and rebuild:

| Constant | Meaning |
| --- | --- |
| `SERVER_BASE_URL` | `https://...` base of the license server, no trailing slash |
| `PRODUCT_ID` | product id for Vocalyst (`vocalyst`) |
| `PRODUCT_ID_TUNE` | product id for Vocalyst Tune (`vocalyst-tune`). A Vocalyst activation on the same computer also unlocks Tune |
| `PUBLIC_KEY_MODULUS_HEX` | RSA public modulus (hex) of the key that signs activation tokens |
| `PUBLIC_KEY_EXPONENT_HEX` | RSA public exponent (hex), normally `10001` |
| `SUPPORT_EMAIL` | address shown in error messages |

Leave `PUBLIC_KEY_MODULUS_HEX` empty only if the server returns opaque tokens. Then the token
is stored but not signature-checked, and anyone who can edit a file can unlock the plug-in.
Set it for a real launch.

Make a key pair and print the modulus:

```
openssl genrsa -out license-private.pem 2048
openssl rsa -in license-private.pem -noout -modulus | sed 's/Modulus=//'
```

The private key stays on the server. Never commit it.

## What the plug-in does

- **Not activated:** the editor shows an activation card and audio passes through unprocessed
  (time-aligned, never muted). Sessions load normally.
- **Activation** stores `license-<productId>.json` in the Vocalyst app-data folder
  (`~/Library/Application Support/Vocalyst`, `%APPDATA%\Vocalyst`, `~/.config/Vocalyst`). It is
  separate from `settings.xml`, so "Reset to defaults" does not remove it.
- **Every launch** re-checks the stored token offline: the signature, the product id, and that
  the machine id inside the token is this computer. A file copied from another computer does
  not unlock.
- **Machine id:** SHA-256 of the operating system's device identifier with a fixed salt. The raw
  identifier is never sent or stored.
- **Deactivate** (Settings > License) removes the local activation only after the server
  confirms, so a failed request cannot strand a seat.
- Network requests run on a background thread with a 10 second timeout. HTTPS only
  (`http://localhost` is accepted for development).

## Server contract

All bodies are JSON. The plug-in sends keys upper-cased with dashes (`XXXXX-XXXXX-XXXXX-XXXXX`).

### `POST {SERVER_BASE_URL}/api/activate`

Request: `{"key": "...", "machineId": "<64 hex chars>", "productId": "vocalyst"}`

| Status | Body | Plug-in shows |
| --- | --- | --- |
| 200 | `{"ok": true, "activationToken": "<token>"}` | activates |
| 409 | `{"ok": false, "error": "<text>"}` | the error text, then how to deactivate and the support address |
| 403 | anything | "That key isn't valid for this product." |
| other | `{"error": "<text>"}` optional | the error text, or a generic retry message |

Rules the server must follow:

- **Idempotent:** activating a key that is already active on the *same* `machineId` returns
  200 with a token again. Otherwise a reinstall locks the customer out with their own 409.
- **409** only when the key is active on a *different* machine.
- Rate-limit by IP and by key.

### Token format

A standard RS256 JSON Web Token (`header.payload.signature`, base64url, signed with
RSASSA-PKCS1-v1_5 and SHA-256). The payload must contain:

```json
{"key": "ABCDE-12345-FGHIJ-67890", "machineId": "<same as request>", "productId": "vocalyst"}
```

Any JWT library produces this (`jsonwebtoken` in Node: `jwt.sign(payload, privateKey, {algorithm: "RS256"})`).
Do not add an expiry the plug-in must honour: tokens are valid offline for as long as the file exists.

### `POST {SERVER_BASE_URL}/api/deactivate`

Request: `{"key": "...", "machineId": "...", "productId": "...", "activationToken": "..."}`

Return 200 when the seat is freed. 404 or 410 mean "no such activation" and are also treated as
success locally. Verify `activationToken` so that knowing a key alone is not enough to
deactivate someone else's computer.

## Known trade-off

Tokens never expire, so a customer could back up the license file, deactivate, and restore the
file to keep the old computer working. Closing that hole needs tokens with an expiry and a
periodic online refresh, which was deliberately left out so the plug-in works fully offline.

## Tests

`VocalystTests` covers the whole flow against a fake server with real signatures: key
normalisation, machine id hashing, token verification and tampering, every status code,
offline relaunch, deactivate online and offline, copied and hand-written license files.
