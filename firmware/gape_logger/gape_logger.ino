/*
  Oyster Gape Logger
  ------------------
  12-channel linear Hall effect (DRV5055) gape logger.

  Hardware (see ../../README.md, section 4):
    - Adafruit Feather M0 Adalogger (MCU + microSD, SD CS = D4)
    - 3x ADS1115 (I2C 0x48, 0x49, 0x4A)  -> ports 1-4, 5-8, 9-12
    - DS3231 RTC (I2C 0x68), INT/SQW -> D11 (wake interrupt)
    - P-channel MOSFET high-side switch on sensor supply, gate -> D12
      (LOW = sensors ON, 10k pull-up keeps them OFF during reset/sleep)
    - Battery voltage on A7 (Feather onboard VBAT/2 divider)

  Each wake-up: power sensors -> read 12 ports + VBAT + RTC temperature
  -> power sensors off -> buffer one CSV line -> sleep until next RTC alarm.
  Buffered lines are flushed to the daily file YYYYMMDD_<deploy_id>.csv.

  Configuration: config.txt in the SD card root (see example config.txt).
  Clock: keep the DS3231 on UTC. With USB connected, send
    T2026-10-09T17:30:00
  over serial (115200 baud) within 10 s of boot to set it.

  Libraries (Arduino Library Manager):
    Adafruit ADS1X15, RTClib, SdFat (Bill Greiman), Arduino Low Power,
    Adafruit SleepyDog
*/

#include <Wire.h>
#include <SPI.h>
#include <SdFat.h>
#include <RTClib.h>
#include <Adafruit_ADS1X15.h>
#include <ArduinoLowPower.h>
#include <Adafruit_SleepyDog.h>

// ---------- Pins ----------
const uint8_t PIN_SD_CS      = 4;
const uint8_t PIN_STATUS_LED        = 13;
const uint8_t PIN_RTC_INT    = 11;
const uint8_t PIN_SENSOR_PWR = 12;   // LOW = sensors powered
const uint8_t PIN_VBAT       = A7;

// ---------- Constants ----------
const uint8_t  N_ADC          = 3;
const uint8_t  N_PORTS        = 12;
const uint8_t  ADC_ADDR[N_ADC] = {0x48, 0x49, 0x4A};
const uint16_t SENSOR_WARMUP_MS = 2;     // DRV5055 power-up ~300 us + RC settling
const uint8_t  MAX_BUFFERED   = 60;      // max lines held in RAM
const uint16_t LINE_LEN       = 160;
const uint16_t WATCHDOG_MS    = 8000;

// ---------- Config (overridden by config.txt) ----------
struct Config {
  char     deployId[17]  = "deploy";
  uint32_t intervalS     = 1;
  uint8_t  flushEvery    = 60;
  float    unpluggedMv   = 200.0;
  bool     portEnabled[N_PORTS];
  bool     debug         = false;
} cfg;

// ---------- Globals ----------
SdFat sd;
RTC_DS3231 rtc;
Adafruit_ADS1115 ads[N_ADC];
bool adsOk[N_ADC];

char     lineBuf[MAX_BUFFERED * LINE_LEN];
uint16_t bufLen      = 0;
uint8_t  bufLines    = 0;
uint32_t bufDate     = 0;    // YYYYMMDD of buffered lines
uint32_t lastBlinkS  = 0;

volatile bool alarmFlag = false;
void onRtcAlarm() { alarmFlag = true; }

// ---------- Helpers ----------
void blink(uint8_t n, uint16_t ms) {
  for (uint8_t i = 0; i < n; i++) {
    digitalWrite(PIN_STATUS_LED, HIGH); delay(ms);
    digitalWrite(PIN_STATUS_LED, LOW);  delay(ms);
  }
}

void fatal(uint8_t code) {
  // Blink an error code forever: 2 = SD, 3 = RTC
  while (true) { blink(code, 150); delay(1000); }
}

void isoTime(const DateTime &t, char *out, size_t n) {
  snprintf(out, n, "%04d-%02d-%02dT%02d:%02d:%02dZ",
           t.year(), t.month(), t.day(), t.hour(), t.minute(), t.second());
}

// Format a float with fixed decimals without relying on printf %f support.
int fmtFixed(char *out, size_t n, float v, uint8_t decimals) {
  int32_t scale = 1;
  for (uint8_t i = 0; i < decimals; i++) scale *= 10;
  int32_t x = (int32_t)lroundf(fabsf(v) * scale);
  return snprintf(out, n, "%s%ld.%0*ld", v < 0 ? "-" : "",
                  (long)(x / scale), (int)decimals, (long)(x % scale));
}

uint32_t yyyymmdd(const DateTime &t) {
  return (uint32_t)t.year() * 10000UL + t.month() * 100UL + t.day();
}

void logEvent(const char *msg) {
  char ts[24];
  isoTime(rtc.now(), ts, sizeof(ts));
  FsFile f;
  if (f.open("events.txt", O_WRONLY | O_CREAT | O_APPEND)) {
    f.print(ts); f.print(','); f.println(msg);
    f.close();
  }
  if (cfg.debug) { Serial.print(ts); Serial.print(' '); Serial.println(msg); }
}

// ---------- Config ----------
void parsePorts(const char *v) {
  for (uint8_t i = 0; i < N_PORTS; i++) cfg.portEnabled[i] = false;
  if (strncmp(v, "all", 3) == 0) {
    for (uint8_t i = 0; i < N_PORTS; i++) cfg.portEnabled[i] = true;
    return;
  }
  char tmp[64];
  strncpy(tmp, v, sizeof(tmp) - 1); tmp[sizeof(tmp) - 1] = '\0';
  for (char *tok = strtok(tmp, ", "); tok; tok = strtok(NULL, ", ")) {
    int p = atoi(tok);
    if (p >= 1 && p <= N_PORTS) cfg.portEnabled[p - 1] = true;
  }
}

void loadConfig() {
  for (uint8_t i = 0; i < N_PORTS; i++) cfg.portEnabled[i] = true;

  FsFile f;
  if (!f.open("config.txt", O_RDONLY)) return;   // defaults

  char line[96];
  while (f.available()) {
    int n = f.fgets(line, sizeof(line));
    if (n <= 0) break;
    // strip newline / CR
    while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = '\0';
    if (line[0] == '#' || line[0] == '\0') continue;
    char *eq = strchr(line, '=');
    if (!eq) continue;
    *eq = '\0';
    const char *key = line, *val = eq + 1;

    if      (!strcmp(key, "deploy_id"))    { strncpy(cfg.deployId, val, sizeof(cfg.deployId) - 1); }
    else if (!strcmp(key, "interval_s"))   { long v = atol(val); if (v >= 1) cfg.intervalS = v; }
    else if (!strcmp(key, "flush_every"))  { int v = atoi(val); if (v >= 1) cfg.flushEvery = min(v, (int)MAX_BUFFERED); }
    else if (!strcmp(key, "unplugged_mv")) { cfg.unpluggedMv = atof(val); }
    else if (!strcmp(key, "ports"))        { parsePorts(val); }
    else if (!strcmp(key, "debug"))        { cfg.debug = atoi(val) != 0; }
  }
  f.close();
}

// ---------- Clock setting over serial ----------
void serialClockSet() {
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 3000) {}
  if (!Serial) return;

  char ts[24];
  isoTime(rtc.now(), ts, sizeof(ts));
  Serial.print("RTC (UTC): "); Serial.println(ts);
  Serial.println("Send T<YYYY-MM-DDTHH:MM:SS> (UTC) within 10 s to set the clock.");

  t0 = millis();
  while (millis() - t0 < 10000) {
    if (Serial.available()) {
      String s = Serial.readStringUntil('\n');
      s.trim();
      int y, mo, d, h, mi, se;
      if (s.length() >= 20 && s[0] == 'T' &&
          sscanf(s.c_str() + 1, "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &se) == 6) {
        rtc.adjust(DateTime(y, mo, d, h, mi, se));
        isoTime(rtc.now(), ts, sizeof(ts));
        Serial.print("Clock set: "); Serial.println(ts);
        logEvent("RTC_SET_SERIAL");
      } else {
        Serial.println("Unrecognized; expected e.g. T2026-10-09T17:30:00");
      }
      return;
    }
  }
}

// ---------- SD writing ----------
void flushBuffer() {
  if (bufLines == 0) return;

  char name[40];
  snprintf(name, sizeof(name), "%08lu_%s.csv", (unsigned long)bufDate, cfg.deployId);

  FsFile f;
  if (!f.open(name, O_WRONLY | O_CREAT | O_APPEND)) {
    logEvent("SD_OPEN_FAIL");
    blink(2, 50);
    return;   // keep buffer; retry next flush (oldest data dropped if full)
  }
  if (f.size() == 0) {
    f.print("timestamp_utc");
    for (uint8_t p = 1; p <= N_PORTS; p++) { f.print(",p"); if (p < 10) f.print('0'); f.print(p); f.print("_mV"); }
    f.println(",vbat_V,rtc_temp_C");
  }
  size_t w = f.write(lineBuf, bufLen);
  f.close();
  if (w != bufLen) logEvent("SD_WRITE_SHORT");

  bufLen = 0;
  bufLines = 0;
}

void appendLine(const char *line, uint32_t date) {
  if (bufLines > 0 && date != bufDate) flushBuffer();   // day rollover
  if (bufLines >= MAX_BUFFERED) {                       // SD failing: drop oldest batch
    bufLen = 0; bufLines = 0;
    logEvent("BUFFER_OVERFLOW_DROPPED");
  }
  bufDate = date;
  size_t n = strlen(line);
  memcpy(lineBuf + bufLen, line, n);
  bufLen += n;
  bufLines++;
  if (bufLines >= cfg.flushEvery) flushBuffer();
}

// ---------- Sampling ----------
void takeSample(const DateTime &now) {
  char line[LINE_LEN];
  int len = 0;
  char ts[24];
  isoTime(now, ts, sizeof(ts));
  len += snprintf(line + len, LINE_LEN - len, "%s", ts);

  digitalWrite(PIN_SENSOR_PWR, LOW);    // sensors ON
  delay(SENSOR_WARMUP_MS);

  for (uint8_t a = 0; a < N_ADC; a++) {
    for (uint8_t ch = 0; ch < 4; ch++) {
      uint8_t port = a * 4 + ch;        // 0-based
      if (!cfg.portEnabled[port] || !adsOk[a]) {
        len += snprintf(line + len, LINE_LEN - len, ",NA");
        continue;
      }
      int16_t raw = ads[a].readADC_SingleEnded(ch);
      float mv = ads[a].computeVolts(raw) * 1000.0f;
      if (mv < cfg.unpluggedMv) len += snprintf(line + len, LINE_LEN - len, ",NA");
      else { line[len++] = ','; len += fmtFixed(line + len, LINE_LEN - len, mv, 1); }
    }
  }

  digitalWrite(PIN_SENSOR_PWR, HIGH);   // sensors OFF

  float vbat = analogRead(PIN_VBAT) * 2.0f * 3.3f / 4096.0f;
  float tC = rtc.getTemperature();
  line[len++] = ','; len += fmtFixed(line + len, LINE_LEN - len, vbat, 3);
  line[len++] = ','; len += fmtFixed(line + len, LINE_LEN - len, tC, 2);
  snprintf(line + len, LINE_LEN - len, "\n");

  if (cfg.debug) Serial.print(line);
  appendLine(line, yyyymmdd(now));
}

// ---------- Scheduling ----------
// Returns the unix time of the next sample (aligned to multiples of interval).
uint32_t scheduleNext(const DateTime &now) {
  if (cfg.intervalS == 1) {
    // Alarm mode set once in setup (DS3231_A1_PerSecond).
    return now.unixtime() + 1;
  }
  uint32_t next = (now.unixtime() / cfg.intervalS + 1) * cfg.intervalS;
  rtc.setAlarm1(DateTime(next), DS3231_A1_Date);   // match day, h, m, s
  return next;
}

void sleepUntilAlarm(uint32_t nextUnix) {
  // If the alarm already fired (INT low) or we've overshot, don't sleep.
  if (digitalRead(PIN_RTC_INT) == LOW || rtc.now().unixtime() >= nextUnix) return;

  if (cfg.debug) {
    while (digitalRead(PIN_RTC_INT) == HIGH) { Watchdog.reset(); delay(1); }
    return;
  }
  Watchdog.disable();
  alarmFlag = false;
  LowPower.sleep();                     // wakes on RTC INT falling edge
  Watchdog.enable(WATCHDOG_MS);
}

// ---------- Arduino entry points ----------
void setup() {
  pinMode(PIN_SENSOR_PWR, OUTPUT);
  digitalWrite(PIN_SENSOR_PWR, HIGH);   // sensors OFF
  pinMode(PIN_STATUS_LED, OUTPUT);
  pinMode(PIN_RTC_INT, INPUT_PULLUP);
  analogReadResolution(12);

  Serial.begin(115200);
  Wire.begin();

  if (!rtc.begin()) fatal(3);
  if (!sd.begin(SdSpiConfig(PIN_SD_CS, SHARED_SPI, SD_SCK_MHZ(12)))) fatal(2);

  loadConfig();
  if (cfg.debug) { uint32_t t0 = millis(); while (!Serial && millis() - t0 < 5000) {} }

  if (rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));   // compile time: NOT UTC unless built in UTC
    logEvent("RTC_LOST_POWER_SET_TO_COMPILE_TIME");
  }
  serialClockSet();

  for (uint8_t a = 0; a < N_ADC; a++) {
    adsOk[a] = ads[a].begin(ADC_ADDR[a]);
    if (adsOk[a]) {
      ads[a].setGain(GAIN_ONE);                 // +/-4.096 V
      ads[a].setDataRate(RATE_ADS1115_860SPS);
    } else {
      char msg[32]; snprintf(msg, sizeof(msg), "ADS1115_0x%02X_MISSING", ADC_ADDR[a]);
      logEvent(msg);
    }
  }

  // RTC alarm setup: alarm 1 drives INT; disable square wave and alarm 2.
  rtc.disable32K();
  rtc.writeSqwPinMode(DS3231_OFF);
  rtc.disableAlarm(2);
  rtc.clearAlarm(1);
  rtc.clearAlarm(2);
  if (cfg.intervalS == 1) rtc.setAlarm1(rtc.now(), DS3231_A1_PerSecond);
  LowPower.attachInterruptWakeup(PIN_RTC_INT, onRtcAlarm, FALLING);

  char msg[128], ports[40] = "";
  for (uint8_t i = 0; i < N_PORTS; i++) if (cfg.portEnabled[i]) {
    char p[4]; snprintf(p, sizeof(p), "%d ", i + 1); strcat(ports, p);
  }
  snprintf(msg, sizeof(msg), "BOOT deploy=%s interval_s=%lu flush_every=%u ports=%s",
           cfg.deployId, (unsigned long)cfg.intervalS, cfg.flushEvery, ports);
  logEvent(msg);

  blink(3, 100);   // started OK
  Watchdog.enable(WATCHDOG_MS);
}

void loop() {
  Watchdog.reset();
  rtc.clearAlarm(1);                    // release INT so the next alarm gives a fresh falling edge
  DateTime now = rtc.now();

  takeSample(now);

  if (now.unixtime() - lastBlinkS >= 60) {   // heartbeat
    digitalWrite(PIN_STATUS_LED, HIGH); delay(5); digitalWrite(PIN_STATUS_LED, LOW);
    lastBlinkS = now.unixtime();
  }

  uint32_t next = scheduleNext(now);
  sleepUntilAlarm(next);
}
