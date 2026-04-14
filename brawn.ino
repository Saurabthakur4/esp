/*
 * V2.0 DUAL-CORE UPS SUPERVISOR — THE BRAWN (ESP32-WROOM-32)
 * Revision: R8 (Cleaned & Optimized)
 * Role: Hardware relay engine, ADC reader, button handler. No opto outputs.
 * No Wi-Fi. No OTA. No RTOS tasks. Pure deterministic loop.
 * Controlled entirely by Brain (ESP32-S3) via UART JSON bridge.
 *
 * ─────────────────────────────────────────────────────────────────────────────
 * UART PROTOCOL — BRAIN → BRAWN (commands, newline-terminated JSON):
 *
 * {"cmd":"TELEMETRY","tgt":"ALL","val":0}
 * → triggers sendTelemetry() — Brain calls this every ~2000ms
 *
 * {"cmd":"RELAY","tgt":"UPS","val":1,"dur":80}
 * → SET latch pulse for <dur> ms (UPS relay ON)
 * {"cmd":"RELAY","tgt":"UPS","val":0,"dur":80}
 * → RESET latch pulse for <dur> ms (UPS relay OFF)
 * {"cmd":"RELAY","tgt":"BAT","val":1}
 * → BAT_SW LOW  (Active LOW module: NO = Main UPS)
 * {"cmd":"RELAY","tgt":"BAT","val":0}
 * → BAT_SW HIGH (Active LOW module: NC = Network Pack, safe default)
 * {"cmd":"RELAY","tgt":"SPK","val":1}
 * → SPEAKER_PIN HIGH (Active HIGH SSR: Speaker ON)
 * {"cmd":"RELAY","tgt":"SPK","val":0}
 * → SPEAKER_PIN LOW  (Active HIGH SSR: Speaker OFF)
 *
 * NOTE: All OPTO commands removed as of R8. NAS and PC both use WOL/TCP from Brain.
 * GPIO14 (was NAS_OPTO) is now free.
 *
 * ─────────────────────────────────────────────────────────────────────────────
 * UART PROTOCOL — BRAWN → BRAIN (responses):
 *
 * Telemetry: {"v_net":13.35,"v_ups":13.60,"ac_mains":true,"ups_mains":true,"spk":false,"p110":true,"chg":false}
 * Button:    {"btn_dur":350}   — sent on button RELEASE with hold duration in ms
 * Button2:   {"btn2_dur":400}  — sent on second button release
 *
 * ─────────────────────────────────────────────────────────────────────────────
 * HARDWARE PINOUT (ESP32-WROOM-32 — 38-pin):
 *
 * GPIO 4  — BAT_SW          Active LOW opto module (HIGH=Network Pack NC, LOW=Main UPS NO)
 * GPIO 13 — BUTTON          Active LOW, INPUT_PULLUP (100nF cap to GND for noise filter)
 * GPIO 14 — BUTTON2         Active LOW, INPUT_PULLUP (100nF cap to GND). Sends btn2_dur.
 * GPIO 16 — UART2 RX        ← Brain TX (GPIO 17 on S3)
 * GPIO 17 — UART2 TX        → Brain RX (GPIO 18 on S3)
 * GPIO 23 — SPEAKER         Active HIGH SSR (G3MB-202P)
 * GPIO 26 — LATCH_SET       BC547 driver → UPS relay SET coil (active HIGH pulse)
 * GPIO 27 — LATCH_RST       BC547 driver → UPS relay RESET coil (active HIGH pulse)
 * GPIO 32 — AC_MAINS        Optocoupler input (LOW = AC mains present, INPUT_PULLUP)
 * GPIO 33 — AC_UPS          Optocoupler input (LOW = UPS output present, INPUT_PULLUP)
 * GPIO 19 — P110_SENSE      Optocoupler input (LOW = P110 mains present, INPUT_PULLUP)
 * GPIO 34 — NET_ADC         Network Pack voltage divider (R1=30kΩ, R2=7.5kΩ, 5.0x)
 * GPIO 35 — UPS_ADC         Main UPS voltage divider  (R1=30kΩ, R2=7.5kΩ, 5.0x)
 *
 * GPIO 25 — PIN_CHG_RELAY   Network Pack charger SSR (Active HIGH)
 */

#include <ArduinoJson.h>
#include <HardwareSerial.h>
#include <Update.h>
#include <esp_task_wdt.h>




HardwareSerial BrainSerial(2);


const int PIN_LATCH_SET  = 26;
const int PIN_LATCH_RST  = 27;
const int PIN_BAT_SW     = 4;
const int PIN_SPEAKER    = 23;
const int PIN_CHG_RELAY  = 25;
const int PIN_AC_MAINS   = 32;
const int PIN_AC_UPS     = 33;
const int PIN_NET_ADC    = 34;
const int PIN_UPS_ADC    = 35;
const int PIN_BTN        = 13;
const int PIN_BTN2       = 14;
const int PIN_P110_SENSE = 19;


bool          latchSetActive  = false;
unsigned long latchSetStart   = 0;
unsigned long latchSetDur     = 50;

bool          latchRstActive  = false;
unsigned long latchRstStart   = 0;
unsigned long latchRstDur     = 50;
bool          pendingUpsPulse = false;
int           pendingUpsPulseVal = 0;
unsigned long pendingUpsPulseAt = 0;
unsigned long pendingUpsPulseDur = 50;
unsigned long upsPulseBlankUntil = 0;


unsigned long lastTelemetryMs = 0;
const unsigned long TELE_MIN_MS  = 500UL;
const unsigned long TELE_IDLE_MS = 1200UL;


const unsigned long DEBOUNCE_MS  = 45;
const unsigned long BTN_MIN_MS   = 35;
const unsigned long BTN_STUCK_MS = 30000UL;

int           lastRawBtnState  = HIGH;
int           stableBtnState   = HIGH;
unsigned long lastEdgeTime     = 0;
bool          btnPressActive   = false;
unsigned long btnPressStart    = 0;
bool          btnSuppressUntilRelease = false;

int           lastRawBtn2State = HIGH;
int           stableBtn2State  = HIGH;
unsigned long lastEdgeTime2    = 0;
bool          btn2PressActive  = false;
unsigned long btn2PressStart   = 0;
bool          btn2SuppressUntilRelease = false;


bool speakerOn  = false;
bool chargerOn  = false;


static char   brainLineBuf[384];
static size_t brainLineLen = 0;
static bool   brainLineOverflow = false;
bool     otaMode           = false;
unsigned long otaLastByteAt = 0;
uint8_t  otaPacketType     = 0;
uint16_t otaPacketLen      = 0;
uint16_t otaPacketPos      = 0;
uint8_t  otaPacketChecksum = 0;
uint8_t  otaPacketBuf[192];
enum OtaRxState : uint8_t { OTA_WAIT_TYPE, OTA_WAIT_LEN_LO, OTA_WAIT_LEN_HI, OTA_WAIT_PAYLOAD, OTA_WAIT_CHECKSUM };
OtaRxState otaRxState = OTA_WAIT_TYPE;
bool          pendingReboot = false;
unsigned long pendingRebootAt = 0;
const unsigned long OTA_IDLE_TIMEOUT_MS = 15000UL;


void handleBrainCommandLine(const char* line, size_t len);
void sendTelemetry();
void resetOtaParser();
void sendOtaAck(bool ok);
void abortOtaUpdate();
void handleOtaPacket();
void processOtaByte(uint8_t b);
void stopAllUpsCoils();
void startUpsPulseNow(int val, unsigned long now, unsigned long dur);
void queueUpsPulse(int val, unsigned long dur);
void resetOtaParser() {
  otaPacketType = 0;
  otaPacketLen = 0;
  otaPacketPos = 0;
  otaPacketChecksum = 0;
  otaRxState = OTA_WAIT_TYPE;
}

void sendOtaAck(bool ok) {
  BrainSerial.write(ok ? (uint8_t)0x06 : (uint8_t)0x15);
  BrainSerial.flush();
}

void stopAllUpsCoils() {
  digitalWrite(PIN_LATCH_SET, LOW);
  digitalWrite(PIN_LATCH_RST, LOW);
  latchSetActive = false;
  latchRstActive = false;
}

void startUpsPulseNow(int val, unsigned long now, unsigned long dur) {
  stopAllUpsCoils();
  if (val == 1) {
    latchSetDur = dur;
    latchSetStart = now;
    latchSetActive = true;
    digitalWrite(PIN_LATCH_SET, HIGH);
  } else {
    latchRstDur = dur;
    latchRstStart = now;
    latchRstActive = true;
    digitalWrite(PIN_LATCH_RST, HIGH);
  }
}

void queueUpsPulse(int val, unsigned long dur) {
  unsigned long now = millis();
  if (pendingUpsPulse && pendingUpsPulseVal == val) {
    pendingUpsPulseDur = dur;
    pendingUpsPulseAt = max(pendingUpsPulseAt, now + 12UL);
    return;
  }
  if ((val == 1 && latchSetActive) || (val == 0 && latchRstActive)) {
    if (val == 1) {
      latchSetDur = dur;
      latchSetStart = now;
    } else {
      latchRstDur = dur;
      latchRstStart = now;
    }
    return;
  }
  stopAllUpsCoils();
  pendingUpsPulse = true;
  pendingUpsPulseVal = val;
  pendingUpsPulseDur = dur;
  upsPulseBlankUntil = now + 12UL;
  pendingUpsPulseAt = upsPulseBlankUntil;
}

void abortOtaUpdate() {
  if (otaMode) Update.abort();
  otaMode = false;
  otaLastByteAt = 0;
  resetOtaParser();
}

void handleOtaPacket() {
  if (otaPacketType == 0xA5) {
    size_t written = Update.write(otaPacketBuf, otaPacketLen);
    if (written == otaPacketLen) sendOtaAck(true);
    else {
      Serial.println("[BRAWN OTA] Write failed");
      sendOtaAck(false);
      abortOtaUpdate();
    }
    return;
  }

  if (otaPacketType == 0xA6) {
    bool ok = Update.end(true);
    sendOtaAck(ok);
    if (ok) {
      Serial.println("[BRAWN OTA] Firmware complete, rebooting");
      pendingReboot = true;
      pendingRebootAt = millis() + 350UL;
      otaMode = false;
      otaLastByteAt = 0;
    } else {
      Serial.println("[BRAWN OTA] Finalize failed");
      abortOtaUpdate();
    }
    return;
  }

  if (otaPacketType == 0xA7) {
    Serial.println("[BRAWN OTA] Aborted by Brain");
    sendOtaAck(true);
    abortOtaUpdate();
    return;
  }

  sendOtaAck(false);
  abortOtaUpdate();
}

void processOtaByte(uint8_t b) {
  otaLastByteAt = millis();
  switch (otaRxState) {
    case OTA_WAIT_TYPE:
      otaPacketType = b;
      otaPacketChecksum = b;
      otaRxState = OTA_WAIT_LEN_LO;
      break;
    case OTA_WAIT_LEN_LO:
      otaPacketLen = b;
      otaPacketChecksum = (uint8_t)(otaPacketChecksum + b);
      otaRxState = OTA_WAIT_LEN_HI;
      break;
    case OTA_WAIT_LEN_HI:
      otaPacketLen |= ((uint16_t)b << 8);
      otaPacketChecksum = (uint8_t)(otaPacketChecksum + b);
      if (otaPacketLen > sizeof(otaPacketBuf)) {
        Serial.println("[BRAWN OTA] Packet too large");
        sendOtaAck(false);
        abortOtaUpdate();
      } else if (otaPacketLen == 0) {
        otaRxState = OTA_WAIT_CHECKSUM;
      } else {
        otaPacketPos = 0;
        otaRxState = OTA_WAIT_PAYLOAD;
      }
      break;
    case OTA_WAIT_PAYLOAD:
      otaPacketBuf[otaPacketPos++] = b;
      otaPacketChecksum = (uint8_t)(otaPacketChecksum + b);
      if (otaPacketPos >= otaPacketLen) otaRxState = OTA_WAIT_CHECKSUM;
      break;
    case OTA_WAIT_CHECKSUM:
      if (otaPacketChecksum == b) handleOtaPacket();
      else {
        Serial.println("[BRAWN OTA] Checksum mismatch");
        sendOtaAck(false);
        abortOtaUpdate();
      }
      resetOtaParser();
      break;
  }
}


void setup() {

  Serial.begin(115200);
  Serial.println("[BRAWN R8] Booting...");

  esp_task_wdt_config_t wdt_cfg = {
    .timeout_ms = 8000,
    .idle_core_mask = 0,
    .trigger_panic = true
  };
  esp_err_t wdt_err = esp_task_wdt_init(&wdt_cfg);
  if (wdt_err == ESP_ERR_INVALID_STATE) esp_task_wdt_reconfigure(&wdt_cfg);
  esp_task_wdt_add(NULL);


  BrainSerial.setRxBufferSize(1024);
  BrainSerial.begin(115200, SERIAL_8N1, 16, 17);


  digitalWrite(PIN_LATCH_SET, LOW);
  digitalWrite(PIN_LATCH_RST, LOW);
  digitalWrite(PIN_BAT_SW,    HIGH);
  digitalWrite(PIN_SPEAKER,   LOW);
  digitalWrite(PIN_CHG_RELAY, LOW);

  pinMode(PIN_LATCH_SET, OUTPUT);
  pinMode(PIN_LATCH_RST, OUTPUT);
  pinMode(PIN_BAT_SW,    OUTPUT);
  pinMode(PIN_SPEAKER,   OUTPUT);
  pinMode(PIN_CHG_RELAY, OUTPUT);
  stopAllUpsCoils();
  digitalWrite(PIN_BAT_SW,    HIGH);
  digitalWrite(PIN_SPEAKER,   LOW);
  digitalWrite(PIN_CHG_RELAY, LOW);


  pinMode(PIN_AC_MAINS,   INPUT_PULLUP);
  pinMode(PIN_AC_UPS,     INPUT_PULLUP);
  pinMode(PIN_BTN,        INPUT_PULLUP);
  pinMode(PIN_BTN2,       INPUT_PULLUP);
  pinMode(PIN_P110_SENSE, INPUT_PULLUP);

  lastRawBtnState  = stableBtnState  = digitalRead(PIN_BTN);
  lastRawBtn2State = stableBtn2State = digitalRead(PIN_BTN2);
  lastEdgeTime     = millis();
  lastEdgeTime2    = millis();
  speakerOn        = false;
  chargerOn        = false;


  analogReadResolution(12);
  analogSetPinAttenuation(PIN_NET_ADC, ADC_11db);
  analogSetPinAttenuation(PIN_UPS_ADC, ADC_11db);

  Serial.println("[BRAWN R8] Ready. Waiting for Brain commands.");
}


void handleBrainCommandLine(const char* line, size_t len) {
  if (len == 0) return;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, line, len);
  if (err) {
    Serial.print("[BRAWN] JSON parse error: ");
    Serial.println(err.c_str());
    return;
  }

  const char* cmd = doc["cmd"] | "";
  const char* tgt = doc["tgt"] | "";
  int         val = doc["val"] | 0;

  if (strcmp(cmd, "TELEMETRY") == 0) {
    unsigned long now = millis();
    if (now - lastTelemetryMs >= TELE_MIN_MS) {
      lastTelemetryMs = now;
      sendTelemetry();
    }
    return;
  }

  if (strcmp(cmd, "OTA") == 0 && strcmp(tgt, "BEGIN") == 0) {
    abortOtaUpdate();
    bool ok = Update.begin(UPDATE_SIZE_UNKNOWN);
    if (ok) {
      otaMode = true;
      otaLastByteAt = millis();
      resetOtaParser();
      Serial.println("[BRAWN OTA] Ready for firmware stream");
    } else {
      Serial.println("[BRAWN OTA] Update.begin failed");
    }
    sendOtaAck(ok);
    return;
  }

  if (strcmp(cmd, "SYSTEM") == 0 && strcmp(tgt, "REBOOT") == 0) {
    pendingReboot = true;
    pendingRebootAt = millis() + 250UL;
    lastTelemetryMs = 0;
    sendTelemetry();
    Serial.println("[BRAWN] Reboot requested by Brain");
    return;
  }

  if (strcmp(cmd, "RELAY") != 0) return;

  if (strcmp(tgt, "UPS") == 0) {
    unsigned long dur = doc.containsKey("dur")
      ? (unsigned long)constrain((long)doc["dur"], 30L, 500L)
      : 50UL;
    queueUpsPulse(val == 1 ? 1 : 0, dur);
    return;
  }

  if (strcmp(tgt, "BAT") == 0) {
    digitalWrite(PIN_BAT_SW, val == 1 ? LOW : HIGH);
    lastTelemetryMs = millis();
    sendTelemetry();
    return;
  }

  if (strcmp(tgt, "SPK") == 0) {
    speakerOn = (val == 1);
    digitalWrite(PIN_SPEAKER, speakerOn ? HIGH : LOW);
    lastTelemetryMs = millis();
    sendTelemetry();
    return;
  }

  if (strcmp(tgt, "CHG") == 0) {
    chargerOn = (val == 1);
    digitalWrite(PIN_CHG_RELAY, chargerOn ? HIGH : LOW);
    lastTelemetryMs = millis();
    sendTelemetry();
  }
}


void loop() {
  esp_task_wdt_reset();


  while (BrainSerial.available()) {
    int c = BrainSerial.read();
    if (c < 0) break;
    if (otaMode) {
      processOtaByte((uint8_t)c);
      continue;
    }
    if (c == '\r') continue;

    if (c == '\n') {
      if (!brainLineOverflow && brainLineLen > 0) {
        brainLineBuf[brainLineLen] = '\0';
        handleBrainCommandLine(brainLineBuf, brainLineLen);
      } else if (brainLineOverflow) {
        Serial.println("[BRAWN] UART line overflow - dropped");
      }
      brainLineLen = 0;
      brainLineOverflow = false;
      continue;
    }

    if (!brainLineOverflow) {
      if (brainLineLen < sizeof(brainLineBuf) - 1) brainLineBuf[brainLineLen++] = (char)c;
      else brainLineOverflow = true;
    }
  }


  unsigned long now = millis();
  if (otaMode && otaLastByteAt != 0 && (now - otaLastByteAt) > OTA_IDLE_TIMEOUT_MS) {
    Serial.println("[BRAWN OTA] Timeout - aborting stale OTA session");
    sendOtaAck(false);
    abortOtaUpdate();
  }

  if (latchSetActive && now - latchSetStart >= latchSetDur) {
    digitalWrite(PIN_LATCH_SET, LOW);
    latchSetActive = false;
  }

  if (latchRstActive && now - latchRstStart >= latchRstDur) {
    digitalWrite(PIN_LATCH_RST, LOW);
    latchRstActive = false;
  }

  if (pendingUpsPulse && (long)(now - pendingUpsPulseAt) >= 0) {
    pendingUpsPulse = false;
    if ((long)(now - upsPulseBlankUntil) >= 0) startUpsPulseNow(pendingUpsPulseVal, now, pendingUpsPulseDur);
  }

  if (pendingReboot && (long)(now - pendingRebootAt) >= 0) {
    Serial.println("[BRAWN] Rebooting now");
    delay(20);
    ESP.restart();
  }


  if (otaMode) return;
  int rawState = digitalRead(PIN_BTN);

  if (rawState != lastRawBtnState) {
    lastEdgeTime    = millis();
    lastRawBtnState = rawState;
  }

  if ((millis() - lastEdgeTime) >= DEBOUNCE_MS && rawState != stableBtnState) {
    stableBtnState = rawState;

    if (stableBtnState == LOW) {
      if (!btnSuppressUntilRelease) {
        btnPressStart  = lastEdgeTime;
        btnPressActive = true;
      }
    } else if (stableBtnState == HIGH) {
      if (btnSuppressUntilRelease) btnSuppressUntilRelease = false;
      else if (btnPressActive) {
        unsigned long releaseAt = lastEdgeTime;
        unsigned long duration = (releaseAt >= btnPressStart) ? (releaseAt - btnPressStart) : 0;
        btnPressActive = false;

        if (duration >= BTN_MIN_MS) {
          JsonDocument btnDoc;
          btnDoc["btn_dur"] = duration;
          serializeJson(btnDoc, BrainSerial);
          BrainSerial.println();
        }
      }
      btnPressActive = false;
    }
  }

  if (btnPressActive && stableBtnState == LOW && (now - btnPressStart) >= BTN_STUCK_MS) {
    btnPressActive = false;
    btnSuppressUntilRelease = true;
    Serial.println("[BRAWN] BTN1 stuck LOW - suppressing until release");
  }


  int rawState2 = digitalRead(PIN_BTN2);

  if (rawState2 != lastRawBtn2State) {
    lastEdgeTime2    = millis();
    lastRawBtn2State = rawState2;
  }

  if ((millis() - lastEdgeTime2) >= DEBOUNCE_MS && rawState2 != stableBtn2State) {
    stableBtn2State = rawState2;

    if (stableBtn2State == LOW) {
      if (!btn2SuppressUntilRelease) {
        btn2PressStart  = lastEdgeTime2;
        btn2PressActive = true;
      }
    } else if (stableBtn2State == HIGH) {
      if (btn2SuppressUntilRelease) btn2SuppressUntilRelease = false;
      else if (btn2PressActive) {
        unsigned long releaseAt2 = lastEdgeTime2;
        unsigned long duration2 = (releaseAt2 >= btn2PressStart) ? (releaseAt2 - btn2PressStart) : 0;
        btn2PressActive = false;

        if (duration2 >= BTN_MIN_MS) {
          JsonDocument btn2Doc;
          btn2Doc["btn2_dur"] = duration2;
          serializeJson(btn2Doc, BrainSerial);
          BrainSerial.println();
        }
      }
      btn2PressActive = false;
    }
  }

  if (btn2PressActive && stableBtn2State == LOW && (now - btn2PressStart) >= BTN_STUCK_MS) {
    btn2PressActive = false;
    btn2SuppressUntilRelease = true;
    Serial.println("[BRAWN] BTN2 stuck LOW - suppressing until release");
  }

  if (now - lastTelemetryMs >= TELE_IDLE_MS) {
    lastTelemetryMs = now;
    sendTelemetry();
  }
}


void sendTelemetry() {

  const int SAMPLES = 32;
  const int TRIM    = 2;
  int rawNet[SAMPLES], rawUps[SAMPLES];
  for (int i = 0; i < SAMPLES; i++) {
    rawNet[i] = analogRead(PIN_NET_ADC);
    rawUps[i] = analogRead(PIN_UPS_ADC);
    delayMicroseconds(150);
  }

  for (int i = 1; i < SAMPLES; i++) {
    int kn = rawNet[i], ku = rawUps[i], j = i - 1;
    while (j >= 0 && rawNet[j] > kn) { rawNet[j+1] = rawNet[j]; j--; } rawNet[j+1] = kn;
    j = i - 1;
    while (j >= 0 && rawUps[j] > ku) { rawUps[j+1] = rawUps[j]; j--; } rawUps[j+1] = ku;
  }
  long sumNet = 0, sumUps = 0;
  for (int i = TRIM; i < SAMPLES - TRIM; i++) { sumNet += rawNet[i]; sumUps += rawUps[i]; }
  int usedSamples = SAMPLES - 2 * TRIM;
  long avgNet = sumNet / usedSamples;
  long avgUps = sumUps / usedSamples;

  float vNet = (avgNet / 4095.0f) * 3.3f * 5.0f;
  float vUps = (avgUps / 4095.0f) * 3.3f * 5.0f;


  if (avgNet < 248) vNet = 0.00f;
  if (avgUps < 248) vUps = 0.00f;

  bool acOk   = (digitalRead(PIN_AC_MAINS)   == LOW);
  bool upsOk  = (digitalRead(PIN_AC_UPS)     == LOW);
  bool p110Ok = (digitalRead(PIN_P110_SENSE) == LOW);

  JsonDocument doc;


  doc["v_net"]     = vNet;
  doc["v_ups"]     = vUps;
  doc["ac_mains"]  = acOk;
  doc["ups_mains"] = upsOk;
  doc["spk"]       = speakerOn;
  doc["p110"]      = p110Ok;
  doc["chg"]       = chargerOn;

  serializeJson(doc, BrainSerial);
  BrainSerial.println();
}
