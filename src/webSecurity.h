#pragma once

// Request-origin rules and password checks for the web dashboard. Kept free of
// Arduino types so they can be unit-tested on a PC (see test/host).

#include <stddef.h>
#include <stdint.h>

#define WEB_PASS_MIN 8
#define WEB_PASS_MAX 64
#define WEB_PASS_SALT_BYTES 16
// "<32 hex salt>:<64 hex sha256>" + NUL
#define WEB_PASS_HASH_LEN (WEB_PASS_SALT_BYTES * 2 + 1 + 64 + 1)

// The password travels in an HTTP header, so it is limited to printable ASCII
// without leading/trailing spaces (which header parsing would strip).
bool webPassValid(const char* pass);

// Writes the salted hash of `pass` to `out`.
bool webPassHash(const char* pass, const uint8_t salt[WEB_PASS_SALT_BYTES],
                 char out[WEB_PASS_HASH_LEN]);

// True when `pass` matches a hash written by webPassHash().
bool webPassVerify(const char* pass, const char* stored);

// Comparison whose duration does not depend on where the strings differ.
bool constTimeEquals(const char* a, const char* b);

// `host` is a Host header value ("name", "name:port").
bool hostIsIpLiteral(const char* host);
bool hostIsLan(const char* host);   // private IPv4, single-label, .local, .lan …

// Decides whether a request may be served, from its Origin and Host headers
// ("" when absent). Blocks other websites from driving the miner through a
// visitor's browser, and DNS rebinding while no password is set.
bool webRequestAllowed(const char* origin, const char* host, bool authEnabled);

// True when `origin` may read responses cross-origin (another miner's page).
bool webOriginIsLan(const char* origin);
