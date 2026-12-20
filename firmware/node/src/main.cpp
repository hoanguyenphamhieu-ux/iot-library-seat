// main.cpp - Firmware node ghe (vai A).
//
// Mot file nguon, 4 che do, chon bang env trong platformio.ini:
//   APP_MODE_HELLO   : in MAC, flash, PSRAM, phien ban core; chay thu LED 4 mau
//   APP_MODE_SENSORS : quet I2C, in radar + ToF 5 lan/giay de kiem tra va hieu chinh
//   APP_MODE_COLLECT : in 19 so CSV 10 lan/giay cho edge-impulse-data-forwarder (buoc A7)
//   (mac dinh)       : firmware day du - may trang thai + LED + ESP-NOW
#include <Arduino.h>
#include <esp_arduino_version.h>

#include "config.h"
#include "board_pins.h"
#include "seat_packet.h"
#include "sensors.h"
#include "status_led.h"
#if defined(USE_TINYML)
#include "tinyml.h"
#endif

#if !defined(APP_MODE_HELLO) && !defined(APP_MODE_SENSORS) && !defined(APP_MODE_COLLECT)
#include "link.h"
#include "ota.h"
#endif
#if defined(APP_MODE_HELLO)
#include <WiFi.h>
#endif

static void waitForSerial() {
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 3000) delay(10);  // cho mo Serial Monitor toi da 3 giay
}

static const char *stateName(uint8_t s) {
  switch (s) {
    case ST_EMPTY:       return "EMPTY";
    case ST_OCCUPIED:    return "OCCUPIED";
    case ST_OBJECT_ONLY: return "OBJECT_ONLY";
    default:             return "?";
  }
}

// =====================================================================
#if defined(APP_MODE_HELLO)
// =====================================================================
void setup() {
  Serial.begin(115200);
  waitForSerial();
  WiFi.mode(WIFI_STA);
  Serial.println();
  Serial.println("===== YoloUNO HELLO =====");
  Serial.printf("MAC (chep vao secrets.h): %s\n", WiFi.macAddress().c_str());
  Serial.printf("Flash: %u byte (8 MB = 8388608, 4 MB = 4194304)\n", ESP.getFlashChipSize());
  Serial.printf("PSRAM: %u byte\n", ESP.getPsramSize());
  Serial.printf("Arduino core: %d.%d.%d\n", ESP_ARDUINO_VERSION_MAJOR, ESP_ARDUINO_VERSION_MINOR,
                ESP_ARDUINO_VERSION_PATCH);
  ledBegin();
}

void loop() {
  static const LedColor seq[] = {LedColor::Green, LedColor::Red, LedColor::Orange, LedColor::Yellow};
  static const char *names[] = {"xanh la (EMPTY)", "do (OCCUPIED)", "cam (OBJECT_ONLY)", "vang (canh bao)"};
  static uint8_t i = 0;
  ledShow(seq[i]);
  Serial.printf("LED: %s   |   MAC: %s\n", names[i], WiFi.macAddress().c_str());
  i = (i + 1) % 4;
  delay(1500);
}

// =====================================================================
#elif defined(APP_MODE_SENSORS)
// =====================================================================
void setup() {
  Serial.begin(115200);
  waitForSerial();
  Serial.println("\n===== KIEM TRA CAM BIEN =====");
  ledBegin();
  i2cScan();
  bool tof = tofBegin();
  bool rad = radarBegin();
  if (rad) radarApplyMaxGate(RADAR_MAX_GATE, RADAR_NO_ONE_WINDOW_S);
  Serial.printf("# radar=%s tof=%s\n", rad ? "OK" : "LOI", tof ? "OK" : "LOI");
}

void loop() {
  radarPoll();
  tofPoll();
  static uint32_t last = 0;
  if (millis() - last < 200) return;
  last = millis();

  const RadarFrame &r = radarFrame();
  uint16_t mm = tofMm();
  bool object = mm < TOF_OBJECT_MM;
  ledShow(r.presence ? LedColor::Red : (object ? LedColor::Orange : LedColor::Green));

  Serial.printf("radar[%s] pres=%d mov=%d sta=%d | tof=%4u mm %s | movE=",
                radarFresh() ? "ok " : "---", r.presence, r.moving, r.stationary, mm,
                object ? "(CO VAT)" : "        ");
  for (int g = 0; g < 9; g++) Serial.printf("%4u", r.moveE[g]);
  Serial.print(" | staE=");
  for (int g = 0; g < 9; g++) Serial.printf("%4u", r.stillE[g]);
  Serial.println();
}

// =====================================================================
#elif defined(APP_MODE_COLLECT)
// =====================================================================
// Chi in dong so lieu, KHONG in gi khac, de edge-impulse-data-forwarder doc duoc.
void setup() {
  Serial.begin(115200);
  waitForSerial();
  ledBegin();
  tofBegin();
  if (radarBegin()) radarApplyMaxGate(RADAR_MAX_GATE, RADAR_NO_ONE_WINDOW_S);
  ledShow(LedColor::Blue);
}

void loop() {
  radarPoll();
  tofPoll();
  static uint32_t last = 0;
  if (millis() - last < SAMPLE_PERIOD_MS) return;
  last = millis();
  const RadarFrame &r = radarFrame();
  for (int g = 0; g < 9; g++) Serial.printf("%u,", r.moveE[g]);
  for (int g = 0; g < 9; g++) Serial.printf("%u,", r.stillE[g]);
  Serial.printf("%u\n", tofMm());
}

// =====================================================================
#elif defined(APP_MODE_RADAR_RAW)
// =====================================================================
// Chan doan: in thang byte nhan tu LD2410C, khong dung thu vien.
void setup() {
  Serial.begin(115200);
  waitForSerial();
  Serial.println("\n===== RADAR RAW: in byte nhan tu LD2410C =====");
  Serial1.begin(256000, SERIAL_8N1, RADAR_RX_PIN, RADAR_TX_PIN);
}

void loop() {
  static uint32_t count = 0, last = 0;
  while (Serial1.available()) {
    uint8_t b = (uint8_t)Serial1.read();
    count++;
    if (count <= 64) Serial.printf("%02X ", b);
  }
  if (millis() - last >= 1000) {
    last = millis();
    Serial.printf("\n# da nhan %lu byte\n", (unsigned long)count);
  }
}

// =====================================================================
#else  // FIRMWARE DAY DU
// =====================================================================
static uint16_t seq = 0;
static uint8_t acceptedState = ST_EMPTY;   // trang thai da qua chong nhieu
static uint8_t candidateState = ST_EMPTY;  // trang thai vua tinh, dang cho du 3 giay
static uint32_t candidateSince = 0;
static uint32_t objectSince = 0;           // thoi diem vao OBJECT_ONLY
static uint8_t aiLabel = AI_EMPTY;
static uint8_t aiConf = 0;
static bool warning = false;               // dang bi canh bao (nhan CMD_WARN on)
static uint32_t lastSendMs = 0;

static uint16_t objSecs() {
  if (acceptedState != ST_OBJECT_ONLY) return 0;
  uint32_t s = (millis() - objectSince) / 1000;
  return s > 65535 ? 65535 : (uint16_t)s;
}

static LedColor colorFor(uint8_t state) {
  switch (state) {
    case ST_OCCUPIED:    return LedColor::Red;
    case ST_OBJECT_ONLY: return LedColor::Orange;
    default:             return LedColor::Green;
  }
}

// Quyet dinh trang thai tuc thoi tu cam bien.
// Luat tren radar + ToF luon chay (de co ket qua du phong). Neu build co USE_TINYML (env node1) va
// model dang dung duoc, ket qua cua model thay cho luat.
static uint8_t decideByRules() {
  const RadarFrame &r = radarFrame();
  bool radarOk = radarFresh();
  bool object = tofMm() < TOF_OBJECT_MM;

  if (radarOk && r.moving)          { aiLabel = AI_PERSON_MOVE;  }
  else if (radarOk && r.stationary) { aiLabel = AI_PERSON_STILL; }
  else if (object)                  { aiLabel = AI_BAG;          }
  else                              { aiLabel = AI_EMPTY;        }
  aiConf = 0;  // 0 = dang dung luat, khong phai model

  bool person = radarOk && r.presence;
  if (person) return ST_OCCUPIED;
  if (object) return ST_OBJECT_ONLY;
  return ST_EMPTY;
}

#if defined(USE_TINYML)
// Dua 1 mau vao cua so cua model, dung 10 Hz.
static void tinymlSample() {
  const RadarFrame &r = radarFrame();
  tinymlPush(r.moveE[0], r.moveE[1], r.moveE[2], r.stillE[2], r.stillE[3], tofMm());
}

// Tra ve true neu model cho ket qua tin cay, khi do state/aiLabel/aiConf da duoc dien.
static bool decideByModel(uint8_t &state) {
  if (millis() < AI_WARMUP_MS) return false;       // radar chua on dinh
  if (!radarFresh() || !tofOk()) return false;     // thieu cam bien: dung luat
  TinyResult res;
  if (!tinymlClassify(res)) return false;

  static uint8_t n = 0;
  if (++n >= AI_LOG_EVERY) {
    n = 0;
    Serial.printf("# AI E=%.2f O=%.2f P=%.2f -> %u%% | dsp %lu us, nn %lu us\n", res.p[0], res.p[1],
                  res.p[2], res.conf, (unsigned long)res.dspUs, (unsigned long)res.nnUs);
  }
  if (res.conf < AI_MIN_CONF) return false;        // khong chac: de luat quyet dinh

  aiConf = res.conf;
  switch (res.cls) {
    case TINY_OCCUPIED:    state = ST_OCCUPIED;    aiLabel = AI_PERSON_STILL; break;
    case TINY_OBJECT_ONLY: state = ST_OBJECT_ONLY; aiLabel = AI_BAG;          break;
    default:               state = ST_EMPTY;       aiLabel = AI_EMPTY;        break;
  }
  return true;
}
#endif

static uint8_t decideRawState() {
  uint8_t ruleState = decideByRules();
#if defined(USE_TINYML)
  uint8_t state;
  if (decideByModel(state)) return state;
#endif
  return ruleState;
}

static void sendPacket(uint8_t type) {
  SeatPacket p = {};
  p.type = type;
  p.seat_id = SEAT_ID;
  p.seq = ++seq;
  p.state = acceptedState;
  p.ai_label = aiLabel;
  p.ai_conf = aiConf;
  p.tof_mm = tofMm();
  p.obj_secs = objSecs();
  p.fw_major = FW_VERSION_MAJOR;
  p.fw_minor = FW_VERSION_MINOR;
  linkSend(&p, sizeof(p));
  lastSendMs = millis();
  Serial.printf("# TX %s seq=%u state=%s ai=%u tof=%u obj_secs=%u\n",
                type == MSG_HELLO ? "HELLO" : "TELEM", p.seq, stateName(p.state), p.ai_label,
                p.tof_mm, p.obj_secs);
}

static void sendAck(const CmdPacket &cmd, bool ok) {
  CmdPacket ack = cmd;
  ack.type = MSG_ACK;
  ack.ok = ok ? 1 : 0;
  linkSend(&ack, sizeof(ack));
}

static void handleCommands() {
  CmdPacket cmd;
  while (linkPopCmd(cmd)) {
    if (cmd.cmd == CMD_WARN) {
      warning = cmd.arg != 0;
      Serial.printf("# RX WARN %s (rid=%u)\n", warning ? "ON" : "OFF", cmd.rid);
      sendAck(cmd, true);
    } else if (cmd.cmd == CMD_OTA) {
      Serial.printf("# RX OTA (rid=%u): nhan lenh, chuyen sang che do cap nhat\n", cmd.rid);
      sendAck(cmd, true);  // ACK truoc, vi sau do node roi ESP-NOW
      delay(300);          // cho goi ACK di xong
      otaRun();            // khong tro ve: tai firmware roi khoi dong lai
    } else {
      sendAck(cmd, false);
    }
  }
}

void setup() {
  Serial.begin(115200);
  waitForSerial();
  Serial.printf("\n===== NODE GHE Seat-%02d, fw %d.%d =====\n", SEAT_ID, FW_VERSION_MAJOR,
                FW_VERSION_MINOR);
  ledBegin();
  ledShow(LedColor::White);  // dang khoi dong
  otaOnBoot();               // neu vua OTA xong: vao WiFi bao UPDATED, roi moi bat ESP-NOW

  bool tof = tofBegin();
  bool rad = radarBegin();
  if (rad) radarApplyMaxGate(RADAR_MAX_GATE, RADAR_NO_ONE_WINDOW_S);
  bool link = linkBegin();
  if (!tof || !rad || !link) {
    Serial.println("# CANH BAO: co thanh phan loi, xem cac dong [..] o tren");
    ledShow(LedColor::Purple);  // tim = co loi khi khoi dong
    delay(2000);
  }
  candidateSince = millis();
  sendPacket(MSG_HELLO);
}

void loop() {
  radarPoll();
  tofPoll();
  handleCommands();

  uint32_t now = millis();

#if defined(MEASURE_LATENCY)
  {  // in moc ToF de do thoi gian doi trang thai
    static bool tofNear = false;
    bool n = tofMm() < TOF_OBJECT_MM;
    if (n != tofNear) {
      tofNear = n;
      Serial.printf("# TOF %s ms=%lu\n", n ? "NEAR" : "CLEAR", (unsigned long)now);
    }
  }
#endif

#if defined(USE_TINYML)
  // ---- lay mau cho model 10 lan/giay ----
  static uint32_t lastSample = 0;
  if (now - lastSample >= SAMPLE_PERIOD_MS) {
    lastSample = now;
    tinymlSample();
  }
#endif

  // ---- quyet dinh trang thai 2 lan/giay, co chong nhieu 3 giay ----
  static uint32_t lastDecide = 0;
  if (now - lastDecide >= DECIDE_PERIOD_MS) {
    lastDecide = now;
    uint8_t raw = decideRawState();
    if (raw != candidateState) {
      candidateState = raw;
      candidateSince = now;
    }
    if (candidateState != acceptedState && now - candidateSince >= DEBOUNCE_MS) {
      Serial.printf("# STATE %s -> %s\n", stateName(acceptedState), stateName(candidateState));
      #if defined(MEASURE_LATENCY)
          Serial.printf("# STATE %s -> %s ms=%lu\n", stateName(acceptedState), stateName(candidateState), (unsigned long)now);
      #endif
      acceptedState = candidateState;
      if (acceptedState == ST_OBJECT_ONLY) objectSince = now;
      else warning = false;  // nguoi quay lai hoac ghe trong: tu tat canh bao, khong cho lenh OFF
      sendPacket(MSG_TELEMETRY);  // gui ngay khi doi trang thai
    }
  }

  // ---- heartbeat ----
  if ((int32_t)(now - lastSendMs) >= (int32_t)HEARTBEAT_MS) sendPacket(MSG_TELEMETRY);

  // ---- LED ----
  ledUpdate(colorFor(acceptedState), warning);
}
#endif
