// =====================================================================
//  Rocker-bogie rover — ESP32-S3-CAM + 6x MG90S 360
//  Wi-Fi wheel control from a browser + 640x480 video + battery.
//
//  Arduino IDE : board "ESP32S3 Dev Module", core esp32 3.x,
//                USB CDC On Boot = Enabled, Flash Size = 16MB,
//                PSRAM = OPI PSRAM, Partition = 16M Flash (3MB APP/9.9MB FATFS)
//  PlatformIO  : pio run -t upload   (from the 06_firmware folder)
//
//  No external libraries needed.
//  Connect: Wi-Fi "Rover" / 12345678 -> http://192.168.4.1
// =====================================================================
#include "config.h"
#include "log.h"
#include "drive.h"
#include "battery.h"
#include "camera.h"
#include "net.h"

void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);   // without a monitor, writing to Serial doesn't block
#endif
  logBegin();

  // Wheels first: pins go to 0 at once so the servos don't twitch while
  // Wi-Fi comes up. No pulses until the first command arrives.
  Drive::begin();

  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < SERIAL_WAIT_MS) delay(10);

  logf("\n=== Rover ===\n");
  logf("CPU %u MHz | flash %u MB | PSRAM %u KB | heap %u\n",
       (unsigned)getCpuFrequencyMhz(),
       (unsigned)(ESP.getFlashChipSize() / (1024 * 1024)),
       (unsigned)(ESP.getPsramSize() / 1024), (unsigned)ESP.getFreeHeap());

  Bat::begin();
  Net::begin();
  Cam::begin();      // after the servos: their LEDC timer is already taken
  logf("ready\n");
}

void loop() {
  static uint32_t tDrive = 0, tReport = 0;
  uint32_t now = millis();

  if (now - tDrive >= 1000 / CONTROL_HZ) {
    tDrive = now;
    Drive::update();
  }

  Bat::update();
  Net::loop();

  if (now - tReport >= 5000) {      // heartbeat so the monitor isn't silent
    tReport = now;
    Net::report();
  }
  delay(1);
}
