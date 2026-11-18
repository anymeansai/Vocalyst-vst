#include "Ed25519.h"
#include <cstring>
#include <vector>

namespace vocalyst::crypto
{

namespace
{
using u8 = uint8_t;
using u64 = uint64_t;
using i64 = int64_t;

//==============================================================================
// SHA-512 (FIPS 180-4)
constexpr u64 K[80] = {
    0x428a2f98d728ae22ULL, 0x7137449123ef65cdULL, 0xb5c0fbcfec4d3b2fULL, 0xe9b5dba58189dbbcULL, 0x3956c25bf348b538ULL, 0x59f111f1b605d019ULL, 0x923f82a4af194f9bULL, 0xab1c5ed5da6d8118ULL,
    0xd807aa98a3030242ULL, 0x12835b0145706fbeULL, 0x243185be4ee4b28cULL, 0x550c7dc3d5ffb4e2ULL, 0x72be5d74f27b896fULL, 0x80deb1fe3b1696b1ULL, 0x9bdc06a725c71235ULL, 0xc19bf174cf692694ULL,
    0xe49b69c19ef14ad2ULL, 0xefbe4786384f25e3ULL, 0x0fc19dc68b8cd5b5ULL, 0x240ca1cc77ac9c65ULL, 0x2de92c6f592b0275ULL, 0x4a7484aa6ea6e483ULL, 0x5cb0a9dcbd41fbd4ULL, 0x76f988da831153b5ULL,
    0x983e5152ee66dfabULL, 0xa831c66d2db43210ULL, 0xb00327c898fb213fULL, 0xbf597fc7beef0ee4ULL, 0xc6e00bf33da88fc2ULL, 0xd5a79147930aa725ULL, 0x06ca6351e003826fULL, 0x142929670a0e6e70ULL,
    0x27b70a8546d22ffcULL, 0x2e1b21385c26c926ULL, 0x4d2c6dfc5ac42aedULL, 0x53380d139d95b3dfULL, 0x650a73548baf63deULL, 0x766a0abb3c77b2a8ULL, 0x81c2c92e47edaee6ULL, 0x92722c851482353bULL,
    0xa2bfe8a14cf10364ULL, 0xa81a664bbc423001ULL, 0xc24b8b70d0f89791ULL, 0xc76c51a30654be30ULL, 0xd192e819d6ef5218ULL, 0xd69906245565a910ULL, 0xf40e35855771202aULL, 0x106aa07032bbd1b8ULL,
    0x19a4c116b8d2d0c8ULL, 0x1e376c085141ab53ULL, 0x2748774cdf8eeb99ULL, 0x34b0bcb5e19b48a8ULL, 0x391c0cb3c5c95a63ULL, 0x4ed8aa4ae3418acbULL, 0x5b9cca4f7763e373ULL, 0x682e6ff3d6b2b8a3ULL,
    0x748f82ee5defb2fcULL, 0x78a5636f43172f60ULL, 0x84c87814a1f0ab72ULL, 0x8cc702081a6439ecULL, 0x90befffa23631e28ULL, 0xa4506cebde82bde9ULL, 0xbef9a3f7b2c67915ULL, 0xc67178f2e372532bULL,
    0xca273eceea26619cULL, 0xd186b8c721c0c207ULL, 0xeada7dd6cde0eb1eULL, 0xf57d4f7fee6ed178ULL, 0x06f067aa72176fbaULL, 0x0a637dc5a2c898a6ULL, 0x113f9804bef90daeULL, 0x1b710b35131c471bULL,
    0x28db77f523047d84ULL, 0x32caab7b40c72493ULL, 0x3c9ebe0a15c9bebcULL, 0x431d67c49c100d4cULL, 0x4cc5d4becb3e42b6ULL, 0x597f299cfc657e2aULL, 0x5fcb6fab3ad6faecULL, 0x6c44198c4a475817ULL };

inline u64 rotr (u64 x, int c) { return (x >> c) | (x << (64 - c)); }

void sha512Block (u64 h[8], const u8* p)
{
    u64 w[80];
    for (int i = 0; i < 16; ++i)
    {
        u64 v = 0;
        for (int b = 0; b < 8; ++b) v = (v << 8) | p[8 * i + b];
        w[i] = v;
    }
    for (int i = 16; i < 80; ++i)
    {
        const u64 s0 = rotr (w[i - 15], 1) ^ rotr (w[i - 15], 8) ^ (w[i - 15] >> 7);
        const u64 s1 = rotr (w[i - 2], 19) ^ rotr (w[i - 2], 61) ^ (w[i - 2] >> 6);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    u64 a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
    for (int i = 0; i < 80; ++i)
    {
        const u64 t1 = hh + (rotr (e, 14) ^ rotr (e, 18) ^ rotr (e, 41)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
        const u64 t2 = (rotr (a, 28) ^ rotr (a, 34) ^ rotr (a, 39)) + ((a & b) ^ (a & c) ^ (b & c));
        hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
}

//==============================================================================
// Field arithmetic mod 2^255 - 19: 16 limbs of 16 bits (TweetNaCl layout)
using gf = i64[16];

constexpr gf gf0 = {};
constexpr gf gf1 = { 1 };
constexpr gf D  = { 0x78a3, 0x1359, 0x4dca, 0x75eb, 0xd8ab, 0x4141, 0x0a4d, 0x0070, 0xe898, 0x7779, 0x4079, 0x8cc7, 0xfe73, 0x2b6f, 0x6cee, 0x5203 };
constexpr gf D2 = { 0xf159, 0x26b2, 0x9b94, 0xebd6, 0xb156, 0x8283, 0x149a, 0x00e0, 0xd130, 0xeef3, 0x80f2, 0x198e, 0xfce7, 0x56df, 0xd9dc, 0x2406 };
constexpr gf X  = { 0xd51a, 0x8f25, 0x2d60, 0xc956, 0xa7b2, 0x9525, 0xc760, 0x692c, 0xdc5c, 0xfdd6, 0xe231, 0xc0a4, 0x53fe, 0xcd6e, 0x36d3, 0x2169 };
constexpr gf Y  = { 0x6658, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666, 0x6666 };
constexpr gf I  = { 0xa0b0, 0x4a0e, 0x1b27, 0xc4ee, 0xe478, 0xad2f, 0x1806, 0x2f43, 0xd7a7, 0x3dfb, 0x0099, 0x2b4d, 0xdf0b, 0x4fc1, 0x2480, 0x2b83 };

void set (gf r, const gf a) { for (int i = 0; i < 16; ++i) r[i] = a[i]; }

void carry (gf o)
{
    for (int i = 0; i < 16; ++i)
    {
        o[i] += (i64) 1 << 16;
        const i64 c = o[i] >> 16;                                  // arithmetic shift (floor)
        if (i < 15) o[i + 1] += c - 1;
        else        o[0] += 38 * (c - 1);
        o[i] -= c * 65536;
    }
}

void select (gf p, gf q, int b)
{
    const i64 c = ~((i64) b - 1);
    for (int i = 0; i < 16; ++i) { const i64 t = c & (p[i] ^ q[i]); p[i] ^= t; q[i] ^= t; }
}

void pack25519 (u8* o, const gf n)
{
    gf m, t;
    set (t, n);
    carry (t); carry (t); carry (t);
    for (int j = 0; j < 2; ++j)
    {
        m[0] = t[0] - 0xffed;
        for (int i = 1; i < 15; ++i) { m[i] = t[i] - 0xffff - ((m[i - 1] >> 16) & 1); m[i - 1] &= 0xffff; }
        m[15] = t[15] - 0x7fff - ((m[14] >> 16) & 1);
        const int b = (int) ((m[15] >> 16) & 1);
        m[14] &= 0xffff;
        select (t, m, 1 - b);
    }
    for (int i = 0; i < 16; ++i) { o[2 * i] = (u8) (t[i] & 0xff); o[2 * i + 1] = (u8) ((t[i] >> 8) & 0xff); }
}

bool equal32 (const u8* a, const u8* b)
{
    unsigned d = 0;
    for (int i = 0; i < 32; ++i) d |= (unsigned) (a[i] ^ b[i]);
    return d == 0;
}

bool notEqual (const gf a, const gf b) { u8 c[32], d[32]; pack25519 (c, a); pack25519 (d, b); return ! equal32 (c, d); }
u8 parity (const gf a) { u8 d[32]; pack25519 (d, a); return d[0] & 1; }

void unpack25519 (gf o, const u8* n)
{
    for (int i = 0; i < 16; ++i) o[i] = n[2 * i] + ((i64) n[2 * i + 1] << 8);
    o[15] &= 0x7fff;
}

void add (gf o, const gf a, const gf b) { for (int i = 0; i < 16; ++i) o[i] = a[i] + b[i]; }
void sub (gf o, const gf a, const gf b) { for (int i = 0; i < 16; ++i) o[i] = a[i] - b[i]; }

void mul (gf o, const gf a, const gf b)
{
    i64 t[31] = {};
    for (int i = 0; i < 16; ++i)
        for (int j = 0; j < 16; ++j) t[i + j] += a[i] * b[j];
    for (int i = 0; i < 15; ++i) t[i] += 38 * t[i + 16];
    for (int i = 0; i < 16; ++i) o[i] = t[i];
    carry (o); carry (o);
}

void square (gf o, const gf a) { mul (o, a, a); }

void invert (gf o, const gf in)
{
    gf c; set (c, in);
    for (int a = 253; a >= 0; --a) { square (c, c); if (a != 2 && a != 4) mul (c, c, in); }
    set (o, c);
}

void pow2523 (gf o, const gf in)
{
    gf c; set (c, in);
    for (int a = 250; a >= 0; --a) { square (c, c); if (a != 1) mul (c, c, in); }
    set (o, c);
}

//==============================================================================
// Points in extended coordinates (X, Y, Z, T)
void pointAdd (gf p[4], gf q[4])
{
    gf a, b, c, d, t, e, f, g, h;
    sub (a, p[1], p[0]); sub (t, q[1], q[0]); mul (a, a, t);
    add (b, p[0], p[1]); add (t, q[0], q[1]); mul (b, b, t);
    mul (c, p[3], q[3]); mul (c, c, D2);
    mul (d, p[2], q[2]); add (d, d, d);
    sub (e, b, a); sub (f, d, c); add (g, d, c); add (h, b, a);
    mul (p[0], e, f); mul (p[1], h, g); mul (p[2], g, f); mul (p[3], e, h);
}

void condSwap (gf p[4], gf q[4], u8 b) { for (int i = 0; i < 4; ++i) select (p[i], q[i], b); }

void packPoint (u8* r, gf p[4])
{
    gf tx, ty, zi;
    invert (zi, p[2]);
    mul (tx, p[0], zi); mul (ty, p[1], zi);
    pack25519 (r, ty);
    r[31] ^= (u8) (parity (tx) << 7);
}

void scalarMult (gf p[4], gf q[4], const u8* s)
{
    set (p[0], gf0); set (p[1], gf1); set (p[2], gf1); set (p[3], gf0);
    for (int i = 255; i >= 0; --i)
    {
        const u8 b = (u8) ((s[i / 8] >> (i & 7)) & 1);
        condSwap (p, q, b);
        pointAdd (q, p);
        pointAdd (p, p);
        condSwap (p, q, b);
    }
}

void scalarBase (gf p[4], const u8* s)
{
    gf q[4];
    set (q[0], X); set (q[1], Y); set (q[2], gf1); mul (q[3], X, Y);
    scalarMult (p, q, s);
}

// Decode a point and negate it (the verification equation needs -A). False if it is not on the curve.
bool unpackNegated (gf r[4], const u8 p[32])
{
    gf t, chk, num, den, den2, den4, den6;
    set (r[2], gf1);
    unpack25519 (r[1], p);
    square (num, r[1]);
    mul (den, num, D);
    sub (num, num, r[2]);
    add (den, r[2], den);
    square (den2, den); square (den4, den2); mul (den6, den4, den2);
    mul (t, den6, num); mul (t, t, den);
    pow2523 (t, t);
    mul (t, t, num); mul (t, t, den); mul (t, t, den); mul (r[0], t, den);
    square (chk, r[0]); mul (chk, chk, den);
    if (notEqual (chk, num)) mul (r[0], r[0], I);
    square (chk, r[0]); mul (chk, chk, den);
    if (notEqual (chk, num)) return false;
    if (parity (r[0]) == (p[31] >> 7)) sub (r[0], gf0, r[0]);
    mul (r[3], r[0], r[1]);
    return true;
}

//==============================================================================
// Scalars mod L = 2^252 + 27742317777372353535851937790883648493
constexpr i64 L[32] = { 0xed, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58, 0xd6, 0x9c, 0xf7, 0xa2, 0xde, 0xf9, 0xde, 0x14,
                        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x10 };

void modL (u8* r, i64 x[64])
{
    i64 c;
    for (int i = 63; i >= 32; --i)
    {
        c = 0;
        int j;
        for (j = i - 32; j < i - 12; ++j)
        {
            x[j] += c - 16 * x[i] * L[j - (i - 32)];
            c = (x[j] + 128) >> 8;
            x[j] -= c * 256;
        }
        x[j] += c;
        x[i] = 0;
    }
    c = 0;
    for (int j = 0; j < 32; ++j)
    {
        x[j] += c - (x[31] >> 4) * L[j];
        c = x[j] >> 8;
        x[j] &= 255;
    }
    for (int j = 0; j < 32; ++j) x[j] -= c * L[j];
    for (int i = 0; i < 32; ++i)
    {
        x[i + 1] += x[i] >> 8;
        r[i] = (u8) (x[i] & 255);
    }
}

void reduce (u8* r)   // 64-byte little-endian number -> 32-byte scalar mod L
{
    i64 x[64];
    for (int i = 0; i < 64; ++i) x[i] = (i64) r[i];
    for (int i = 0; i < 64; ++i) r[i] = 0;
    modL (r, x);
}

bool scalarIsCanonical (const u8* s)   // s < L (RFC 8032 5.1.7)
{
    for (int i = 31; i >= 0; --i)
    {
        if (s[i] < L[i]) return true;
        if (s[i] > L[i]) return false;
    }
    return false;   // equal to L
}

void hashOf (u8 out[64], const u8* a, size_t na, const u8* b, size_t nb, const void* m, size_t nm)
{
    std::vector<u8> buf (na + nb + nm);
    if (na > 0) std::memcpy (buf.data(), a, na);
    if (nb > 0) std::memcpy (buf.data() + na, b, nb);
    if (nm > 0) std::memcpy (buf.data() + na + nb, m, nm);
    sha512 (buf.data(), buf.size(), out);
}

void expandSeed (const u8 seed[32], u8 d[64])
{
    sha512 (seed, 32, d);
    d[0] &= 248; d[31] &= 127; d[31] |= 64;
}
} // namespace

//==============================================================================
void sha512 (const void* data, size_t size, uint8_t out[64])
{
    u64 h[8] = { 0x6a09e667f3bcc908ULL, 0xbb67ae8584caa73bULL, 0x3c6ef372fe94f82bULL, 0xa54ff53a5f1d36f1ULL,
                 0x510e527fade682d1ULL, 0x9b05688c2b3e6c1fULL, 0x1f83d9abfb41bd6bULL, 0x5be0cd19137e2179ULL };
    const u8* p = static_cast<const u8*> (data);
    size_t left = size;
    while (left >= 128) { sha512Block (h, p); p += 128; left -= 128; }
    u8 last[256] = {};
    if (left > 0) std::memcpy (last, p, left);
    last[left] = 0x80;
    const size_t blocks = left < 112 ? 1 : 2;
    const u64 bits = (u64) size * 8;   // messages here are far below 2^61 bytes: the high 64 bits of the length stay 0
    for (int b = 0; b < 8; ++b) last[blocks * 128 - 1 - (size_t) b] = (u8) (bits >> (8 * b));
    for (size_t b = 0; b < blocks; ++b) sha512Block (h, last + 128 * b);
    for (int i = 0; i < 8; ++i)
        for (int b = 0; b < 8; ++b) out[8 * i + b] = (u8) (h[i] >> (56 - 8 * b));
}

bool ed25519Verify (const uint8_t sig[64], const void* msg, size_t size, const uint8_t publicKey[32])
{
    if (! scalarIsCanonical (sig + 32)) return false;
    gf p[4], q[4];
    if (! unpackNegated (q, publicKey)) return false;
    u8 h[64];
    hashOf (h, sig, 32, publicKey, 32, msg, size);   // SHA-512 (R || A || M)
    reduce (h);
    scalarMult (p, q, h);                            // -hA
    scalarBase (q, sig + 32);                        // sB
    pointAdd (p, q);                                 // sB - hA must equal R
    u8 t[32];
    packPoint (t, p);
    return equal32 (sig, t);
}

void ed25519PublicKey (const uint8_t seed[32], uint8_t publicKey[32])
{
    u8 d[64]; gf p[4];
    expandSeed (seed, d);
    scalarBase (p, d);
    packPoint (publicKey, p);
}

void ed25519Sign (const uint8_t seed[32], const void* msg, size_t size, uint8_t sig[64])
{
    u8 d[64], r[64], h[64], pk[32];
    gf p[4];
    expandSeed (seed, d);
    ed25519PublicKey (seed, pk);
    hashOf (r, d + 32, 32, nullptr, 0, msg, size);   // nonce = SHA-512 (prefix || M)
    reduce (r);
    scalarBase (p, r);
    packPoint (sig, p);                              // R
    hashOf (h, sig, 32, pk, 32, msg, size);
    reduce (h);
    i64 x[64] = {};
    for (int i = 0; i < 32; ++i) x[i] = (i64) r[i];
    for (int i = 0; i < 32; ++i)
        for (int j = 0; j < 32; ++j) x[i + j] += (i64) h[i] * (i64) d[j];
    modL (sig + 32, x);                              // S = r + hd mod L
}

} // namespace vocalyst::crypto
