#pragma once
// =====================================================================
//  Rocker-bogie rover  -  ESP32-S3-CAM  -  6x MG90S 360 (continuous rotation)
//  Wi-Fi wheel control, battery monitoring, camera stream.
//  ELRS and MPU6500 are not connected yet (pins reserved below).
//  All settings worth changing are collected here.
// =====================================================================

// ---------- Wheel pins (see 05_electronics/schematic.png) ----------
// Order: 0..2 = left side (front, middle, rear)
//        3..5 = right side (front, middle, rear)
// The ESP32-S3-CAM camera uses GPIO4-13,15-18: leave them alone.
// GPIO35-37 are used by the (octal) PSRAM: leave them alone too.
static const int WHEEL_PIN[6] = {
  /* L1 front left   */ 14,
  /* L2 middle left  */ 21,
  /* L3 rear left    */ 38,
  /* R1 front right  */ 39,
  /* R2 middle right */ 40,
  /* R3 rear right   */ 41,
};

static const char* WHEEL_NAME[6] = { "L1", "L2", "L3", "R1", "R2", "R3" };

// ---------- Other pins (for later, NOT used yet)
#define PIN_ELRS_RX   42      // receiver TX -> ESP RX (CRSF)
#define PIN_ELRS_TX   47      // receiver RX <- ESP TX
#define PIN_I2C_SDA    2      // MPU6500
#define PIN_I2C_SCL    3
#define PIN_VBAT       1      // ADC, 100k / 33k divider from V_SW

// ---------- MG90S 360 servos ----------------------------------------
// Continuous servo: pulse width sets speed, not angle.
//   ~1500 us    - stopped (each servo has its own exact neutral -> trim)
//   1500 +- N   - turning, speed grows with N until it saturates
#define SERVO_FREQ_HZ      50
#define SERVO_NEUTRAL_US 1500

// Defaults; changed from the web UI and stored in NVS.
#define DEF_SPAN_US       500   // +-us from neutral for 100 % speed
#define DEF_DEADBAND_US    25   // servo deadband: below it the wheel stands still.
                                // The smallest non-zero speed starts there,
                                // so the joystick has no "dead" travel.
#define DEF_MAX_PCT        70   // speed limit, % (1..100)
#define DEF_TURN_PCT       70   // turn sensitivity, % (10..100)
#define DEF_ACCEL_MS      400   // acceleration 0 -> 100 %, ms. The inrush of
                                // 6 servos at once trips the LM2596: don't use 0.
#define DEF_IDLE_OFF        1   // 1 = stop pulses while standing still:
                                // the servo doesn't creep on an inexact neutral
                                // and draws no holding current.

#define CONTROL_HZ         50   // wheel update rate (= PWM frequency)
#define IDLE_OFF_MS       300   // time at zero before pulses are switched off
#define FAILSAFE_MS       500   // no commands from the browser -> smooth stop
#define TEST_RUN_MS      1500   // duration of a wheel test spin

// ---------- Wi-Fi ---------------------------------------------------
// If STA_SSID is empty, the rover starts its own access point right away.
#define STA_SSID        ""
#define STA_PASS        ""
#define STA_TIMEOUT_MS  8000

#define AP_SSID         "Rover"
#define AP_PASS         "12345678"      // min. 8 characters
#define AP_CHANNEL      6               // 1, 6 or 11
#define MDNS_NAME       "rover"         // -> http://rover.local

// Transmit power, dBm. The rover drives farther than a quadruped, and an
// LM2596 from 2S handles radio current spikes better than a boost converter: 17 dBm.
// Options: 2, 5, 7, 8, 11, 13, 15, 17, 18, 19; 0 = leave as is (maximum).
#define WIFI_TX_POWER_DBM 17

// ---------- Diagnostics ---------------------------------------------
// The log goes both to native USB (CDC) and UART0 (GPIO43/44): ESP32-S3-CAM
// boards come with one or two USB-C ports, this works with either.
#define SERIAL_WAIT_MS   800    // wait for a monitor after boot; 0 = don't wait
#define LOG_TO_UART0       1

// ---------- Battery -------------------------------------------------
// Divider R2 100k / R3 33k from V_SW (after the switch) to GPIO1.
// Factor measured with a multimeter: 7.94 V in / 2.00 V out.
// Fine-tuned from the web UI (Settings -> Battery) and stored in NVS.
#define USE_VBAT           1
#define VBAT_DIVIDER     3.97f
#define VBAT_CELLS          2
#define VBAT_LOW_CELL    3.45f   // V/cell: warning (6.9 V for 2S)
#define VBAT_CRIT_CELL   3.25f   // V/cell: speed limit (6.5 V)
#define VBAT_HYST_CELL   0.08f   // hysteresis for going back
#define VBAT_HOLD_MS     3000    // the state changes only if it holds this long
                                 // (short sags under load don't count)
#define VBAT_CRIT_LIMIT_PCT 30   // speed limit at critical charge
#define VBAT_NONE_V      5.0f    // below this = no battery. On USB without a battery
                                 // (or with the switch off) V_SW reads ~4.2 V: 5 V from USB
                                 // leaks back through D1 and the LM2596.
                                 // A 2S pack is never below 5 V (the BMS cuts off earlier).

// ---------- Camera (OV5640 / OV2640 on a ribbon cable) ---------------
// Pinout as on ESP32-S3-EYE / Freenove boards.
#define USE_CAMERA         1
#define CAM_PIN_XCLK      15
#define CAM_PIN_SIOD       4
#define CAM_PIN_SIOC       5
#define CAM_PIN_D7        16
#define CAM_PIN_D6        17
#define CAM_PIN_D5        18
#define CAM_PIN_D4        12
#define CAM_PIN_D3        10
#define CAM_PIN_D2         8
#define CAM_PIN_D1         9
#define CAM_PIN_D0        11
#define CAM_PIN_VSYNC      6
#define CAM_PIN_HREF       7
#define CAM_PIN_PCLK      13
// XCLK frequencies tried in turn until the sensor delivers a test frame.
// OV5640 and good OV2640 modules work at 20 MHz; some OV2640 modules
// (long cable, cheap clones) only deliver frames at a lower frequency.
// Every failed attempt adds ~4 s to boot.
#define CAM_XCLK_LIST { 20000000, 10000000, 8000000 }
#define CAM_DEF_QUALITY   12     // JPEG 10..40, lower = better and bigger frames
#define CAM_MAX_FPS       25     // stream frame rate cap
#define CAM_STREAM_PORT   81     // http://192.168.4.1:81/stream
// The camera XCLK is generated by LEDC. By default the driver takes timer 0 /
// channel 0, the same as the servos, and the camera would override their
// frequency. So the camera uses the last ones: timer 3 / channel 7 (servos: 0..5).
