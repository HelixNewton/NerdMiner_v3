#ifdef ENABLE_WEBUI

#include "webUI.h"
#include "webDashboard.h"
#include <Arduino.h>
#include <WebServer.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <cctype>
#include <time.h>
#include <sys/time.h>
#include <NTPClient.h>
#include "mining.h"
#include "monitor.h"
#include "drivers/storage/storage.h"
#include "drivers/storage/nvMemory.h"
#include "wgManager.h"
#include "alerts.h"
#include "version.h"
#include "timeconst.h"
#include "webSecurity.h"
#include "wManager.h"
#include <esp_system.h>

// ── Extern mining globals ────────────────────────────────────────────────
extern uint32_t templates;
extern uint32_t hashes;
extern uint32_t Mhashes;
extern uint32_t elapsedKHs;
extern uint64_t upTime;
extern volatile uint32_t shares;
extern volatile uint32_t valids;
extern double best_diff;
extern monitor_data mMonitor;
extern TSettings Settings;
extern NTPClient timeClient;   // defined in monitor.cpp

// ── Extern function declared in mining.h ────────────────────────────────
// getMinerSubscribed() is defined in mining.cpp

// ── Internal state ───────────────────────────────────────────────────────
static WebServer httpServer(WEBUI_PORT);
static nvMemory nvMem;

// Event flags (set by notify hooks, cleared after status read). Kept for
// backward compatibility with older dashboards; new dashboards prefer the
// append-only event ring below, which no browser can consume out from under
// another (the flags are read-and-clear, so the first poller wins).
static volatile bool ev_share_accepted  = false;
static volatile bool ev_share_rejected  = false;
static volatile bool ev_pool_disconnect = false;

// ── Hashrate history rings (GET /api/history) ──────────────────────────────
// One ring per dashboard range, each sampled at its own cadence from the webui
// loop. ~3.5 KB static .bss. Values are integer KH/s (elapsedKHs), oldest first.
static const char* const HIST_RANGE[5] = { "1h", "6h", "24h", "7d", "30d" };
static const uint16_t     HIST_CAP[5]  = { 60,   72,   288,   336,   360   };
static const uint32_t     HIST_STEPMS[5] = { 60000UL, 300000UL, 300000UL, 1800000UL, 7200000UL };
static uint16_t histBuf[5][360];
static uint16_t histCount[5] = { 0 };
static uint16_t histHead[5]  = { 0 };   // next write index
static uint32_t histLastMs[5] = { 0 };
static bool     histPrimed = false;     // seed histLastMs on first tick

// Append the current hashrate to whichever rings are due. Called from the
// webui task loop (single writer), read by handleApiHistory (same task) — no
// lock needed because both run in the webui task.
static void historySample() {
    uint32_t now = millis();
    if (!histPrimed) { for (int i = 0; i < 5; i++) histLastMs[i] = now; histPrimed = true; }
    uint32_t kh32 = elapsedKHs;
    uint16_t kh = (kh32 > 65535U) ? 65535U : (uint16_t)kh32;
    for (int i = 0; i < 5; i++) {
        uint32_t gap = (uint32_t)(now - histLastMs[i]);
        if (gap < HIST_STEPMS[i]) continue;
        // Normal case advances by exactly one step to keep the cadence phase
        // stable; a huge gap (millis() wrap, or a long stall) snaps to now so we
        // record one sample instead of bursting to catch up.
        histLastMs[i] = (gap > 4 * HIST_STEPMS[i]) ? now : (histLastMs[i] + HIST_STEPMS[i]);
        histBuf[i][histHead[i]] = kh;
        histHead[i] = (uint16_t)((histHead[i] + 1) % HIST_CAP[i]);
        if (histCount[i] < HIST_CAP[i]) histCount[i]++;
    }
}

// ── Event ring (GET /api/events) ───────────────────────────────────────────
// Append-only; producers are the notify hooks (mining/stratum tasks), the
// consumer is the webui task — hence the spinlock. Epoch-stamped so the client
// can page with ?since=<epoch>.
struct WebEvent { uint32_t t; uint8_t kind; float diff; };
static const uint8_t   EVR_CAP = 48;
static const char* const EVR_KIND[] = { "", "share_accepted", "share_rejected",
                                         "pool_disconnect", "pool_backup", "pool_main" };
static WebEvent  evrBuf[EVR_CAP];
static uint8_t   evrHead  = 0;   // next write index
static uint8_t   evrCount = 0;
static portMUX_TYPE evrMux = portMUX_INITIALIZER_UNLOCKED;

// Nothing seeds the system clock except wgManager's ensureSystemClock(), and
// that whole file compiles out without ENABLE_WIREGUARD. So on a stock build
// time(nullptr) counts from boot and every event would be stamped in 1970.
// Seed it here too: idempotent, and UTC to match wgManager, so whichever runs
// first the other early-outs and the WG replay window never sees a jump.
static const unsigned long WEBUI_EPOCH_FLOOR = 1700000000UL;   // 2023-11-14

static bool webuiClockReady() {
    if (time(nullptr) > (time_t)WEBUI_EPOCH_FLOOR) return true;
    // timeClient carries the user's timezone offset (setTimeOffset in
    // monitor.cpp); strip it so the system clock is UTC.
    long epoch = (long)timeClient.getEpochTime() - 3600L * Settings.Timezone;
    if (epoch < (long)WEBUI_EPOCH_FLOOR) return false;   // NTP not ready yet
    struct timeval tv;
    tv.tv_sec  = (time_t)epoch;
    tv.tv_usec = 0;
    settimeofday(&tv, nullptr);
    return true;
}

static void pushWebEvent(uint8_t kind) {
    // A share landing before NTP syncs gets t=0. handleApiEvents' `t <= since`
    // filter drops those rather than emit a 1970 timestamp the feed would
    // render as garbage.
    uint32_t now = webuiClockReady() ? (uint32_t)time(nullptr) : 0;
    float d = (kind <= 2) ? (float)best_diff : 0.0f;   // only shares carry a difficulty
    portENTER_CRITICAL(&evrMux);
    evrBuf[evrHead].t = now;
    evrBuf[evrHead].kind = kind;
    evrBuf[evrHead].diff = d;
    evrHead = (uint8_t)((evrHead + 1) % EVR_CAP);
    if (evrCount < EVR_CAP) evrCount++;
    portEXIT_CRITICAL(&evrMux);
}

// Rate-limit config POST: one change per 5 seconds
static unsigned long last_config_save_ms = 0;
#define CONFIG_SAVE_COOLDOWN_MS 5000

// ── OTA capability probe ──────────────────────────────────────────────────
// huge_app.csv-style tables have a single app slot of subtype ota_0, and
// esp_ota_get_next_update_partition() then returns the RUNNING partition —
// Update.begin() would erase the executing firmware and brick the board.
// A bare NULL check is not enough; the slot must differ from the running one.
static bool otaCapable() {
    const esp_partition_t* next = esp_ota_get_next_update_partition(NULL);
    return next != NULL && next != esp_ota_get_running_partition();
}

// ── Auth helpers ──────────────────────────────────────────────────────────
// Two credentials can unlock the API: the dashboard password, set by the owner
// on the device, and the optional WEBUI_AUTH_TOKEN compiled into the firmware.
static bool authEnabled() {
    return Settings.webPassHash.length() > 0 || WEBUI_AUTH_TOKEN[0] != '\0';
}

// Last password that verified, so routine polling does not hash every time.
static String verifiedPass;

// After a few wrong passwords, only one guess per interval is looked at.
static const uint8_t       AUTH_FREE_TRIES  = 5;
static const unsigned long AUTH_THROTTLE_MS = 3000;
static uint8_t       authFailures  = 0;
static unsigned long authLastCheck = 0;

enum AuthResult : uint8_t { AUTH_OK, AUTH_MISSING, AUTH_WRONG, AUTH_THROTTLED };

static AuthResult authCheck() {
    if (!authEnabled()) return AUTH_OK;
    String cred = httpServer.header("X-API-Token");
    if (cred.isEmpty()) {
        String auth = httpServer.header("Authorization");
        if (auth.startsWith("Bearer ")) cred = auth.substring(7);
    }
    if (cred.isEmpty()) return AUTH_MISSING;

    if (verifiedPass.length() && constTimeEquals(cred.c_str(), verifiedPass.c_str())) return AUTH_OK;

    if (authFailures >= AUTH_FREE_TRIES && millis() - authLastCheck < AUTH_THROTTLE_MS)
        return AUTH_THROTTLED;
    authLastCheck = millis();

    if (WEBUI_AUTH_TOKEN[0] != '\0' && constTimeEquals(cred.c_str(), WEBUI_AUTH_TOKEN)) {
        authFailures = 0;
        return AUTH_OK;
    }
    if (webPassVerify(cred.c_str(), Settings.webPassHash.c_str())) {
        verifiedPass = cred;
        authFailures = 0;
        return AUTH_OK;
    }
    if (authFailures < 255) authFailures++;
    return AUTH_WRONG;
}

bool webui_set_password(const char* pass) {
    if (!pass) return false;
    if (pass[0] == '\0') {
        Settings.webPassHash = "";
        verifiedPass = "";
        return true;
    }
    if (!webPassValid(pass)) return false;
    uint8_t salt[WEB_PASS_SALT_BYTES];
    esp_fill_random(salt, sizeof(salt));
    char hash[WEB_PASS_HASH_LEN];
    if (!webPassHash(pass, salt, hash)) return false;
    Settings.webPassHash = hash;
    verifiedPass = "";
    return true;
}

// ── Cross-site protection ─────────────────────────────────────────────────
static bool originOk() {
    return webRequestAllowed(httpServer.header("Origin").c_str(),
                             httpServer.hostHeader().c_str(), authEnabled());
}

// Other miners' dashboards on the LAN may read responses (Fleet view); pages
// from anywhere else may not.
static void addCors() {
    String origin = httpServer.header("Origin");
    httpServer.sendHeader("Vary", "Origin");
    if (!webOriginIsLan(origin.c_str())) return;
    httpServer.sendHeader("Access-Control-Allow-Origin",  origin);
    httpServer.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
    httpServer.sendHeader("Access-Control-Allow-Headers",
                          "Content-Type,X-API-Token,Authorization");
}

// First line of every API handler. False = a refusal was already sent.
static bool beginApi() {
    addCors();
    if (originOk()) return true;
    httpServer.send(403, "application/json",
        "{\"success\":false,\"error\":\"Blocked: open the dashboard by its IP address, or set a dashboard password\"}");
    return false;
}

static bool checkAuth() {
    switch (authCheck()) {
    case AUTH_OK:
        return true;
    case AUTH_THROTTLED:
        httpServer.send(429, "application/json",
            "{\"success\":false,\"error\":\"Too many wrong passwords, wait a few seconds\"}");
        return false;
    case AUTH_WRONG:
        httpServer.send(401, "application/json",
            "{\"success\":false,\"error\":\"Wrong password\"}");
        return false;
    default:
        httpServer.send(401, "application/json",
            "{\"success\":false,\"error\":\"Password required\"}");
        return false;
    }
}

// ── Uptime formatter ─────────────────────────────────────────────────────
static String fmtUptime(uint64_t s) {
    uint32_t d = (uint32_t)(s / 86400);
    uint32_t h = (uint32_t)((s % 86400) / 3600);
    uint32_t m = (uint32_t)((s % 3600) / 60);
    char buf[32];
    if (d > 0) snprintf(buf, sizeof(buf), "%ud %02uh %02um", d, h, m);
    else if (h > 0) snprintf(buf, sizeof(buf), "%uh %02um", h, m);
    else snprintf(buf, sizeof(buf), "%um %02us", m, (uint32_t)(s % 60));
    return String(buf);
}

// ── Wallet masking ────────────────────────────────────────────────────────
static String maskWallet(const char* w) {
    String s(w);
    if (s.length() <= 12) return s;
    return s.substring(0, 6) + "…" + s.substring(s.length() - 6);
}

// ── /  (dashboard) ────────────────────────────────────────────────────────
static void handleRoot() {
    httpServer.send_P(200, "text/html", DASHBOARD_HTML);
}

// ── GET /api/status ────────────────────────────────────────────────────────
static void handleApiStatus() {
    if (!beginApi()) return;

    // Snapshot volatile values once
    uint32_t mh  = Mhashes;
    uint32_t h   = hashes;
    uint32_t elk = elapsedKHs;
    uint64_t ut  = upTime;
    uint32_t sh  = shares;
    uint32_t vl  = valids;
    double   bd  = best_diff;
    uint32_t tp  = templates;
    bool     sub = getMinerSubscribed();
    bool     wok = (WiFi.status() == WL_CONNECTED);

    StaticJsonDocument<1536> doc;
    doc["hashrate_khs"]  = elk;
    doc["total_mhashes"] = mh;
    doc["shares"]        = sh;
    doc["valids"]        = vl;

    char diffbuf[32];
    snprintf(diffbuf, sizeof(diffbuf), "%.8f", bd);
    doc["best_diff"]     = serialized(diffbuf);

    doc["uptime"]        = (uint32_t)(ut);
    doc["uptime_str"]    = fmtUptime(ut);
    doc["templates"]     = tp;
    doc["pool_connected"]   = wok && sub;
    doc["pool_subscribed"]  = sub;
    doc["wifi_rssi"]     = wok ? WiFi.RSSI() : -100;
    doc["wifi_ssid"]     = wok ? WiFi.SSID() : String("");
    doc["free_heap"]     = (uint32_t)ESP.getFreeHeap();
    doc["total_heap"]    = (uint32_t)ESP.getHeapSize();
    // On-die temperature. Real sensor on S2/S3/C3; on the classic ESP32 the
    // reading comes from the deprecated temprature_sens_read() and is not
    // trustworthy, so omit it there (the dashboard hides the card when absent).
#if !defined(CONFIG_IDF_TARGET_ESP32)
    doc["temp_c"]        = temperatureRead();
#endif
    doc["ip"]            = wok ? WiFi.localIP().toString() : String("0.0.0.0");
    doc["pool_url"]      = activePoolAddress();   // the pool in use right now
    doc["pool_port"]     = activePoolPort();
    doc["pool_backup"]   = isOnBackupPool();
    // Statistics stay readable without the password (other miners' Fleet views
    // poll them); the wallet address does not.
    bool authed = (authCheck() == AUTH_OK);
    doc["auth_required"] = authEnabled();
    doc["authed"]        = authed;
    if (authed) doc["wallet"] = String(Settings.BtcWallet);
    doc["firmware"]      = CURRENT_VERSION;
    doc["build"]         = BUILD_VERSION;
    doc["chip"]          = ESP.getChipModel();
    // Chip model is too coarse to gate an OTA push: an S3 DevKit and an S3
    // AMOLED are both "ESP32-S3" but need different images. NM_BOARD_ID is the
    // PlatformIO env name, injected by auto_firmware_version.py.
#ifdef NM_BOARD_ID
    doc["board"]         = NM_BOARD_ID;
#endif
    doc["ota"]           = otaCapable();
#ifdef ENABLE_WIREGUARD
    doc["wg_enabled"]    = wgIsEnabled();
    doc["wg_connected"]  = wgIsActive();   // true only after a real handshake
    doc["wg_state"]      = wgState();      // off | connecting | up | failed
#endif

    // Device hostname: "NerdMiner-" + last 4 hex of MAC
    uint8_t mac[6]; WiFi.macAddress(mac);
    char hn[24];
    snprintf(hn, sizeof(hn), "NerdMiner-%02X%02X", mac[4], mac[5]);
    doc["hostname"] = String(hn);

    // Status string
    if (mMonitor.NerdStatus == NM_waitingConfig)  doc["status"] = "waiting_config";
    else if (mMonitor.NerdStatus == NM_Connecting) doc["status"] = "connecting";
    else                                           doc["status"] = "mining";

    // Event flags — expose and clear
    doc["ev_share_accepted"]  = (bool)ev_share_accepted;
    doc["ev_share_rejected"]  = (bool)ev_share_rejected;
    doc["ev_pool_disconnect"] = (bool)ev_pool_disconnect;
    ev_share_accepted  = false;
    ev_share_rejected  = false;
    ev_pool_disconnect = false;

    String out;
    serializeJson(doc, out);
    httpServer.send(200, "application/json", out);
}

// ── GET /api/system ────────────────────────────────────────────────────────
static void handleApiSystem() {
    if (!beginApi()) return;

    StaticJsonDocument<512> doc;
    doc["firmware"]       = CURRENT_VERSION;
    doc["build"]          = BUILD_VERSION;
    doc["chip"]           = ESP.getChipModel();
    doc["ota"]            = otaCapable();
    doc["total_heap"]     = (uint32_t)ESP.getHeapSize();
    doc["free_heap"]      = (uint32_t)ESP.getFreeHeap();
    doc["min_free_heap"]  = (uint32_t)ESP.getMinFreeHeap();
    doc["cpu_freq_mhz"]   = (uint32_t)ESP.getCpuFreqMHz();
    doc["flash_size"]     = (uint32_t)ESP.getFlashChipSize();
    doc["sdk_version"]    = String(ESP.getSdkVersion());

    uint8_t mac[6]; WiFi.macAddress(mac);
    char macStr[18];
    snprintf(macStr, sizeof(macStr), "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    doc["mac"] = String(macStr);

    char hn[24];
    snprintf(hn, sizeof(hn), "NerdMiner-%02X%02X", mac[4], mac[5]);
    doc["hostname"] = String(hn);

#if defined(CONFIG_IDF_TARGET_ESP32S3)
    doc["chip_model"] = "ESP32-S3";
#elif defined(CONFIG_IDF_TARGET_ESP32S2)
    doc["chip_model"] = "ESP32-S2";
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
    doc["chip_model"] = "ESP32-C3";
#elif defined(CONFIG_IDF_TARGET_ESP32)
    doc["chip_model"] = "ESP32";
#else
    doc["chip_model"] = "ESP32-xx";
#endif

    String out;
    serializeJson(doc, out);
    httpServer.send(200, "application/json", out);
}

// ── GET /api/config ────────────────────────────────────────────────────────
static void handleApiConfigGet() {
    if (!beginApi()) return;
    if (!checkAuth()) return;

    DynamicJsonDocument doc(1536);  // wallet, both pools, WG endpoint/key, alert URL
    doc["pool_url"]   = Settings.PoolAddress;
    doc["pool_port"]  = Settings.PoolPort;
    doc["wallet"]     = String(Settings.BtcWallet);
    doc["pool_pass"]  = String(Settings.PoolPassword);
    doc["timezone"]   = Settings.Timezone;
    doc["save_stats"] = Settings.saveStats;
    doc["alert_url"]     = Settings.alertUrl;
    doc["alert_service"] = Settings.alertService;
    doc["backup_pool_url"]  = Settings.BackupPoolAddress;
    doc["backup_pool_port"] = Settings.BackupPoolPort;
    // The password itself is write-only (POST /api/password)
    doc["has_password"]  = (Settings.webPassHash.length() > 0);
#ifdef ENABLE_WIREGUARD
    // WireGuard — public/endpoint fields are returned; the private and
    // preshared keys are write-only and never leave the device, only whether
    // one is set.
    // Guarded so non-WG builds don't advertise a VPN section the dashboard
    // would otherwise render (it keys off wg_enabled being present).
    doc["wg_enabled"]         = Settings.wgEnabled;
    doc["wg_local_ip"]        = Settings.wgLocalIP;
    doc["wg_endpoint"]        = Settings.wgEndpoint;
    doc["wg_port"]            = Settings.wgPort;
    doc["wg_peer_public_key"] = Settings.wgPeerPublicKey;
    doc["wg_has_privkey"]     = (Settings.wgPrivateKey.length() > 0);
    doc["wg_has_psk"]         = (Settings.wgPresharedKey.length() > 0);
#endif

    String out;
    serializeJson(doc, out);
    httpServer.send(200, "application/json", out);
}

// ── GET /api/pools — known-pool registry for the dashboard switcher ─────────
static void handleApiPools() {
    if (!beginApi()) return;
    size_t n = 0;
    const PoolDefinition* reg = getPoolRegistry(&n);

    StaticJsonDocument<1024> doc;
    JsonArray arr = doc.to<JsonArray>();
    for (size_t i = 0; i < n; ++i) {
        JsonObject o = arr.createNestedObject();
        o["name"]    = reg[i].name;   // const char* stored by reference (zero copy)
        o["host"]    = reg[i].host;
        o["port"]    = reg[i].port;
        o["has_api"] = (reg[i].apiFormat != POOL_API_NONE);
    }

    String out;
    serializeJson(doc, out);
    httpServer.send(200, "application/json", out);
}

// ── GET/POST /api/fleet — Fleet view host list, persisted on-device so it's ──
// shared across every browser that opens this miner's dashboard (not just the
// browser that added the entries to localStorage).
//
// GET returns the stored JSON array, or literal `null` if the list was never
// initialized (lets clients distinguish "cleared" from "first run").
// POST takes deltas — {"add":["host",...],"remove":["host",...]} — merges them
// into the stored list and returns the authoritative result. Deltas commute,
// so concurrent browsers can't erase each other's additions the way a
// full-list replace would.
#define FLEET_MAX_HOSTS  32
#define FLEET_HOST_MAXLEN 64

// host or host:port — host is alnum/dot/dash, port (if present) is 1-65535
static bool isValidFleetHost(const String& h) {
    if (h.length() == 0 || h.length() > FLEET_HOST_MAXLEN) return false;
    int colon = h.indexOf(':');
    int hostLen = (colon >= 0) ? colon : (int)h.length();
    if (hostLen == 0) return false;
    for (int i = 0; i < hostLen; ++i) {
        char c = h[i];
        if (!(isalnum((unsigned char)c) || c == '.' || c == '-')) return false;
    }
    if (colon >= 0) {
        if (h.indexOf(':', colon + 1) >= 0) return false;
        String port = h.substring(colon + 1);
        if (port.length() == 0 || port.length() > 5) return false;
        for (size_t i = 0; i < port.length(); ++i)
            if (!isdigit((unsigned char)port[i])) return false;
        long p = port.toInt();
        if (p < 1 || p > 65535) return false;
    }
    return true;
}

static void handleApiFleetGet() {
    if (!beginApi()) return;
    if (!checkAuth()) return;
    httpServer.send(200, "application/json", nvMem.loadFleetHosts());
}

static void handleApiFleetPost() {
    if (!beginApi()) return;
    if (!checkAuth()) return;

    String body = httpServer.arg("plain");
    if (body.isEmpty()) {
        httpServer.send(400, "application/json",
            "{\"success\":false,\"error\":\"Empty body\"}");
        return;
    }

    // Heap-allocated (too big for the task stack). Sized for the worst valid
    // body: 32 adds + 32 removes at 64 chars each — ArduinoJson copies every
    // string into the pool when parsing from a String.
    DynamicJsonDocument doc(6144);
    DeserializationError err = deserializeJson(doc, body);
    if (err || !doc.is<JsonObject>()) {
        httpServer.send(400, "application/json",
            "{\"success\":false,\"error\":\"Expected {\\\"add\\\":[],\\\"remove\\\":[]}\"}");
        return;
    }

    // Load current list. If the stored file exists but fails to parse, bail
    // rather than treating it as empty — applying a delta to an empty base
    // would silently erase the whole persisted fleet.
    String hosts[FLEET_MAX_HOSTS];
    size_t n = 0;
    String curStr = nvMem.loadFleetHosts();
    if (curStr != "null") {
        DynamicJsonDocument cur(4096);
        if (deserializeJson(cur, curStr) != DeserializationError::Ok || !cur.is<JsonArray>()) {
            httpServer.send(500, "application/json",
                "{\"success\":false,\"error\":\"Stored fleet list unreadable\"}");
            return;
        }
        for (JsonVariant v : cur.as<JsonArray>()) {
            if (n >= FLEET_MAX_HOSTS) break;
            if (v.is<const char*>()) hosts[n++] = v.as<String>();
        }
    }

    // Apply removals
    if (doc["remove"].is<JsonArray>()) {
        for (JsonVariant v : doc["remove"].as<JsonArray>()) {
            if (!v.is<const char*>()) continue;
            String h = v.as<String>();
            h.trim();
            for (size_t i = 0; i < n; ++i) {
                if (hosts[i] == h) {
                    for (size_t j = i + 1; j < n; ++j) hosts[j - 1] = hosts[j];
                    --n;
                    break;
                }
            }
        }
    }

    // Apply additions (validated, deduped, capped)
    bool truncated = false;
    if (doc["add"].is<JsonArray>()) {
        for (JsonVariant v : doc["add"].as<JsonArray>()) {
            if (!v.is<const char*>()) continue;
            String h = v.as<String>();
            h.trim();
            if (!isValidFleetHost(h)) continue;
            bool dup = false;
            for (size_t i = 0; i < n; ++i) if (hosts[i] == h) { dup = true; break; }
            if (dup) continue;
            if (n >= FLEET_MAX_HOSTS) { truncated = true; continue; }
            hosts[n++] = h;
        }
    }

    // Hosts are charset-validated (no quotes/backslashes possible), safe to embed
    String out = "[";
    for (size_t i = 0; i < n; ++i) {
        if (i) out += ',';
        out += '"';
        out += hosts[i];
        out += '"';
    }
    out += ']';

    bool ok = (out == curStr) || nvMem.saveFleetHosts(out);
    if (ok) {
        String resp = "{\"success\":true,\"truncated\":";
        resp += truncated ? "true" : "false";
        resp += ",\"hosts\":";
        resp += out;
        resp += '}';
        httpServer.send(200, "application/json", resp);
    } else {
        httpServer.send(500, "application/json",
            "{\"success\":false,\"error\":\"Failed to save fleet list\"}");
    }
}

// ── GET /api/discover — on-device mDNS scan for other NerdMiners ────────────
// Each miner advertises _nerdminer._tcp; this queries the LAN for peers and
// returns them, so the dashboard doesn't have to brute-force sweep the /24.
// MDNS.queryService blocks ~2-3s, which is fine on the webui task.
static void handleApiDiscover() {
    if (!beginApi()) return;
    if (!checkAuth()) return;
    int n = MDNS.queryService("nerdminer", "tcp");
    String out = "[";
    int emitted = 0;
    for (int i = 0; i < n && emitted < FLEET_MAX_HOSTS; ++i) {
        IPAddress ip = MDNS.IP(i);
        if (ip == IPAddress((uint32_t)0) || ip == WiFi.localIP()) continue;
        if (emitted) out += ',';
        out += "{\"ip\":\"" + ip.toString() + "\"";
        out += ",\"port\":" + String(MDNS.port(i)) + "}";
        ++emitted;
    }
    out += ']';
    httpServer.send(200, "application/json", out);
}

// ── POST /api/config ───────────────────────────────────────────────────────
static void handleApiConfigPost() {
    if (!beginApi()) return;
    if (!checkAuth()) return;

    unsigned long now = millis();
    if (now - last_config_save_ms < CONFIG_SAVE_COOLDOWN_MS && last_config_save_ms != 0) {
        httpServer.send(429, "application/json",
            "{\"success\":false,\"error\":\"Rate limited, wait 5s\"}");
        return;
    }

    String body = httpServer.arg("plain");
    if (body.isEmpty()) {
        httpServer.send(400, "application/json",
            "{\"success\":false,\"error\":\"Empty body\"}");
        return;
    }

    DynamicJsonDocument doc(2560);  // both pools, wallet, WG keys/endpoint/psk, alert URL
    DeserializationError err = deserializeJson(doc, body);
    if (err) {
        httpServer.send(400, "application/json",
            "{\"success\":false,\"error\":\"JSON parse error\"}");
        return;
    }

    // Validate required fields
    if (!doc.containsKey("pool_url") || !doc.containsKey("wallet")) {
        httpServer.send(400, "application/json",
            "{\"success\":false,\"error\":\"pool_url and wallet required\"}");
        return;
    }

    String poolUrl = doc["pool_url"].as<String>();
    String wallet  = doc["wallet"].as<String>();
    poolUrl.trim(); wallet.trim();

    if (poolUrl.isEmpty() || wallet.isEmpty()) {
        httpServer.send(400, "application/json",
            "{\"success\":false,\"error\":\"pool_url and wallet cannot be empty\"}");
        return;
    }

    // Longer values would not survive being saved and loaded again
    String backupUrl = doc["backup_pool_url"] | "";
    backupUrl.trim();
    String poolPass = doc["pool_pass"] | "";
    if (poolUrl.length() > 80 || backupUrl.length() > 80
            || wallet.length() >= sizeof(Settings.BtcWallet)
            || poolPass.length() >= sizeof(Settings.PoolPassword)) {
        httpServer.send(400, "application/json",
            "{\"success\":false,\"error\":\"Pool address, wallet or pool password is too long\"}");
        return;
    }

    // Basic wallet validation: must be at least 26 chars and not default
    if (wallet.length() < 26 || wallet == DEFAULT_WALLETID) {
        httpServer.send(400, "application/json",
            "{\"success\":false,\"error\":\"Invalid wallet address\"}");
        return;
    }

    // Apply settings
    Settings.PoolAddress  = poolUrl;
    Settings.PoolPort     = doc.containsKey("pool_port")
                              ? (int)doc["pool_port"] : Settings.PoolPort;
    if (doc.containsKey("pool_pass"))
        strlcpy(Settings.PoolPassword, poolPass.c_str(), sizeof(Settings.PoolPassword));
    strlcpy(Settings.BtcWallet, wallet.c_str(), sizeof(Settings.BtcWallet));
    if (doc.containsKey("backup_pool_url")) {
        Settings.BackupPoolAddress = backupUrl;
        int bp = doc["backup_pool_port"] | DEFAULT_BACKUP_POOLPORT;
        Settings.BackupPoolPort = (bp < 1 || bp > 65535) ? DEFAULT_BACKUP_POOLPORT : bp;
    }
    if (doc.containsKey("timezone"))
        Settings.Timezone = (int)doc["timezone"];
    if (doc.containsKey("save_stats"))
        Settings.saveStats = (bool)doc["save_stats"];

    // Webhook alerts
    if (doc.containsKey("alert_url")) {
        Settings.alertUrl = doc["alert_url"].as<String>();
        Settings.alertUrl.trim();
        if (Settings.alertUrl.length() > 200) Settings.alertUrl = "";  // sanity cap
    }
    if (doc.containsKey("alert_service")) {
        String svc = doc["alert_service"].as<String>();
        if (svc == "discord" || svc == "ntfy" || svc == "json")
            Settings.alertService = svc;
    }

#ifdef ENABLE_WIREGUARD
    // WireGuard settings. The private and preshared keys are write-only: only
    // overwrite them when a non-empty value is supplied, so re-saving other
    // fields with the key boxes left blank keeps the stored keys. Guarded so
    // non-WG builds never persist a key they can't use.
    if (doc.containsKey("wg_enabled"))
        Settings.wgEnabled = (bool)doc["wg_enabled"];
    if (doc.containsKey("wg_local_ip")) {
        Settings.wgLocalIP = doc["wg_local_ip"].as<String>();
        Settings.wgLocalIP.trim();
    }
    if (doc.containsKey("wg_endpoint")) {
        String ep = doc["wg_endpoint"].as<String>();
        ep.trim();
        if (ep.length() > 128) {
            httpServer.send(400, "application/json",
                "{\"success\":false,\"error\":\"VPN endpoint too long\"}");
            return;
        }
        Settings.wgEndpoint = ep;
    }
    if (doc.containsKey("wg_port"))
        Settings.wgPort = (int)doc["wg_port"];
    if (doc.containsKey("wg_peer_public_key")) {
        Settings.wgPeerPublicKey = doc["wg_peer_public_key"].as<String>();
        Settings.wgPeerPublicKey.trim();
    }
    if (doc.containsKey("wg_private_key")) {
        String pk = doc["wg_private_key"].as<String>();
        pk.trim();
        if (pk.length() > 0) Settings.wgPrivateKey = pk;
    }
    if (doc.containsKey("wg_preshared_key")) {
        String psk = doc["wg_preshared_key"].as<String>();
        psk.trim();
        if (psk.length() > 0) {
            // 32 raw bytes → exactly 44 base64 chars. Reject early so a typo
            // surfaces here rather than as a silent handshake failure.
            if (psk.length() != 44) {
                httpServer.send(400, "application/json",
                    "{\"success\":false,\"error\":\"Preshared key must be 44 base64 characters\"}");
                return;
            }
            Settings.wgPresharedKey = psk;
        }
    }
    // Explicit clear — a blank box keeps the stored key, so servers configured
    // without a PresharedKey need a way to remove one that was set by mistake.
    if (doc.containsKey("wg_clear_psk") && (bool)doc["wg_clear_psk"])
        Settings.wgPresharedKey = "";
    if (Settings.wgPort < 1 || Settings.wgPort > 65535)
        Settings.wgPort = DEFAULT_WG_PORT;
#endif

    // Clamp port
    if (Settings.PoolPort < 1 || Settings.PoolPort > 65535)
        Settings.PoolPort = DEFAULT_POOLPORT;

    // Save to SPIFFS
    bool ok = nvMem.saveConfig(&Settings);
    last_config_save_ms = millis();

    if (ok) {
        httpServer.send(200, "application/json", "{\"success\":true}");
        // Restart after brief delay so response is sent
        vTaskDelay(800 / portTICK_PERIOD_MS);
        ESP.restart();
    } else {
        httpServer.send(500, "application/json",
            "{\"success\":false,\"error\":\"Failed to save config\"}");
    }
}

// ── POST /api/password — set, change or remove the dashboard password ──────
// Body {"password":"new"}; "" removes it. When one is already set, the request
// must be authorized with it like any other. Takes effect without a restart.
static void handleApiPassword() {
    if (!beginApi() || !checkAuth()) return;

    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, httpServer.arg("plain")) || !doc["password"].is<const char*>()) {
        httpServer.send(400, "application/json",
            "{\"success\":false,\"error\":\"Expected a password\"}");
        return;
    }
    String previous = Settings.webPassHash;
    if (!webui_set_password(doc["password"].as<const char*>())) {
        httpServer.send(400, "application/json",
            "{\"success\":false,\"error\":\"Use 8 to 64 plain letters, digits or symbols\"}");
        return;
    }
    if (!nvMem.saveConfig(&Settings)) {
        Settings.webPassHash = previous;
        httpServer.send(500, "application/json",
            "{\"success\":false,\"error\":\"Failed to save the password\"}");
        return;
    }
    httpServer.send(200, "application/json", "{\"success\":true}");
}

// ── POST /api/restart ──────────────────────────────────────────────────────
static void handleApiRestart() {
    if (!beginApi()) return;
    if (!checkAuth()) return;
    httpServer.send(200, "application/json", "{\"success\":true}");
    vTaskDelay(500 / portTICK_PERIOD_MS);
    ESP.restart();
}

// ── POST /api/reset ────────────────────────────────────────────────────────
static void handleApiReset() {
    if (!beginApi()) return;
    if (!checkAuth()) return;
    httpServer.send(200, "application/json", "{\"success\":true}");
    vTaskDelay(500 / portTICK_PERIOD_MS);
    reset_configuration();   // same full wipe as holding the button; restarts
}

// ── OPTIONS (CORS preflight) ───────────────────────────────────────────────
static void handleOptions() {   // reached through handleNotFound
    httpServer.send(204, "text/plain", "");
}

// ── POST /api/ota — upload handler (called per chunk) ─────────────────────
// Auth is decided once at UPLOAD_FILE_START, before a single byte hits
// flash — checkAuth() can't run here because upload callbacks execute
// before the response phase.
static bool otaAuthorized = false;
static bool otaNoSlot     = false;
static bool otaBadImage   = false;

// A merged/factory image (bootloader + partition table + app, flashed at 0x0)
// starts with the SAME 0xE9 magic as a bare app image, so Update.begin() accepts
// it and writes the bootloader into the app slot. esp_image_verify can then pass
// on the embedded bootloader header, otadata gets repointed, and the board boots
// into bootloader code mapped at the app offset — a reset loop needing USB
// recovery. Only a merged image carries a partition-table header at 0x8000, so
// sniff for it and refuse before anything is committed.
static const size_t OTA_PT_OFFSET = 0x8000;
static size_t  otaOffset   = 0;
static uint8_t otaSig[8];
static uint8_t otaSigBytes = 0;

static bool looksLikeMergedImage(const uint8_t* s) {
    if (s[0] != 0xAA || s[1] != 0x50) return false;          // ESP_PARTITION_MAGIC
    if (s[2] != 0x00 && s[2] != 0x01) return false;          // type: app | data
    uint32_t off = (uint32_t)s[4] | ((uint32_t)s[5] << 8)
                 | ((uint32_t)s[6] << 16) | ((uint32_t)s[7] << 24);
    return off >= 0x8000 && (off % 0x1000) == 0;             // plausible entry offset
}

static void handleOtaUpload() {
    HTTPUpload& upload = httpServer.upload();

    if (upload.status == UPLOAD_FILE_START) {
        otaAuthorized = originOk() && authCheck() == AUTH_OK;
        if (!otaAuthorized) {
            Serial.println("[OTA] Unauthorized upload rejected");
            return;
        }
        // Never call Update.begin() on a single-slot table: the "next"
        // partition IS the running one and begin() would erase live code.
        otaNoSlot = !otaCapable();
        if (otaNoSlot) {
            Serial.println("[OTA] Refused: no OTA partition on this table");
            return;
        }
        otaBadImage = false;
        otaOffset   = 0;
        otaSigBytes = 0;
        Serial.printf("[OTA] Filename: %s  size: %u\n",
                      upload.filename.c_str(), upload.totalSize);
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            Serial.print("[OTA] begin error: ");
            Update.printError(Serial);
        }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (!otaAuthorized || otaNoSlot || otaBadImage || Update.hasError()) return;

        // Capture the 8 bytes at file offset 0x8000, which may straddle chunks.
        size_t chunkStart = otaOffset;
        size_t chunkEnd   = otaOffset + upload.currentSize;
        if (chunkStart < OTA_PT_OFFSET + sizeof(otaSig) && chunkEnd > OTA_PT_OFFSET) {
            size_t from = chunkStart > OTA_PT_OFFSET ? chunkStart : OTA_PT_OFFSET;
            size_t to   = chunkEnd < OTA_PT_OFFSET + sizeof(otaSig)
                        ? chunkEnd : OTA_PT_OFFSET + sizeof(otaSig);
            for (size_t a = from; a < to; a++) {
                otaSig[a - OTA_PT_OFFSET] = upload.buf[a - chunkStart];
                otaSigBytes++;
            }
            if (otaSigBytes >= sizeof(otaSig) && looksLikeMergedImage(otaSig)) {
                otaBadImage = true;
                Update.abort();
                Serial.println("[OTA] Refused: merged/factory image — upload the bare "
                               "app image (firmware.bin), not *_factory.bin");
                return;
            }
        }
        otaOffset = chunkEnd;

        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            Serial.print("[OTA] write error: ");
            Update.printError(Serial);
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (!otaAuthorized || otaNoSlot || otaBadImage) return;
        if (Update.end(true)) {
            Serial.printf("[OTA] Success: %u bytes\n", upload.totalSize);
        } else {
            Serial.print("[OTA] end error: ");
            Update.printError(Serial);
        }
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        if (otaAuthorized && !otaNoSlot && !otaBadImage) {
            Update.abort();   // already aborted on the bad-image path
            Serial.println("[OTA] Upload aborted by client");
        }
    }
}

// ── POST /api/ota — response handler (called after upload finishes) ────────
static void handleOtaComplete() {
    bool uploadRan = otaAuthorized;
    otaAuthorized = false;   // never let the flag leak into the next request
    if (!beginApi()) return;
    if (!uploadRan && !checkAuth()) return;
    if (!uploadRan) {
        // Authorized request, but no firmware file made it through the
        // upload callback (empty/missing multipart part).
        httpServer.send(400, "application/json",
            "{\"success\":false,\"error\":\"No firmware uploaded\"}");
        return;
    }
    if (otaBadImage) {
        otaBadImage = false;
        httpServer.send(400, "application/json",
            "{\"success\":false,\"error\":\"That is a merged/factory image. Upload the bare app image (firmware.bin), not *_factory.bin\"}");
        return;
    }
    if (otaNoSlot) {
        otaNoSlot = false;
        httpServer.send(500, "application/json",
            "{\"success\":false,\"error\":\"No OTA partition — flash this board over USB with an OTA-capable partition table\"}");
        return;
    }
    if (Update.hasError() || !Update.isFinished()) {
        String err = Update.hasError() ? String(Update.errorString())
                                       : String("Incomplete upload");
        // errorString() values are fixed SDK strings; strip quotes defensively
        err.replace("\"", "'");
        httpServer.send(500, "application/json",
            "{\"success\":false,\"error\":\"" + err + "\"}");
    } else {
        httpServer.send(200, "application/json", "{\"success\":true}");
        vTaskDelay(1000 / portTICK_PERIOD_MS);
        ESP.restart();
    }
}

// ── GET /api/pool/test ─────────────────────────────────────────────────────
static void handlePoolTest() {
    if (!beginApi() || !checkAuth()) return;
    WiFiClient testClient;
    bool ok = testClient.connect(activePoolAddress().c_str(), activePoolPort());
    testClient.stop();
    if (ok) {
        httpServer.send(200, "application/json",
            "{\"success\":true,\"message\":\"Pool reachable\"}");
    } else {
        httpServer.send(200, "application/json",
            "{\"success\":false,\"message\":\"Cannot connect to pool\"}");
    }
}

// ── POST /api/alert/test — fire a test webhook ─────────────────────────────
// Optional body {"url":...,"service":...} lets the dashboard test the values
// currently in the form (before saving); otherwise the saved settings are used.
static void handleAlertTest() {
    if (!beginApi()) return;
    if (!checkAuth()) return;
    String url, svc;
    String body = httpServer.arg("plain");
    if (body.length()) {
        StaticJsonDocument<384> doc;
        if (!deserializeJson(doc, body)) {
            url = doc["url"] | "";
            svc = doc["service"] | "";
        }
    }
    if (url.length() == 0 && Settings.alertUrl.length() == 0) {
        httpServer.send(400, "application/json",
            "{\"success\":false,\"error\":\"No webhook URL set\"}");
        return;
    }
    bool ok = alertSendTo(url, svc,
                          "\xE2\x9C\x85 NerdMiner test alert \xE2\x80\x94 notifications are working.");
    httpServer.send(ok ? 200 : 502, "application/json",
        ok ? "{\"success\":true}"
           : "{\"success\":false,\"error\":\"Webhook POST failed — check URL/service\"}");
}

// ── 404 handler ────────────────────────────────────────────────────────────
static void handleNotFound() {
    if (!beginApi()) return;
    if (httpServer.method() == HTTP_OPTIONS) { handleOptions(); return; }
    httpServer.send(404, "application/json", "{\"error\":\"Not found\"}");
}

// ── WebUI FreeRTOS task ────────────────────────────────────────────────────
// GET /api/history?range=1h|6h|24h|7d|30d — downsampled hashrate ring.
// Returns {"range","step"(seconds),"khs":[oldest..newest]}.
static void handleApiHistory() {
    if (!beginApi()) return;
    String r = httpServer.hasArg("range") ? httpServer.arg("range") : String("24h");
    int idx = -1;
    for (int i = 0; i < 5; i++) if (r == HIST_RANGE[i]) { idx = i; break; }
    if (idx < 0) { httpServer.send(400, "application/json", "{\"error\":\"bad range\"}"); return; }

    uint16_t cap = HIST_CAP[idx], cnt = histCount[idx], head = histHead[idx];
    uint16_t start = (cnt < cap) ? 0 : head;   // oldest sample
    String out;
    out.reserve((size_t)cnt * 6 + 48);
    out += "{\"range\":\""; out += HIST_RANGE[idx];
    out += "\",\"step\":"; out += (HIST_STEPMS[idx] / 1000UL);
    out += ",\"khs\":[";
    for (uint16_t k = 0; k < cnt; k++) {
        if (k) out += ',';
        out += histBuf[idx][(uint16_t)((start + k) % cap)];
    }
    out += "]}";
    httpServer.send(200, "application/json", out);
}

// GET /api/events?since=<epoch> — append-only event ring, newest-inclusive of
// events strictly after `since`. Fixes the read-and-clear latch race.
static void handleApiEvents() {
    if (!beginApi()) return;
    uint32_t since = httpServer.hasArg("since")
        ? (uint32_t)strtoul(httpServer.arg("since").c_str(), nullptr, 10) : 0;

    // Snapshot under the lock, then build JSON outside it.
    WebEvent snap[EVR_CAP];
    uint8_t cnt, head;
    portENTER_CRITICAL(&evrMux);
    cnt = evrCount; head = evrHead;
    memcpy(snap, evrBuf, sizeof(evrBuf));
    portEXIT_CRITICAL(&evrMux);

    uint8_t start = (cnt < EVR_CAP) ? 0 : head;
    String out; out.reserve((size_t)cnt * 48 + 8);
    out += '[';
    bool first = true;
    for (uint8_t k = 0; k < cnt; k++) {
        const WebEvent& e = snap[(uint8_t)((start + k) % EVR_CAP)];
        if (e.t <= since || e.kind == 0 || e.kind >= (uint8_t)(sizeof(EVR_KIND)/sizeof(EVR_KIND[0]))) continue;
        if (!first) out += ',';
        first = false;
        char buf[80];
        snprintf(buf, sizeof(buf), "{\"t\":%lu,\"kind\":\"%s\",\"diff\":%.4f}",
                 (unsigned long)e.t, EVR_KIND[e.kind], (double)e.diff);
        out += buf;
    }
    out += ']';
    httpServer.send(200, "application/json", out);
}

static void webui_task(void* pvParameters) {
    (void)pvParameters;
    Serial.printf("[WEBUI] Task started — heap: %u bytes free\n", esp_get_free_heap_size());

    // Collect headers needed for auth / content-type
    const char* hdrs[] = { "X-API-Token", "Authorization", "Content-Type", "Origin" };
    httpServer.collectHeaders(hdrs, 4);

    // Route table
    httpServer.on("/",              HTTP_GET,     handleRoot);
    httpServer.on("/api/status",    HTTP_GET,     handleApiStatus);
    httpServer.on("/api/system",    HTTP_GET,     handleApiSystem);
    httpServer.on("/api/config",    HTTP_GET,     handleApiConfigGet);
    httpServer.on("/api/config",    HTTP_POST,    handleApiConfigPost);
    httpServer.on("/api/pools",     HTTP_GET,     handleApiPools);
    httpServer.on("/api/history",   HTTP_GET,     handleApiHistory);
    httpServer.on("/api/events",    HTTP_GET,     handleApiEvents);
    httpServer.on("/api/fleet",     HTTP_GET,     handleApiFleetGet);
    httpServer.on("/api/fleet",     HTTP_POST,    handleApiFleetPost);
    httpServer.on("/api/discover",  HTTP_GET,     handleApiDiscover);
    httpServer.on("/api/password",  HTTP_POST,    handleApiPassword);
    httpServer.on("/api/restart",   HTTP_POST,    handleApiRestart);
    httpServer.on("/api/reset",     HTTP_POST,    handleApiReset);
    httpServer.on("/api/pool/test", HTTP_GET,     handlePoolTest);
    httpServer.on("/api/alert/test",HTTP_POST,    handleAlertTest);
    httpServer.on("/api/ota",       HTTP_POST,    handleOtaComplete, handleOtaUpload);

    // Catch-all (also handles CORS preflight)
    httpServer.onNotFound(handleNotFound);

    httpServer.begin(WEBUI_PORT);
    Serial.printf("[WEBUI] Ready — http://%s:%d/ (stack HWM: %u)\n",
        WiFi.localIP().toString().c_str(), WEBUI_PORT,
        uxTaskGetStackHighWaterMark(NULL));

    // mDNS starts lazily once WiFi is connected (setup may run before that)
    // and restarts after every reconnect — the responder binds to the netif/IP
    // at begin() time, so a DHCP change would otherwise leave it stale.
    // Announces nerdminer-xxxx.local plus the _nerdminer._tcp service that
    // /api/discover on other miners queries for.
    bool wifiWasConnected = false;

    while (true) {
        bool wifiNow = (WiFi.status() == WL_CONNECTED);
        bool wifiJustUp = (wifiNow && !wifiWasConnected);
        if (wifiJustUp) {
            uint8_t mac[6]; WiFi.macAddress(mac);
            char host[24];
            snprintf(host, sizeof(host), "nerdminer-%02x%02x", mac[4], mac[5]);
            MDNS.end();
            if (MDNS.begin(host)) {
                MDNS.addService("nerdminer", "tcp", WEBUI_PORT);
                MDNS.addService("http", "tcp", WEBUI_PORT);
                Serial.printf("[WEBUI] mDNS responder: http://%s.local/\n", host);
            } else {
                Serial.println("[WEBUI] mDNS start failed");
            }
        }
#ifdef ENABLE_WIREGUARD
        wgManagerTick(wifiNow, wifiJustUp);
#endif
        wifiWasConnected = wifiNow;
        if (wifiNow) webuiClockReady();   // seed the clock once NTP is up
        historySample();          // append to the hashrate rings on their cadence
        httpServer.handleClient();
        vTaskDelay(10 / portTICK_PERIOD_MS);
    }
}

// ── Public API ─────────────────────────────────────────────────────────────

void webui_init() {
    BaseType_t res = xTaskCreatePinnedToCore(
        webui_task, "WebUI",
        16384,   // 16KB: generous stack for HTTP parsing + JSON + large PROGMEM sends
        nullptr,
        3,       // priority 3: above miners (1) but below Stratum (4) and Monitor (5)
        nullptr,
        1        // core 1 (WiFi core)
    );
    if (res != pdPASS) {
        Serial.printf("[WEBUI] ERROR: xTaskCreate failed (free heap: %u)\n", esp_get_free_heap_size());
    }
    alerts_init();   // webhook notifications (inert until a URL is configured)
}

void webui_notify_share_accepted()  { ev_share_accepted  = true; pushWebEvent(1); }
void webui_notify_share_rejected()  { ev_share_rejected  = true; pushWebEvent(2); }
void webui_notify_pool_disconnected() { ev_pool_disconnect = true; pushWebEvent(3); }
void webui_notify_pool_switched(bool toBackup) { pushWebEvent(toBackup ? 4 : 5); }

#endif // ENABLE_WEBUI
