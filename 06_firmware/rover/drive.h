#pragma once
#include <Arduino.h>

// Drivetrain: 6 continuous servos, skid-steer (tank) control.
// The network calls command()/keepAlive() from its own task,
// update() runs in loop() at CONTROL_HZ.
namespace Drive {

struct Tune {
  uint8_t  maxPct;      // speed limit, %
  uint8_t  turnPct;     // turn sensitivity, %
  uint16_t accelMs;     // acceleration 0 -> 100 %, ms
  uint16_t spanUs;      // +-us for 100 %
  uint8_t  deadbandUs;  // servo deadband
  bool     idleOff;     // stop pulses when idle
};

struct Calib {
  int16_t trim[6];      // neutral offset, us (wheel stands still at 1500+trim)
  int8_t  dir[6];       // +1 / -1: so that "+" turns the wheel forward
};

void begin();
void update();

// Control: throttle and steer in -1..+1 (+ = forward / right).
void command(float throttle, float steer);
void stop();                   // smooth stop (with ramp-down)
void keepAlive();              // refresh the link watchdog without changing the command
void setPowerLimit(uint8_t pct);  // extra speed cap (low battery)
uint8_t powerLimit();

// ---- calibration ----
// In calibration mode the joystick is ignored and the wheels stand still, except:
//   - hold neutral: every wheel gets exactly 1500+trim; adjust trim
//     until the wheel stops;
//   - testRun: one wheel spins "forward" at the given speed.
void setCalMode(bool on);
bool calMode();
void setHoldNeutral(bool on);
void testRun(int wheel, int pct);          // pct -100..100, ~TEST_RUN_MS
void setCalibOne(int wheel, int trim, int dir);
void saveCalib();
void resetCalib();
Calib getCalib();

Tune getTune();
void setTune(const Tune& t);               // applies at once and writes to NVS

// ---- state ----
float wheelNow(int i);         // current (ramped) speed, -1..1
int   wheelUs(int i);          // what goes to the pin now, us (0 = no pulses)
bool  failsafe();              // true = stopped because the link was lost
const char* stateName();

}  // namespace Drive
