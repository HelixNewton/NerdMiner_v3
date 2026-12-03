// Raspberry Pi Pico W replacement for src/wManager.cpp.
//
// The ESP32 build uses tzapu's WiFiManager, which only runs on ESP chips. This
// file gives the Pico W the same behaviour with arduino-pico's WiFi, WebServer
// and DNSServer:
//   * first boot (no config): open the "NerdMinerAP" hotspot (password
//     "MineYourCoins") with a captive setup page for WiFi, pool and wallet;
//   * normal boot: join the saved network; if that fails for 40 s, open the
//     setup hotspot for 3 minutes, then reboot and try again;
//   * hold BOOTSEL for 5 s at any time: erase the settings and reboot into
//     setup (the Pico W has no other buttons).
// WiFi credentials are stored in config.json with the other settings, since
// there is no ESP NVS to keep them.
#ifdef ARDUINO_ARCH_RP2040

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

#include "wManager.h"
#include "monitor.h"
#include "mining.h"
#include "drivers/displays/display.h"
#include "drivers/storage/SDCard.h"
#include "drivers/storage/nvMemory.h"
#include "drivers/storage/storage.h"

TSettings Settings;
nvMemory nvMem;
extern monitor_data mMonitor;
extern SDCard SDCrd;

static const uint32_t CONNECT_TIMEOUT_MS = 40000;
static const uint32_t PORTAL_TIMEOUT_MS  = 180000;   // only when we already have a config
static const uint32_t BOOTSEL_RESET_MS   = 5000;

// ── Helpers ────────────────────────────────────────────────────────────────
static String htmlEscape(const String& in) {
    String out; out.reserve(in.length() + 8);
    for (size_t i = 0; i < in.length(); i++) {
        char c = in[i];
        switch (c) {
            case '&': out += F("&amp;"); break;
            case '<': out += F("&lt;"); break;
            case '>': out += F("&gt;"); break;
            case '"': out += F("&quot;"); break;
            case '\'': out += F("&#39;"); break;
            default: out += c;
        }
    }
    return out;
}

static bool hasWifiConfig() {
    return Settings.WifiSSID.length() > 0 && Settings.WifiSSID != DEFAULT_SSID;
}

static bool connectStation(uint32_t timeoutMs) {
    WiFi.mode(WIFI_STA);
    uint8_t mac[6]; WiFi.macAddress(mac);
    char host[24];
    snprintf(host, sizeof(host), "nerdminer-%02x%02x", mac[4], mac[5]);
    WiFi.setHostname(host);
    WiFi.setTimeout(timeoutMs);
    Serial.printf("[WIFI] Connecting to \"%s\"...\n", Settings.WifiSSID.c_str());
    WiFi.begin(Settings.WifiSSID.c_str(), Settings.WifiPW.c_str());
    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs) delay(250);
    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("[WIFI] Connected, IP: ");
        Serial.println(WiFi.localIP());
        return true;
    }
    Serial.println("[WIFI] Connection failed");
    return false;
}

// ── Setup portal ───────────────────────────────────────────────────────────
static WebServer* s_portal = nullptr;
static DNSServer* s_dns = nullptr;
static String s_scanOptions;
static bool s_saved = false;

static void scanNetworks() {
    s_scanOptions = "";
    int n = WiFi.scanNetworks();
    for (int i = 0; i < n && i < 20; i++) {
        String ssid = WiFi.SSID(i);
        if (ssid.length() == 0 || s_scanOptions.indexOf("\"" + htmlEscape(ssid) + "\"") >= 0) continue;
        s_scanOptions += "<option value=\"" + htmlEscape(ssid) + "\">";
    }
}

static void sendSetupPage() {
    String p;
    p.reserve(4096);
    p += F("<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
           "<title>NerdMiner setup</title><style>"
           "body{font-family:system-ui,sans-serif;background:#111;color:#eee;margin:0;padding:16px}"
           "main{max-width:420px;margin:auto}h1{font-size:1.4em}label{display:block;margin:14px 0 4px;font-size:.9em;color:#aaa}"
           "input{width:100%;box-sizing:border-box;padding:10px;border-radius:6px;border:1px solid #444;background:#1c1c1c;color:#eee;font-size:1em}"
           "input[type=checkbox]{width:auto;margin-right:8px}.cb{display:flex;align-items:center;margin-top:16px;color:#eee}"
           "button{margin-top:22px;width:100%;padding:12px;border:0;border-radius:6px;background:#f7931a;color:#111;font-weight:600;font-size:1em}"
           "small{color:#888}</style></head><body><main><h1>NerdMiner &middot; Pico W</h1>"
           "<form method='POST' action='/save'>");
    p += F("<label>WiFi network (2.4 GHz)</label><input name='ssid' list='nets' required value='");
    p += htmlEscape(hasWifiConfig() ? Settings.WifiSSID : String(""));
    p += F("'><datalist id='nets'>");
    p += s_scanOptions;
    p += F("</datalist><label>WiFi password</label><input name='pass' type='password' placeholder='");
    p += hasWifiConfig() ? F("(unchanged)") : F("");
    p += F("'><label>Pool URL</label><input name='pool' required value='");
    p += htmlEscape(Settings.PoolAddress);
    p += F("'><label>Pool port</label><input name='port' type='number' min='1' max='65535' required value='");
    p += String(Settings.PoolPort);
    p += F("'><label>Pool password <small>(optional)</small></label><input name='poolpass' value='");
    p += htmlEscape(String(Settings.PoolPassword));
    p += F("'><label>Your BTC address</label><input name='wallet' required value='");
    p += htmlEscape(String(Settings.BtcWallet));
    p += F("'><label>Time zone, hours from UTC (-12 to +14)</label><input name='tz' type='number' min='-12' max='14' value='");
    p += String(Settings.Timezone);
    p += F("'><label class='cb'><input type='checkbox' name='stats' value='T'");
    if (Settings.saveStats) p += F(" checked");
    p += F(">Save mining statistics to flash</label>"
           "<button type='submit'>Save and reboot</button></form>"
           "<p><small>Hold the Pico's BOOTSEL button for 5 seconds to erase these settings.</small></p>"
           "</main></body></html>");
    s_portal->send(200, "text/html", p);
}

static void handleSave() {
    String ssid = s_portal->arg("ssid"); ssid.trim();
    if (ssid.length() == 0) { s_portal->send(400, "text/plain", "WiFi network is required"); return; }
    if (ssid != Settings.WifiSSID || s_portal->arg("pass").length() > 0) Settings.WifiPW = s_portal->arg("pass");
    Settings.WifiSSID = ssid;
    String pool = s_portal->arg("pool"); pool.trim();
    if (pool.length()) Settings.PoolAddress = pool;
    int port = s_portal->arg("port").toInt();
    if (port > 0 && port < 65536) Settings.PoolPort = port;
    strncpy(Settings.PoolPassword, s_portal->arg("poolpass").c_str(), sizeof(Settings.PoolPassword) - 1);
    Settings.PoolPassword[sizeof(Settings.PoolPassword) - 1] = 0;
    String wallet = s_portal->arg("wallet"); wallet.trim();
    strncpy(Settings.BtcWallet, wallet.c_str(), sizeof(Settings.BtcWallet) - 1);
    Settings.BtcWallet[sizeof(Settings.BtcWallet) - 1] = 0;
    Settings.Timezone = constrain((int)s_portal->arg("tz").toInt(), -12, 14);
    Settings.saveStats = s_portal->arg("stats") == "T";

    bool ok = nvMem.saveConfig(&Settings);
    s_portal->send(200, "text/html",
        ok ? F("<!DOCTYPE html><html><body style='font-family:sans-serif;background:#111;color:#eee;padding:24px'>"
               "<h2>Saved</h2><p>The miner is rebooting and joining your WiFi. You can close this page.</p></body></html>")
           : F("<html><body><h2>Could not save settings</h2></body></html>"));
    Serial.println(ok ? "[SETUP] Settings saved" : "[SETUP] ERROR saving settings");
    s_saved = ok;
}

static void handleCaptive() {
    // Any unknown URL (OS connectivity checks included) lands on the setup page
    s_portal->sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
    s_portal->send(302, "text/plain", "");
}

// Runs the setup hotspot until settings are saved (then reboots) or, when
// timeoutMs > 0, until it times out (then returns).
static void runSetupPortal(uint32_t timeoutMs) {
    drawSetupScreen();
    mMonitor.NerdStatus = NM_waitingConfig;

    WiFi.mode(WIFI_STA);
    scanNetworks();

    WiFi.softAP(DEFAULT_SSID, DEFAULT_WIFIPW);
    delay(500);
    IPAddress ip = WiFi.softAPIP();
    Serial.printf("[SETUP] Hotspot \"%s\" (password \"%s\"), open http://%s/\n",
                  DEFAULT_SSID, DEFAULT_WIFIPW, ip.toString().c_str());

    s_dns = new DNSServer();
    s_dns->start(53, "*", ip);
    s_portal = new WebServer(80);
    s_portal->on("/", HTTP_GET, sendSetupPage);
    s_portal->on("/save", HTTP_POST, handleSave);
    s_portal->onNotFound(handleCaptive);
    s_portal->begin();

    uint32_t start = millis();
    while (!s_saved && (timeoutMs == 0 || millis() - start < timeoutMs)) {
        s_dns->processNextRequest();
        s_portal->handleClient();
        if (BOOTSEL) {   // allow a reset from the portal too
            uint32_t t = millis();
            while (BOOTSEL && millis() - t < BOOTSEL_RESET_MS) delay(20);
            if (millis() - t >= BOOTSEL_RESET_MS) reset_configuration();
        }
        delay(5);
    }

    if (s_saved) {
        delay(1500);   // let the reply reach the phone
        rp2040.reboot();
    }
    Serial.println("[SETUP] Portal timed out, rebooting to retry WiFi");
    rp2040.reboot();
}

// ── Public API (same as wManager.h on ESP32) ───────────────────────────────
void reset_configuration() {
    Serial.println("Erasing Config, restarting");
    nvMem.deleteConfig();
    resetStat();
    rp2040.reboot();
}

void init_WifiManager() {
#ifdef MONITOR_SPEED
    Serial.begin(MONITOR_SPEED);
#else
    Serial.begin(115200);
#endif

    bool haveConfig = nvMem.loadConfig(&Settings);
    if (!haveConfig && SDCrd.loadConfigFile(&Settings)) {
        SDCrd.SD2nvMemory(&nvMem, &Settings);   // reboots on success
    }
    SDCrd.terminate();

    if (!haveConfig || !hasWifiConfig()) {
        Serial.println("[SETUP] No configuration, starting setup hotspot");
        runSetupPortal(0);   // never returns
    }

    mMonitor.NerdStatus = NM_Connecting;
    if (!connectStation(CONNECT_TIMEOUT_MS)) {
        runSetupPortal(PORTAL_TIMEOUT_MS);   // reboots when done
    }

    Serial.println("Pool: " + Settings.PoolAddress + ":" + String(Settings.PoolPort));
    Serial.println(String("Wallet: ") + Settings.BtcWallet);
}

static int s_oldStatus = -1;
static uint32_t s_lostSince = 0;
static uint32_t s_bootselSince = 0;
static uint32_t s_lastBootselPoll = 0;

void wifiManagerProcess() {
    uint32_t now = millis();

    int status = WiFi.status();
    if (status != s_oldStatus) {
        if (status == WL_CONNECTED) Serial.println("CONNECTED - Current ip: " + WiFi.localIP().toString());
        else { Serial.print("[Error] - current status: "); Serial.println(status); }
        s_oldStatus = status;
    }

    // Rejoin after a lost connection (the CYW43 driver does not retry by itself)
    if (status != WL_CONNECTED) {
        if (s_lostSince == 0) s_lostSince = now;
        if (now - s_lostSince > 15000) {
            Serial.println("[WIFI] Reconnecting...");
            WiFi.disconnect();
            connectStation(20000);
            s_lostSince = 0;
        }
    } else {
        s_lostSince = 0;
    }

    // BOOTSEL long press = factory reset. Reading BOOTSEL briefly pauses flash
    // access on both cores, so poll it only twice a second to keep hashrate.
    if (now - s_lastBootselPoll >= 500) {
        s_lastBootselPoll = now;
        if (BOOTSEL) {
            if (s_bootselSince == 0) { s_bootselSince = now; Serial.println("[BOOTSEL] Hold 5 s to erase settings"); }
            else if (now - s_bootselSince >= BOOTSEL_RESET_MS) reset_configuration();
        } else {
            s_bootselSince = 0;
        }
    }
}

#endif  // ARDUINO_ARCH_RP2040
