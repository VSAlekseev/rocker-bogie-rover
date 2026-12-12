#include <Preferences.h>
#include "config.h"
#include "drive.h"
#include "log.h"

// Servos are driven through LEDC directly, without ESP32Servo (lesson from
// the quadruped: on the S3 that library can put several pins on one
// channel). Here it is explicit: wheel i -> channel i. The ESP32-S3 has 8 channels, we need 6.
// LEDC timers on the S3 are 14-bit: 1.22 us steps over a 20 ms period.
#define SERVO_RES_BITS 14
static_assert(SERVO_RES_BITS <= SOC_LEDC_TIMER_BIT_WIDTH,
              "SERVO_RES_BITS exceeds the LEDC timer resolution");

static inline uint32_t usToDuty(int us) {
  const uint32_t period_us = 1000000UL / SERVO_FREQ_HZ;
  return (uint32_t)((((uint64_t)us << SERVO_RES_BITS) + period_us / 2) / period_us);
}

namespace Drive {

// The left and right sides are mirrored: for both to drive forward, the
// right-side servos turn the opposite way. This is only a starting guess:
// it is checked with the "▶" button on the Calibration tab and fixed there.
static const int8_t DEF_DIR[6] = { +1, +1, +1, -1, -1, -1 };

static Preferences prefs;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

static Tune  tune;
static Calib calib;

// ---- shared with the network task (under mux) ----
static float    tgtThr = 0, tgtSteer = 0;
static uint32_t lastCmdMs = 0;
static bool     everCmd = false;
static bool     gCal = false, gHold = false;
static int      testWheel = -1;
static float    testPct = 0;
static uint32_t testUntil = 0;

// ---- loop() only ----
static float    cur[6]   = {0};
static int      outUs[6] = {0};
static bool     pulsesOn[6] = {false};
static uint32_t zeroSince = 0;
static uint32_t lastUpdate = 0;
static bool     gFailsafe = true;
static volatile uint8_t gPowerLimit = 100;   // from the battery, %
static const char* gState = "boot";

// ------------------------------------------------------------------ NVS
static void defaultsTune() {
  tune.maxPct     = DEF_MAX_PCT;
  tune.turnPct    = DEF_TURN_PCT;
  tune.accelMs    = DEF_ACCEL_MS;
  tune.spanUs     = DEF_SPAN_US;
  tune.deadbandUs = DEF_DEADBAND_US;
  tune.idleOff    = DEF_IDLE_OFF;
}

static void defaultsCalib() {
  for (int i = 0; i < 6; i++) { calib.trim[i] = 0; calib.dir[i] = DEF_DIR[i]; }
}

static void sanitize() {
  tune.maxPct     = constrain(tune.maxPct, 1, 100);
  tune.turnPct    = constrain(tune.turnPct, 10, 100);
  tune.accelMs    = constrain(tune.accelMs, 0, 3000);
  tune.spanUs     = constrain(tune.spanUs, 100, 1000);
  tune.deadbandUs = constrain(tune.deadbandUs, 0, 150);
  if (tune.deadbandUs >= tune.spanUs) tune.deadbandUs = tune.spanUs / 4;
  for (int i = 0; i < 6; i++) {
    calib.trim[i] = constrain(calib.trim[i], -200, 200);
    if (calib.dir[i] != -1) calib.dir[i] = 1;
  }
}

static void load() {
  defaultsTune();
  defaultsCalib();
  prefs.begin("rover", true);
  bool hasT = prefs.isKey("tune")  && prefs.getBytesLength("tune") == sizeof(Tune);
  bool hasC = prefs.isKey("calib") && prefs.getBytesLength("calib") == sizeof(Calib);
  if (hasT) prefs.getBytes("tune", &tune, sizeof(Tune));
  if (hasC) prefs.getBytes("calib", &calib, sizeof(Calib));
  prefs.end();
  sanitize();
  logf("NVS: tune %s, calib %s\n", hasT ? "from memory" : "defaults",
       hasC ? "from memory" : "default (not calibrated yet)");
}

// ------------------------------------------------------------------ PWM
static void writeUs(int i, int us) {
  if (us <= 0) {
    if (pulsesOn[i]) ledcWrite(WHEEL_PIN[i], 0);   // constant 0 = no pulses
    pulsesOn[i] = false;
    outUs[i] = 0;
    return;
  }
  us = constrain(us, 500, 2500);
  if (!pulsesOn[i] || outUs[i] != us) ledcWrite(WHEEL_PIN[i], usToDuty(us));
  pulsesOn[i] = true;
  outUs[i] = us;
}

// Speed -1..1 -> us, taking trim, direction and deadband into account.
static int speedToUs(int i, float v) {
  int n = SERVO_NEUTRAL_US + calib.trim[i];
  if (fabsf(v) < 0.005f) return n;
  float mag = tune.deadbandUs + fabsf(v) * (tune.spanUs - tune.deadbandUs);
  int sign = (v > 0 ? 1 : -1) * calib.dir[i];
  return n + sign * (int)lroundf(mag);
}

// ------------------------------------------------------------ public
void begin() {
  load();
  for (int i = 0; i < 6; i++) {
    // Hold the pin at 0 even before PWM is attached, so the servos
    // don't twitch from a floating input at boot.
    pinMode(WHEEL_PIN[i], OUTPUT);
    digitalWrite(WHEEL_PIN[i], LOW);
    bool ok = ledcAttachChannel(WHEEL_PIN[i], SERVO_FREQ_HZ, SERVO_RES_BITS, i);
    ledcWrite(WHEEL_PIN[i], 0);
    logf("  %s GPIO%-2d channel %d trim %+d dir %+d %s\n", WHEEL_NAME[i],
         WHEEL_PIN[i], i, calib.trim[i], calib.dir[i], ok ? "" : "  !! LEDC FAIL");
  }
  lastUpdate = millis();
  zeroSince = millis();
}

void command(float throttle, float steer) {
  throttle = constrain(throttle, -1.0f, 1.0f);
  steer    = constrain(steer, -1.0f, 1.0f);
  portENTER_CRITICAL(&mux);
  tgtThr = throttle;
  tgtSteer = steer;
  lastCmdMs = millis();
  everCmd = true;
  portEXIT_CRITICAL(&mux);
}

void stop() {
  portENTER_CRITICAL(&mux);
  tgtThr = 0;
  tgtSteer = 0;
  portEXIT_CRITICAL(&mux);
}

void setPowerLimit(uint8_t pct) { gPowerLimit = constrain(pct, 1, 100); }
uint8_t powerLimit() { return gPowerLimit; }

void keepAlive() {
  portENTER_CRITICAL(&mux);
  lastCmdMs = millis();
  portEXIT_CRITICAL(&mux);
}

void update() {
  uint32_t now = millis();
  float dt = (now - lastUpdate) / 1000.0f;
  lastUpdate = now;
  if (dt > 0.1f) dt = 0.1f;

  // snapshot of the shared state
  portENTER_CRITICAL(&mux);
  float thr = tgtThr, steer = tgtSteer;
  uint32_t lastCmd = lastCmdMs;
  bool ever = everCmd, cal = gCal, hold = gHold;
  int tw = testWheel;
  float tp = testPct;
  uint32_t tu = testUntil;
  portEXIT_CRITICAL(&mux);

  float tgt[6] = {0};

  if (cal) {
    gFailsafe = false;
    gState = "cal";
    if (tw >= 0 && (int32_t)(tu - now) > 0) tgt[tw] = tp;
  } else {
    gFailsafe = !ever || (now - lastCmd > FAILSAFE_MS);
    if (gFailsafe) { thr = 0; steer = 0; }

    // Skid-steer mixing: left = throttle + steer, right = throttle - steer.
    float s = steer * tune.turnPct / 100.0f;
    float l = thr + s, r = thr - s;
    float norm = fmaxf(1.0f, fmaxf(fabsf(l), fabsf(r)));
    uint8_t lim = gPowerLimit;
    uint8_t cap = tune.maxPct < lim ? tune.maxPct : lim;
    float k = cap / 100.0f / norm;
    for (int i = 0; i < 3; i++) { tgt[i] = l * k; tgt[i + 3] = r * k; }
  }

  // Smooth acceleration. Braking is twice as fast: a stop should be
  // crisp, and current does not rise when slowing down.
  float up = tune.accelMs ? dt * 1000.0f / tune.accelMs : 2.0f;
  bool allZero = true;
  for (int i = 0; i < 6; i++) {
    float d = tgt[i] - cur[i];
    bool slowing = (fabsf(tgt[i]) < fabsf(cur[i])) || (tgt[i] * cur[i] < 0);
    float step = slowing ? up * 2.0f : up;
    if (d > step) d = step; else if (d < -step) d = -step;
    cur[i] += d;
    if (fabsf(cur[i]) < 0.005f && tgt[i] == 0) cur[i] = 0;
    if (cur[i] != 0 || tgt[i] != 0) allZero = false;
  }

  if (!allZero) zeroSince = now;
  bool idle = allZero && (now - zeroSince >= IDLE_OFF_MS);

  for (int i = 0; i < 6; i++) {
    if (cal && hold)                    writeUs(i, SERVO_NEUTRAL_US + calib.trim[i]);
    else if (cur[i] != 0)               writeUs(i, speedToUs(i, cur[i]));
    else if (cal || (idle && tune.idleOff) || !ever) writeUs(i, 0);
    else                                writeUs(i, SERVO_NEUTRAL_US + calib.trim[i]);
  }

  if (!cal) gState = gFailsafe ? (ever ? "failsafe" : "wait") : (allZero ? "idle" : "drive");
}

// ------------------------------------------------------- calibration
void setCalMode(bool on) {
  portENTER_CRITICAL(&mux);
  gCal = on;
  gHold = false;
  testWheel = -1;
  tgtThr = tgtSteer = 0;
  portEXIT_CRITICAL(&mux);
  logf("calibration: %s\n", on ? "on" : "off");
}

bool calMode() { return gCal; }

void setHoldNeutral(bool on) {
  portENTER_CRITICAL(&mux);
  gHold = on && gCal;
  portEXIT_CRITICAL(&mux);
}

void testRun(int wheel, int pct) {
  if (wheel < 0 || wheel > 5) return;
  portENTER_CRITICAL(&mux);
  if (gCal) {
    gHold = false;
    testWheel = wheel;
    testPct = constrain(pct, -100, 100) / 100.0f;
    testUntil = millis() + TEST_RUN_MS;
  }
  portEXIT_CRITICAL(&mux);
}

void setCalibOne(int wheel, int trim, int dir) {
  if (wheel < 0 || wheel > 5) return;
  portENTER_CRITICAL(&mux);
  calib.trim[wheel] = constrain(trim, -200, 200);
  calib.dir[wheel]  = dir < 0 ? -1 : 1;
  portEXIT_CRITICAL(&mux);
}

void saveCalib() {
  Calib c = getCalib();
  prefs.begin("rover", false);
  prefs.putBytes("calib", &c, sizeof c);
  prefs.end();
  logf("calibration saved\n");
}

void resetCalib() {
  portENTER_CRITICAL(&mux);
  defaultsCalib();
  portEXIT_CRITICAL(&mux);
  prefs.begin("rover", false);
  prefs.remove("calib");
  prefs.end();
  logf("calibration reset\n");
}

Calib getCalib() {
  portENTER_CRITICAL(&mux);
  Calib c = calib;
  portEXIT_CRITICAL(&mux);
  return c;
}

Tune getTune() {
  portENTER_CRITICAL(&mux);
  Tune t = tune;
  portEXIT_CRITICAL(&mux);
  return t;
}

void setTune(const Tune& t) {
  portENTER_CRITICAL(&mux);
  tune = t;
  sanitize();
  Tune c = tune;
  portEXIT_CRITICAL(&mux);
  prefs.begin("rover", false);
  prefs.putBytes("tune", &c, sizeof c);
  prefs.end();
}

// --------------------------------------------------------------- state
float wheelNow(int i) { return (i >= 0 && i < 6) ? cur[i] : 0; }
int   wheelUs(int i)  { return (i >= 0 && i < 6) ? outUs[i] : 0; }
bool  failsafe()      { return gFailsafe; }
const char* stateName() { return gState; }

}  // namespace Drive
