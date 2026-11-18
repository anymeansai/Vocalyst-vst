#pragma once
#include <cstddef>
#include <cstdint>

// Ed25519 signatures (RFC 8032) and SHA-512, self-contained.
// The arithmetic follows TweetNaCl (public domain, Bernstein et al.), rewritten without undefined
// shifts of negative numbers, plus the RFC 8032 check that S < L.
namespace vocalyst::crypto
{

void sha512 (const void* data, size_t size, uint8_t out[64]);

// True when sig is a valid signature of msg under publicKey.
bool ed25519Verify (const uint8_t sig[64], const void* msg, size_t size, const uint8_t publicKey[32]);

// Signing, for tests and tools only: the plug-ins never hold a private key.
void ed25519PublicKey (const uint8_t seed[32], uint8_t publicKey[32]);
void ed25519Sign (const uint8_t seed[32], const void* msg, size_t size, uint8_t sig[64]);

} // namespace vocalyst::crypto
