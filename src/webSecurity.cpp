#include "webSecurity.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "mbedtls/sha256.h"

// ── Password ──────────────────────────────────────────────────────────────

bool webPassValid(const char* pass) {
    if (!pass) return false;
    size_t n = strlen(pass);
    if (n < WEB_PASS_MIN || n > WEB_PASS_MAX) return false;
    if (pass[0] == ' ' || pass[n - 1] == ' ') return false;
    for (size_t i = 0; i < n; ++i)
        if (pass[i] < 0x20 || pass[i] > 0x7E) return false;
    return true;
}

static void toHex(const uint8_t* in, size_t n, char* out) {
    static const char digits[] = "0123456789abcdef";
    for (size_t i = 0; i < n; ++i) {
        out[i * 2]     = digits[in[i] >> 4];
        out[i * 2 + 1] = digits[in[i] & 0x0F];
    }
    out[n * 2] = '\0';
}

static int hexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

// One salted SHA-256 rather than a slow KDF: the miner keeps the SHA engine
// busy, so every extra round waits for a mining batch to finish. Online guessing
// is throttled by the caller; someone who can dump the flash also gets the WiFi
// password, which is stored in the clear there.
bool webPassHash(const char* pass, const uint8_t salt[WEB_PASS_SALT_BYTES],
                 char out[WEB_PASS_HASH_LEN]) {
    uint8_t buf[WEB_PASS_SALT_BYTES + WEB_PASS_MAX];
    size_t n = pass ? strlen(pass) : 0;
    if (n == 0 || n > WEB_PASS_MAX) return false;
    memcpy(buf, salt, WEB_PASS_SALT_BYTES);
    memcpy(buf + WEB_PASS_SALT_BYTES, pass, n);
    uint8_t digest[32];
    if (mbedtls_sha256_ret(buf, WEB_PASS_SALT_BYTES + n, digest, 0) != 0) return false;
    toHex(salt, WEB_PASS_SALT_BYTES, out);
    out[WEB_PASS_SALT_BYTES * 2] = ':';
    toHex(digest, sizeof(digest), out + WEB_PASS_SALT_BYTES * 2 + 1);
    return true;
}

bool webPassVerify(const char* pass, const char* stored) {
    if (!pass || !stored || strlen(stored) != WEB_PASS_HASH_LEN - 1) return false;
    uint8_t salt[WEB_PASS_SALT_BYTES];
    for (size_t i = 0; i < WEB_PASS_SALT_BYTES; ++i) {
        int hi = hexVal(stored[i * 2]), lo = hexVal(stored[i * 2 + 1]);
        if (hi < 0 || lo < 0) return false;
        salt[i] = (uint8_t)((hi << 4) | lo);
    }
    char calc[WEB_PASS_HASH_LEN];
    return webPassHash(pass, salt, calc) && constTimeEquals(calc, stored);
}

bool constTimeEquals(const char* a, const char* b) {
    size_t la = strlen(a), lb = strlen(b);
    uint8_t diff = (la != lb);
    for (size_t i = 0; i < la; ++i)
        diff |= (uint8_t)(a[i] ^ (lb ? b[i % lb] : 0));
    return diff == 0;
}

// ── Host / Origin ─────────────────────────────────────────────────────────

// Copies the host without its port, lower-cased. False when malformed.
static bool hostOnly(const char* in, char* out, size_t outSize) {
    size_t n = strcspn(in, ":");
    if (n == 0 || n >= outSize) return false;
    if (in[n] == ':') {
        const char* p = in + n + 1;
        if (!*p || strlen(p) > 5) return false;
        for (; *p; ++p) if (!isdigit((unsigned char)*p)) return false;
    }
    for (size_t i = 0; i < n; ++i) {
        char c = (char)tolower((unsigned char)in[i]);
        if (!isalnum((unsigned char)c) && c != '.' && c != '-' && c != '_') return false;
        out[i] = c;
    }
    out[n] = '\0';
    return true;
}

static bool parseIp4(const char* h, unsigned ip[4]) {
    char tail;
    if (sscanf(h, "%3u.%3u.%3u.%3u%c", &ip[0], &ip[1], &ip[2], &ip[3], &tail) != 4)
        return false;
    for (int i = 0; i < 4; ++i) if (ip[i] > 255) return false;
    return true;
}

static bool endsWith(const char* s, const char* suffix) {
    size_t n = strlen(s), m = strlen(suffix);
    return n > m && strcmp(s + n - m, suffix) == 0;
}

bool hostIsIpLiteral(const char* host) {
    char h[80]; unsigned ip[4];
    return host && hostOnly(host, h, sizeof(h)) && parseIp4(h, ip);
}

bool hostIsLan(const char* host) {
    char h[80]; unsigned ip[4];
    if (!host || !hostOnly(host, h, sizeof(h))) return false;
    if (parseIp4(h, ip)) {
        return ip[0] == 10
            || (ip[0] == 172 && ip[1] >= 16 && ip[1] <= 31)
            || (ip[0] == 192 && ip[1] == 168)
            || (ip[0] == 169 && ip[1] == 254)
            || (ip[0] == 100 && ip[1] >= 64 && ip[1] <= 127);   // CGNAT / overlay VPNs
    }
    if (!strchr(h, '.')) {
        // A bare number is another spelling of a public IP, not a LAN name.
        for (const char* p = h; *p; ++p) if (isalpha((unsigned char)*p)) return strncmp(h, "0x", 2) != 0;
        return false;
    }
    return endsWith(h, ".local") || endsWith(h, ".lan")
        || endsWith(h, ".home.arpa") || endsWith(h, ".internal");
}

static const char* originHost(const char* origin) {
    return strncmp(origin, "http://", 7) == 0 ? origin + 7 : NULL;
}

bool webOriginIsLan(const char* origin) {
    const char* h = origin ? originHost(origin) : NULL;
    return h && hostIsLan(h);
}

bool webRequestAllowed(const char* origin, const char* host, bool authEnabled) {
    // DNS rebinding makes a foreign name resolve to this device. A password
    // stops it (the foreign page cannot know it); without one, require an
    // address that cannot be a public DNS name.
    bool hostTrusted = authEnabled || hostIsIpLiteral(host) || hostIsLan(host);
    if (!hostTrusted) return false;
    if (!origin || !*origin) return true;       // same-origin GET, curl, scripts
    if (webOriginIsLan(origin)) return true;
    const char* oh = originHost(origin);
    return oh && strcasecmp(oh, host) == 0;     // the dashboard's own page
}
