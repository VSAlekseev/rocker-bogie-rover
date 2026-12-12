#pragma once
#include <Arduino.h>
#include <stdarg.h>
#include "config.h"

// Log to USB CDC and to the hardware UART0 (TX=GPIO43 / RX=GPIO44) at once.
// If the board has a USB-UART bridge (CH340) the log shows up there,
// if it only has native USB, it shows up there. No need to guess the port.
inline void logBegin() {
#if LOG_TO_UART0 && ARDUINO_USB_CDC_ON_BOOT
  Serial0.begin(115200);
#endif
}

inline void logf(const char* fmt, ...) {
  char buf[240];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof buf, fmt, ap);
  va_end(ap);
  Serial.print(buf);
#if LOG_TO_UART0 && ARDUINO_USB_CDC_ON_BOOT
  Serial0.print(buf);
#endif
}
