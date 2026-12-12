#include <Preferences.h>
#include "config.h"
#include "battery.h"
#include "drive.h"
#include "log.h"

namespace Bat {

static float k       = VBAT_DIVIDER;   // battery V / pin V
static float adcV    = 0;              // filtered pin voltage
static bool  seeded  = false;
static State st      = NONE;
static State pending = NONE;
static uint32_t pendingSince = 0;

// Li-ion discharge curve (V/cell -> %), at rest. Under load the voltage
// sags, so the percentage reads low while driving; that's expected.
static const float CURVE[][2] = {
  {3.30f, 0},  {3.45f, 5},  {3.55f, 10}, {3.65f, 20}, {3.72f, 30},
  {3.77f, 40}, {3.82f, 50}, {3.87f, 60}, {3.93f, 70}, {4.00f, 80},
  {4.08f, 90}, {4.18f, 100},
};

void begin() {
#if USE_VBAT
  Preferences p;
  p.begin("rover", true);
  float saved = p.isKey("vbk") ? p.getFloat("vbk", 0) : 0;
  p.end();
  if (saved > 2.5f && saved < 6.0f) k = saved;
  // The default attenuation in core 3.x is 11 dB (range up to ~3.1 V), just right.
  analogReadMilliVolts(PIN_VBAT);                // the first read sets the pin up as ADC
  logf("VBAT: GPIO%d, factor %.3f%s\n", PIN_VBAT, k,
       saved > 0 ? " (calibrated)" : " (default)");
#endif
}

static State wanted(float v) {
  const float c = VBAT_CELLS;
  if (v < VBAT_NONE_V) return NONE;
  // hysteresis: to leave a state, the voltage must rise HYST above the threshold
  float lowTh  = VBAT_LOW_CELL  * c + (st == LOW_V || st == CRIT ? VBAT_HYST_CELL * c : 0);
  float critTh = VBAT_CRIT_CELL * c + (st == CRIT ? VBAT_HYST_CELL * c : 0);
  if (v < critTh) return CRIT;
  if (v < lowTh)  return LOW_V;
  return OK;
}

void update() {
#if USE_VBAT
  static uint32_t last = 0;
  uint32_t now = millis();
  if (now - last < 100) return;
  last = now;

  // 8 reads in a row: the ESP32 ADC is noisy and the servos add ripple
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_VBAT);
  float v = mv / 8000.0f;

  if (!seeded) { adcV = v; seeded = true; }
  else adcV += (v - adcV) * 0.2f;                // ~0.5 s smoothing

  float vb = adcV * k;
  State w = wanted(vb);
  static bool first = true;
  if (first) {                                   // first reading: apply at once
    first = false;
    st = pending = w;
    logf("battery: %s (%.2f V)\n", stateName(), vb);
  } else if (w != pending) {
    pending = w;
    pendingSince = now;
  } else if (w != st && now - pendingSince >= VBAT_HOLD_MS) {
    // battery appearing/disappearing also goes through the hold time: noisy spikes
    // on USB (5.4 V for a moment) must not switch to "crit"
    static const char* NAMES[] = { "none", "ok", "low", "crit" };
    logf("battery: %s -> %s (%.2f V)\n", stateName(), NAMES[w], vb);
    st = w;
  }

  Drive::setPowerLimit(st == CRIT ? VBAT_CRIT_LIMIT_PCT : 100);
#endif
}

float volts()    { return adcV * k; }
float adcVolts() { return adcV; }
float divider()  { return k; }
State state()    { return st; }

const char* stateName() {
  switch (st) {
    case OK:    return "ok";
    case LOW_V: return "low";
    case CRIT:  return "crit";
    default:    return "none";
  }
}

int percent() {
  if (st == NONE) return 0;
  float c = volts() / VBAT_CELLS;
  const int n = sizeof CURVE / sizeof CURVE[0];
  if (c <= CURVE[0][0]) return 0;
  if (c >= CURVE[n - 1][0]) return 100;
  for (int i = 1; i < n; i++) {
    if (c < CURVE[i][0]) {
      float t = (c - CURVE[i - 1][0]) / (CURVE[i][0] - CURVE[i - 1][0]);
      return (int)lroundf(CURVE[i - 1][1] + t * (CURVE[i][1] - CURVE[i - 1][1]));
    }
  }
  return 100;
}

bool calibrate(float actual) {
  if (adcV < 0.5f || actual < 3.0f || actual > 12.0f) return false;
  float nk = actual / adcV;
  if (nk < 2.5f || nk > 6.0f) return false;      // clearly something is wrong
  k = nk;
  Preferences p;
  p.begin("rover", false);
  p.putFloat("vbk", k);
  p.end();
  logf("VBAT calibrated: %.2f V -> factor %.3f\n", actual, k);
  return true;
}

void resetCalibration() {
  k = VBAT_DIVIDER;
  Preferences p;
  p.begin("rover", false);
  p.remove("vbk");
  p.end();
}

}  // namespace Bat
