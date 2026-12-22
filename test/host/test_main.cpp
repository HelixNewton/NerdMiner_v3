// PC-side tests for the hardware-independent parts of the firmware.
// Run with test/host/run.sh
#include <stdio.h>
#include <string.h>
#include "poolFailover.h"
#include "webSecurity.h"

#define KNOWN_HASH "bb5a1bfc6cf736b825e2d7c8874f1ec91d7c0605fdb3cba75db179033b05991c"

static int failed = 0, checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { ++failed; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

static void testPassword() {
    uint8_t salt[WEB_PASS_SALT_BYTES] = { 1, 2, 3, 250 };
    char h[WEB_PASS_HASH_LEN];
    CHECK(webPassHash("correct horse", salt, h));
    CHECK(strlen(h) == WEB_PASS_HASH_LEN - 1);
    CHECK(strstr(h, "horse") == NULL);
    CHECK(webPassVerify("correct horse", h));
    CHECK(!webPassVerify("correct hors", h));
    CHECK(!webPassVerify("Correct horse", h));
    CHECK(!webPassVerify("", h));
    CHECK(!webPassVerify("correct horse", ""));
    CHECK(!webPassVerify("correct horse", "garbage"));
    h[0] = 'z';
    CHECK(!webPassVerify("correct horse", h));
    // Known answer: sha256(16 zero bytes + "password")
    uint8_t zero[WEB_PASS_SALT_BYTES] = { 0 };
    CHECK(webPassHash("password", zero, h));
    CHECK(strcmp(h, "00000000000000000000000000000000:" KNOWN_HASH) == 0);

    CHECK(webPassValid("12345678"));
    CHECK(!webPassValid("1234567"));
    CHECK(!webPassValid(" 12345678"));
    CHECK(!webPassValid("12345678 "));
    CHECK(!webPassValid("p\xC3\xA1ssword1"));
    CHECK(!webPassValid("1234\n5678"));
    char longPass[WEB_PASS_MAX + 2];
    memset(longPass, 'a', sizeof(longPass)); longPass[WEB_PASS_MAX + 1] = 0;
    CHECK(!webPassValid(longPass));
    longPass[WEB_PASS_MAX] = 0;
    CHECK(webPassValid(longPass));

    CHECK(constTimeEquals("abc", "abc"));
    CHECK(!constTimeEquals("abc", "abcabc"));
    CHECK(!constTimeEquals("abcabc", "abc"));
    CHECK(!constTimeEquals("abc", ""));
    CHECK(!constTimeEquals("", "abc"));
}

static void testOrigins() {
    CHECK(hostIsLan("192.168.1.20")); CHECK(hostIsLan("10.6.0.2:80"));
    CHECK(hostIsLan("172.16.0.1"));   CHECK(!hostIsLan("172.32.0.1"));
    CHECK(!hostIsLan("8.8.8.8"));     CHECK(!hostIsLan("192.168.1.999"));
    CHECK(hostIsLan("NerdMiner-ab12.local")); CHECK(hostIsLan("nerdminer-ab12"));
    CHECK(!hostIsLan("192.168.1.20.evil.com"));
    CHECK(!hostIsLan("evil.com")); CHECK(!hostIsLan("local.evil.com"));
    CHECK(!hostIsLan("134744072")); CHECK(!hostIsLan("0x08080808"));
    CHECK(!hostIsLan("")); CHECK(!hostIsLan("a@b")); CHECK(!hostIsLan("192.168.1.20:80x"));

    const char* me = "192.168.1.20";
    for (int auth = 0; auth < 2; ++auth) {
        CHECK(webRequestAllowed("", me, auth));                       // curl, page load
        CHECK(webRequestAllowed("http://192.168.1.20", me, auth));    // own dashboard
        CHECK(webRequestAllowed("http://192.168.1.21", me, auth));    // another miner's Fleet view
        CHECK(!webRequestAllowed("https://evil.com", me, auth));
        CHECK(!webRequestAllowed("http://evil.com", me, auth));
        CHECK(!webRequestAllowed("null", me, auth));                  // sandboxed frame, file://
        CHECK(!webRequestAllowed("http://1.2.3.4", me, auth));
        CHECK(webRequestAllowed("http://1.2.3.4:8080", "1.2.3.4:8080", auth));  // port forward
    }
    // DNS rebinding: evil.com now resolves to the miner
    CHECK(!webRequestAllowed("http://evil.com", "evil.com", false));
    CHECK(!webRequestAllowed("", "evil.com", false));
    // With a password, router-given names such as miner.fritz.box work too
    CHECK(webRequestAllowed("http://miner.fritz.box", "miner.fritz.box", true));
    CHECK(!webRequestAllowed("http://evil.com", "miner.fritz.box", true));

    CHECK(webOriginIsLan("http://192.168.1.21"));
    CHECK(!webOriginIsLan("https://evil.com")); CHECK(!webOriginIsLan(""));
}

static bool failTimes(PoolFailover& p, int n, uint32_t now) {
    bool switched = false;
    while (n--) switched = p.onFailure(now);
    return switched;
}

static void testFailover() {
    const uint32_t MIN10 = PoolFailover::PROBE_MIN_MS;
    PoolFailover none;
    CHECK(!failTimes(none, 50, 0)); CHECK(!none.onBackup()); CHECK(!none.retryQuickly());

    PoolFailover p; p.setBackupAvailable(true);
    uint32_t t = 0xFFFFFFFF - 1000;                 // straddle the millis() wrap
    CHECK(!failTimes(p, 2, t)); p.onJob();          // a job clears earlier failures
    CHECK(!failTimes(p, 2, t)); CHECK(!p.onBackup());
    CHECK(p.onFailure(t)); CHECK(p.onBackup());
    p.onJob();
    CHECK(!p.shouldProbeMain(t + MIN10 - 1));
    CHECK(p.shouldProbeMain(t + MIN10));
    t += MIN10;
    CHECK(!p.onProbe(false, t)); CHECK(p.onBackup()); CHECK(!p.shouldProbeMain(t + 1));
    t += MIN10;
    CHECK(p.onProbe(true, t)); CHECK(!p.onBackup()); CHECK(!p.shouldProbeMain(t + MIN10));

    // Main accepts connections but fails again at once: probe less often
    CHECK(failTimes(p, 3, t + 1000)); p.onJob(); t += 1000;
    CHECK(!p.shouldProbeMain(t + MIN10)); CHECK(p.shouldProbeMain(t + 2 * MIN10));
    for (int i = 0; i < 10; ++i) { p.onProbe(true, t); failTimes(p, 3, t); p.onJob(); }
    CHECK(!p.shouldProbeMain(t + PoolFailover::PROBE_MAX_MS - 1));
    CHECK(p.shouldProbeMain(t + PoolFailover::PROBE_MAX_MS));
    // A main pool that then worked for a while gets the short interval again
    p.onProbe(true, t); p.onJob(); t += 2 * MIN10; failTimes(p, 3, t);
    CHECK(p.shouldProbeMain(t + MIN10));

    // Both down: alternate, but fall back to the slow retry delay
    PoolFailover q; q.setBackupAvailable(true);
    CHECK(q.retryQuickly());
    CHECK(failTimes(q, 3, 0)); CHECK(q.onBackup());  CHECK(q.retryQuickly());
    CHECK(failTimes(q, 3, 0)); CHECK(!q.onBackup()); CHECK(!q.retryQuickly());
    CHECK(failTimes(q, 3, 0)); CHECK(q.onBackup());  CHECK(!q.retryQuickly());
    q.onJob(); CHECK(q.retryQuickly());
}

int main() {
    testPassword(); testOrigins(); testFailover();
    printf("%d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
