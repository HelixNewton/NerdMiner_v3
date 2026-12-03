// Pico W shim: the subset of mbedTLS SHA-256 that utils.cpp / mining.cpp use
// (the ESP32 core links mbedTLS; arduino-pico does not). Plain portable
// SHA-256 — only used for share/merkle bookkeeping, not the hashing loop,
// which runs in nerdSHA256plus.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

typedef struct {
    uint32_t state[8];
    uint64_t total;
    uint8_t  buf[64];
    size_t   used;
} mbedtls_sha256_context;

static inline uint32_t nm_sha_ror(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

static inline void nm_sha256_block(mbedtls_sha256_context* c, const uint8_t* p) {
    static const uint32_t K[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    uint32_t w[64];
    for (int i = 0; i < 16; i++)
        w[i] = ((uint32_t)p[4*i] << 24) | ((uint32_t)p[4*i+1] << 16) | ((uint32_t)p[4*i+2] << 8) | p[4*i+3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = nm_sha_ror(w[i-15], 7) ^ nm_sha_ror(w[i-15], 18) ^ (w[i-15] >> 3);
        uint32_t s1 = nm_sha_ror(w[i-2], 17) ^ nm_sha_ror(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    uint32_t a = c->state[0], b = c->state[1], cc = c->state[2], d = c->state[3];
    uint32_t e = c->state[4], f = c->state[5], g = c->state[6], h = c->state[7];
    for (int i = 0; i < 64; i++) {
        uint32_t t1 = h + (nm_sha_ror(e, 6) ^ nm_sha_ror(e, 11) ^ nm_sha_ror(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
        uint32_t t2 = (nm_sha_ror(a, 2) ^ nm_sha_ror(a, 13) ^ nm_sha_ror(a, 22)) + ((a & b) ^ (a & cc) ^ (b & cc));
        h = g; g = f; f = e; e = d + t1; d = cc; cc = b; b = a; a = t1 + t2;
    }
    c->state[0] += a; c->state[1] += b; c->state[2] += cc; c->state[3] += d;
    c->state[4] += e; c->state[5] += f; c->state[6] += g; c->state[7] += h;
}

static inline void mbedtls_sha256_init(mbedtls_sha256_context* c) { memset(c, 0, sizeof(*c)); }
static inline void mbedtls_sha256_free(mbedtls_sha256_context* c) { memset(c, 0, sizeof(*c)); }

static inline int mbedtls_sha256_starts_ret(mbedtls_sha256_context* c, int is224) {
    (void)is224;  // SHA-224 never used
    static const uint32_t H0[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                                   0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    memcpy(c->state, H0, sizeof(H0));
    c->total = 0; c->used = 0;
    return 0;
}

static inline int mbedtls_sha256_update_ret(mbedtls_sha256_context* c, const unsigned char* in, size_t len) {
    c->total += len;
    while (len) {
        size_t n = 64 - c->used;
        if (n > len) n = len;
        memcpy(c->buf + c->used, in, n);
        c->used += n; in += n; len -= n;
        if (c->used == 64) { nm_sha256_block(c, c->buf); c->used = 0; }
    }
    return 0;
}

static inline int mbedtls_sha256_finish_ret(mbedtls_sha256_context* c, unsigned char out[32]) {
    uint64_t bits = c->total * 8;
    uint8_t pad = 0x80;
    mbedtls_sha256_update_ret(c, &pad, 1);
    uint8_t zero = 0;
    while (c->used != 56) mbedtls_sha256_update_ret(c, &zero, 1);
    uint8_t lenb[8];
    for (int i = 0; i < 8; i++) lenb[i] = (uint8_t)(bits >> (56 - 8 * i));
    mbedtls_sha256_update_ret(c, lenb, 8);
    for (int i = 0; i < 8; i++) {
        out[4*i]   = (uint8_t)(c->state[i] >> 24);
        out[4*i+1] = (uint8_t)(c->state[i] >> 16);
        out[4*i+2] = (uint8_t)(c->state[i] >> 8);
        out[4*i+3] = (uint8_t)(c->state[i]);
    }
    return 0;
}

// Newer mbedTLS names, in case they are used later
#define mbedtls_sha256_starts mbedtls_sha256_starts_ret
#define mbedtls_sha256_update mbedtls_sha256_update_ret
#define mbedtls_sha256_finish mbedtls_sha256_finish_ret
