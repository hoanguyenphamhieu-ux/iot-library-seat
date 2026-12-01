// ota.cpp - OTA qua HTTP Device API cua CoreIOT (ThingsBoard).
//
// API dung (token = access token cua chinh ghe, vd Seat-01):
//   GET  https://<host>/api/v1/<token>/attributes?sharedKeys=fw_title,fw_version,...
//   GET  https://<host>/api/v1/<token>/firmware?title=<t>&version=<v>     -> file .bin
//   POST https://<host>/api/v1/<token>/telemetry  {"fw_state":"DOWNLOADING",...}
// fw_state theo quy uoc ThingsBoard: DOWNLOADING, DOWNLOADED, VERIFIED, UPDATING, UPDATED, FAILED.
#include "ota.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_now.h>
#include <mbedtls/md.h>

#include "config.h"
#include "secrets.h"
#include "status_led.h"

#if SEAT_ID == 1
#define SEAT_TOKEN SEAT1_TOKEN
#elif SEAT_ID == 2
#define SEAT_TOKEN SEAT2_TOKEN
#else
#error "Chua co token cho SEAT_ID nay - them SEATx_TOKEN vao secrets.h"
#endif

static WiFiClientSecure tls;

struct FwInfo {
  String title, version, checksum, algo;
  uint32_t size = 0;
};

static String currentVersion() { return String(FW_VERSION_MAJOR) + "." + String(FW_VERSION_MINOR); }

static String apiUrl(const String &path) {
  return String("https://") + CLOUD_HOST + "/api/v1/" + SEAT_TOKEN + path;
}

[[noreturn]] static void rebootNow(uint32_t waitMs) {
  delay(waitMs);
  ESP.restart();
  while (true) {}
}

// ---------------------------------------------------------------- WiFi
static bool wifiConnect(uint32_t timeoutMs) {
  WiFi.persistent(false);  // khong luu WiFi vao flash, de lan khoi dong sau khong tu vao WiFi (lech kenh ESP-NOW)
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.printf("# [OTA] Dang vao WiFi \"%s\"", WIFI_SSID);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < timeoutMs) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("# [OTA] Khong vao duoc WiFi: kiem tra WIFI_SSID/WIFI_PASS, WiFi phai la 2.4 GHz");
    return false;
  }
  Serial.printf("# [OTA] Da vao WiFi, IP %s, kenh %d, RSSI %d dBm\n", WiFi.localIP().toString().c_str(),
                WiFi.channel(), WiFi.RSSI());
  tls.setInsecure();  // khong kiem chung chi server (han che: ghi vao bao cao)
  return true;
}

// ---------------------------------------------------------------- bao trang thai len CoreIOT
static void report(const char *state, const char *error = nullptr) {
  JsonDocument doc;
  doc["fw_state"] = state;
  doc["current_fw_title"] = OTA_FW_TITLE;
  doc["current_fw_version"] = currentVersion();
  if (error) doc["fw_error"] = error;
  String body;
  serializeJson(doc, body);

  HTTPClient http;
  if (!http.begin(tls, apiUrl("/telemetry"))) return;
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(body);
  http.end();
  Serial.printf("# [OTA] fw_state=%s%s%s (HTTP %d)\n", state, error ? " loi: " : "", error ? error : "",
                code);
}

// ---------------------------------------------------------------- hoi firmware duoc gan
static bool fetchFwInfo(FwInfo &fw) {
  HTTPClient http;
  if (!http.begin(tls, apiUrl("/attributes?sharedKeys=fw_title,fw_version,fw_size,fw_checksum,"
                              "fw_checksum_algorithm"))) {
    return false;
  }
  int code = http.GET();
  if (code != 200) {
    Serial.printf("# [OTA] Doc attributes loi HTTP %d (401 = sai token, 404 = server khong ho tro HTTP API)\n",
                  code);
    http.end();
    return false;
  }
  String body = http.getString();
  http.end();
  Serial.printf("# [OTA] attributes: %s\n", body.c_str());

  JsonDocument doc;
  if (deserializeJson(doc, body)) return false;
  JsonObject s = doc["shared"];
  fw.title = (const char *)(s["fw_title"] | "");
  fw.version = (const char *)(s["fw_version"] | "");
  fw.checksum = (const char *)(s["fw_checksum"] | "");
  fw.algo = (const char *)(s["fw_checksum_algorithm"] | "");
  fw.size = s["fw_size"] | 0;
  return true;
}

// ---------------------------------------------------------------- tai + ghi + kiem checksum
static bool downloadAndFlash(const FwInfo &fw, const char *&err) {
  static char errBuf[64];
  mbedtls_md_type_t mdType = MBEDTLS_MD_NONE;
  if (fw.algo.equalsIgnoreCase("SHA256")) mdType = MBEDTLS_MD_SHA256;
  else if (fw.algo.equalsIgnoreCase("MD5")) mdType = MBEDTLS_MD_MD5;
  else if (fw.algo.equalsIgnoreCase("SHA384")) mdType = MBEDTLS_MD_SHA384;
  else if (fw.algo.equalsIgnoreCase("SHA512")) mdType = MBEDTLS_MD_SHA512;
  if (mdType == MBEDTLS_MD_NONE) {
    err = "thuat toan checksum khong ho tro (chon SHA256 hoac MD5)";
    return false;
  }

  HTTPClient http;
  http.setTimeout(20000);
  if (!http.begin(tls, apiUrl("/firmware?title=" + fw.title + "&version=" + fw.version))) {
    err = "khong tao duoc ket noi";
    return false;
  }
  int code = http.GET();
  if (code != 200) {
    snprintf(errBuf, sizeof(errBuf), "tai firmware loi HTTP %d", code);
    err = errBuf;
    http.end();
    return false;
  }
  int len = http.getSize();  // -1 neu server khong bao do dai
  if (len > 0 && (uint32_t)len != fw.size) {
    snprintf(errBuf, sizeof(errBuf), "kich thuoc %d khac fw_size %lu", len, (unsigned long)fw.size);
    err = errBuf;
    http.end();
    return false;
  }
  if (!Update.begin(fw.size)) {
    snprintf(errBuf, sizeof(errBuf), "Update.begin: %s", Update.errorString());
    err = errBuf;
    http.end();
    return false;
  }

  mbedtls_md_context_t md;
  mbedtls_md_init(&md);
  mbedtls_md_setup(&md, mbedtls_md_info_from_type(mdType), 0);
  mbedtls_md_starts(&md);

  WiFiClient *stream = http.getStreamPtr();
  static uint8_t buf[2048];
  uint32_t got = 0, lastData = millis(), lastPct = 0;
  bool led = false;
  while (got < fw.size && millis() - lastData < 20000) {
    size_t avail = stream->available();
    if (avail == 0) {
      if (!http.connected()) break;
      delay(2);
      continue;
    }
    size_t want = avail < sizeof(buf) ? avail : sizeof(buf);
    if (want > fw.size - got) want = fw.size - got;
    int n = stream->read(buf, want);
    if (n <= 0) continue;
    if (Update.write(buf, n) != (size_t)n) {
      snprintf(errBuf, sizeof(errBuf), "ghi flash loi: %s", Update.errorString());
      err = errBuf;
      break;
    }
    mbedtls_md_update(&md, buf, n);
    got += n;
    lastData = millis();
    uint32_t pct = (uint64_t)got * 100 / fw.size;
    if (pct >= lastPct + 10) {
      lastPct = pct - pct % 10;
      Serial.printf("# [OTA] Da tai %lu/%lu byte (%lu%%)\n", (unsigned long)got, (unsigned long)fw.size,
                    (unsigned long)pct);
      led = !led;
      ledShow(led ? LedColor::Blue : LedColor::Off);
    }
  }
  http.end();

  uint8_t digest[64];
  mbedtls_md_finish(&md, digest);
  size_t dlen = mbedtls_md_get_size(mbedtls_md_info_from_type(mdType));
  mbedtls_md_free(&md);

  if (got != fw.size) {
    if (err == nullptr) {
      snprintf(errBuf, sizeof(errBuf), "tai thieu: %lu/%lu byte", (unsigned long)got, (unsigned long)fw.size);
      err = errBuf;
    }
    Update.abort();
    return false;
  }
  report("DOWNLOADED");

  char hex[129];
  for (size_t i = 0; i < dlen; i++) sprintf(hex + 2 * i, "%02x", digest[i]);
  hex[2 * dlen] = '\0';
  if (!fw.checksum.equalsIgnoreCase(hex)) {
    Serial.printf("# [OTA] Checksum sai: tinh duoc %s, server %s\n", hex, fw.checksum.c_str());
    err = "checksum khong khop";
    Update.abort();
    return false;
  }
  report("VERIFIED");

  report("UPDATING");
  if (!Update.end(true)) {
    snprintf(errBuf, sizeof(errBuf), "Update.end: %s", Update.errorString());
    err = errBuf;
    return false;
  }
  return true;
}

// ---------------------------------------------------------------- API
void otaRun() {
  Serial.printf("\n# [OTA] ===== Bat dau OTA, firmware hien tai %s %s =====\n", OTA_FW_TITLE,
                currentVersion().c_str());
  ledShow(LedColor::Blue);
  esp_now_deinit();  // tam bo ESP-NOW: vao WiFi se doi kenh
  WiFi.disconnect();

  if (!wifiConnect(20000)) rebootNow(1000);

  FwInfo fw;
  if (!fetchFwInfo(fw)) {
    report("FAILED", "khong doc duoc thong tin firmware");
    rebootNow(1000);
  }
  if (fw.version.length() == 0) {
    report("FAILED", "chua gan firmware cho thiet bi tren CoreIOT");
    rebootNow(1000);
  }
  if (fw.size == 0) {
    report("FAILED", "fw_size = 0");
    rebootNow(1000);
  }
  if (fw.title != OTA_FW_TITLE) {
    report("FAILED", "fw_title khong dung (phai la " OTA_FW_TITLE ")");
    rebootNow(1000);
  }
  if (fw.version == currentVersion()) {
    Serial.println("# [OTA] Da la phien ban moi nhat, khong can tai");
    report("UPDATED");
    rebootNow(1000);
  }

  Serial.printf("# [OTA] Firmware moi: %s %s, %lu byte, %s\n", fw.title.c_str(), fw.version.c_str(),
                (unsigned long)fw.size, fw.algo.c_str());
  report("DOWNLOADING");
  const char *err = nullptr;
  if (!downloadAndFlash(fw, err)) {
    report("FAILED", err ? err : "loi khong ro");
    rebootNow(1000);
  }

  // Ghi nho de lan khoi dong sau bao UPDATED (chi biet chac chan khi firmware moi da chay)
  Preferences prefs;
  prefs.begin("ota", false);
  prefs.putString("pending", fw.version);
  prefs.end();
  Serial.println("# [OTA] Ghi xong, khoi dong lai vao firmware moi...");
  rebootNow(500);
}

void otaOnBoot() {
  Preferences prefs;
  prefs.begin("ota", false);
  String pending = prefs.getString("pending", "");
  if (pending.length() == 0) {
    prefs.end();
    return;
  }
  prefs.remove("pending");
  prefs.end();

  Serial.printf("# [OTA] Vua cap nhat (cho %s, dang chay %s), bao ket qua len CoreIOT\n", pending.c_str(),
                currentVersion().c_str());
  ledShow(LedColor::Blue);
  if (wifiConnect(15000)) {
    if (pending == currentVersion()) report("UPDATED");
    else report("FAILED", "phien ban sau khi khoi dong khong khop");
  }
  WiFi.disconnect(true);  // tat WiFi STA, linkBegin() se bat lai o kenh ESP-NOW
  delay(200);
}
