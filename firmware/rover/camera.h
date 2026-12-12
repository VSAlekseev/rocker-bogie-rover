#pragma once
#include <Arduino.h>

// OV5640 / OV2640 camera + 640x480 MJPEG stream on a separate HTTP server (port 81).
// A separate server is a separate task: while video is streaming, control on
// port 80 doesn't wait in line behind frames.
namespace Cam {

struct Settings {
  uint8_t quality;   // JPEG 10..40, lower = better
  bool    vflip;     // flip vertically
  bool    hmirror;   // mirror
};

bool begin();                    // false = no camera (ribbon cable?); driving still works
bool ok();
bool stalled();                  // sensor answers over I2C but delivers no frames
int  xclkMHz();                  // clock frequency the camera runs at
const char* sensorName();
float fps();                     // actual stream frame rate (0 = nobody watching)
int   viewers();
float frameKB();                 // average frame size, KB
uint32_t slowFrames();           // frames that took longer than 300 ms to send (since boot)
Settings get();
void  set(const Settings& s);    // applies at once and writes to NVS

}  // namespace Cam
