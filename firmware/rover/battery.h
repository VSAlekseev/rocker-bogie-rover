#pragma once
#include <Arduino.h>

// 2S battery voltage through a divider on GPIO1.
namespace Bat {

enum State : uint8_t { NONE, OK, LOW_V, CRIT };   // NONE = no battery (USB)

void  begin();
void  update();            // call often; measures every 100 ms by itself

float volts();             // filtered battery voltage, V
float adcVolts();          // voltage at the GPIO1 pin, V (for calibration)
int   percent();           // approximate charge, % (by voltage, reads low under load)
State state();
const char* stateName();   // "none" / "ok" / "low" / "crit"

float divider();           // current factor (with calibration)
bool  calibrate(float actualVolts);   // multimeter reading -> new factor
void  resetCalibration();

}  // namespace Bat
