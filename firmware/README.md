# Rover firmware: ESP32-S3-CAM + 6× MG90S 360

Board: **GOOUUU ESP32-S3-CAM** (ESP32-S3-WROOM-1 N16R8), with an OV5640 or OV2640 camera.

What the firmware does now:
- wheel control over Wi-Fi from a browser (phone or PC);
- 640×480 video on the same page, with a fullscreen mode;
- battery monitoring with a cutback when the battery runs low.

ELRS and the MPU6500 aren't connected yet; their pins are reserved in `config.h`.

```
firmware/
├── platformio.ini
└── rover/               ← the sketch (Arduino IDE or PlatformIO)
    ├── rover.ino
    ├── config.h         ← pins and all default settings
    ├── drive.cpp/.h     ← LEDC PWM, mixing, smooth acceleration, calibration, failsafe
    ├── battery.cpp/.h   ← ADC on GPIO1, filtering, ok/low/crit states, calibration
    ├── camera.cpp/.h    ← OV5640/OV2640, MJPEG stream on port 81
    ├── net.cpp/.h       ← Wi-Fi, HTTP API, WebSocket (esp_http_server from IDF)
    ├── webui.h          ← the control page
    └── log.h            ← log to USB CDC and UART0 at the same time
```

## Pins (see [`docs/power_wiring.png`](../docs/power_wiring.png))

| Wheel | GPIO | | Wheel | GPIO |
|---|---|---|---|---|
| L1 front left   | 14 | | R1 front right  | 39 |
| L2 middle left  | 21 | | R2 middle right | 40 |
| L3 rear left    | 38 | | R3 rear right   | 41 |

The servos are powered from the 5.3 V bus (LM2596); only the signal and a common GND come from the ESP.

Other pins:

| What | GPIO |
|---|---|
| Camera | 4–13, 15–18 (as on ESP32-S3-EYE / Freenove) |
| Battery divider (100k / 33k) | 1 |
| Reserved: ELRS RX / TX | 42 / 47 |
| Reserved: MPU SDA / SCL | 2 / 3 |

> **The microSD slot on the back of the board** uses GPIO38/39/40 (CMD/CLK/D0), the same pins as servos L3, R1, R2.
> For now, **don't insert a card**.
>
> **There is an LED on GPIO2.** Once the MPU6500 is connected (SDA on GPIO2), it may upset I²C. SDA may then have to move to another pin.

> **Camera and LEDC.** The camera takes its clock from the same LEDC block as the servos. By default the camera driver would grab timer 0 and break the servo frequency. So the camera is explicitly given timer 3 / channel 7, and the servos use channels 0..5.

## Flashing

**PlatformIO** (from the `firmware` folder):

```bash
pio run -t upload
pio device monitor
```

The build goes outside the project folder (`%LOCALAPPDATA%\pio-build\rover`), so cloud sync doesn't pick up the build files. On Linux/macOS, delete the `build_dir` line in `platformio.ini`.

**Arduino IDE:** open `rover/rover.ino`, board **ESP32S3 Dev Module**, esp32 core 3.x.
Settings:
- USB CDC On Boot = **Enabled**
- Flash Size = **16MB**
- PSRAM = **OPI PSRAM**
- Partition = **16M Flash (3MB APP/9.9MB FATFS)**

No libraries to install: the camera driver is part of the core.

Flash through the USB-C port marked **TTL**: it has automatic reset. If the port doesn't see the board, hold BOOT, press RESET and release BOOT.

## First run

1. Wi-Fi **`Rover`**, password **`12345678`**, then open `http://192.168.4.1` (or `http://rover.local`) in a browser.
2. Put the rover on a stand so the wheels hang in the air.
3. **Calibration** tab → turn on **Calibration mode**:
   - **Hold neutral on all wheels**: every wheel gets 1500 µs + trim. Adjust each wheel's trim until it stops completely. If it stops over a range of values, take the middle between "creeps forward" and "creeps back".
   - **▶**: the wheel spins "forward" at 35 % for 1.5 s. If that would move the rover backward, press **⇄**.
   - **Save**: the values are written to NVS and survive reflashing.
4. Turn calibration mode off and go to the **Drive** tab.

By default the left side has direction `+` and the right side `−`, because the servos are mounted mirrored.
That's only a starting guess, checked with the ▶ button.

## Driving

- **Joystick:** up/down is throttle, left/right is steering (tank-style, it can also turn on the spot). Control is softer near the center (expo).
- **Keyboard:** W A S D or arrow keys; space stops.
- **STOP:** zeroes the command at once; the wheels brake along the ramp.

## Video

- **What you see.** Above the joystick is 640×480 video at up to 25 fps. Battery voltage and frame rate are overlaid on the picture.
- **📷** turns video on and off. Turning it off saves battery and airtime. The choice is remembered in the browser.
- **⛶** goes fullscreen and turns the phone to landscape. The video fills the screen, the joystick is semi-transparent on the right, speed and STOP are on the left. To exit, press ⛶ again or "back".
- **When there is no video.** Video is off on the other tabs and while the tab is in the background.
- **How the page reads the stream.** Not through `<img>` but with its own reader over `fetch`. Each frame appears as soon as it has fully arrived. If no bytes arrive for 3 s, the page reconnects. While connecting, it shows how many KB have arrived.
- **Link diagnostics:**
  - on the video: the phone's RSSI (how well the rover hears it) and how many frames/KB per second actually arrive;
  - Settings → Camera: what the rover sends, frame size, and the number of "slow sends" (a frame took over 300 ms, i.e. Wi-Fi couldn't keep up);
  - the same in the log every 5 s.

  If the RSSI is worse than −75 dBm, the signal is the problem: antenna, body, distance.
- **Screen stays on.** The Wake Lock API needs https, so the page uses a workaround: an invisible muted video. **Not yet verified on a real phone.** If the screen still turns off, increase the screen timeout in Android settings.
- **One viewer.** The stream runs on a separate server on port 81 (`http://192.168.4.1:81/stream`). One device can watch at a time; a second one waits until the first closes the video.
- **Settings** (Settings → Camera): JPEG quality, flip, mirror. Stored in NVS.

## Battery

- **Where to see the voltage.** The header (and the video overlay) shows the voltage and an approximate percentage. Voltage sags under load, so the percentage reads low while driving.
- **2S thresholds:**

  | State | Voltage | What the firmware does |
  |---|---|---|
  | `low` | < 6.9 V | yellow mark in the header |
  | `crit` | < 6.5 V | speed is limited to 30 % so you can still drive home |

  The state only changes if the voltage holds for 3 s, so short sags when starting off don't count. Going back uses a 0.16 V hysteresis.
- **USB.** Below 5 V the firmware assumes there is no battery: the board is powered from USB or the switch is off. The header then shows "USB" and there are no limits. On USB without a battery the divider reads about 4.2 V: 5 V leaks back through D1 and the LM2596. A real 2S pack is never below 5 V.
- **Calibration.** The default factor 3.97 was measured with a multimeter. To also account for the ESP's ADC error: Settings → Battery → enter the multimeter reading at the battery → **Calibrate**.

## Safety and power

| What | How it works |
|---|---|
| Link watchdog | The browser sends a command 20 times/s. If no command arrives for 0.5 s, the rover stops smoothly. |
| Tab closed or phone asleep | The WebSocket closes and the rover stops at once. A background tab sends no commands. |
| Smooth acceleration | 0→100 % in 400 ms (configurable), braking twice as fast. Without it, 6 servos starting at once cause a current spike on the LM2596. |
| Pulses when idle | After 0.3 s at zero, PWM is switched off: the servo doesn't creep on an inexact neutral and draws no current. |
| At boot | Pins at 0, no pulses until the first command from the browser. The servos don't twitch. |
| Diagnostics | The reset reason and boot counter are shown in the page header and in the log. `BROWNOUT` means the supply sagged. |

## Settings (Settings tab, stored in NVS)

| Setting | Default | What it does |
|---|---|---|
| Max speed | 70 % | Upper limit; also a slider on the Drive tab |
| Turn sensitivity | 70 % | How hard a sideways stick turns the rover |
| Acceleration | 400 ms | Time from 0 to 100 % |
| Pulse span | ±500 µs | Pulse offset at which the servo reaches full speed |
| Deadband | 25 µs | The smallest non-zero command jumps straight past the servo's deadband |
| Stop pulses when idle | on | See "Pulses when idle" |

## HTTP API (for debugging)

| Request | |
|---|---|
| `GET /api/status` | state, µs on each wheel, reset reason |
| `GET /api/cfg` | settings and calibration |
| `GET /api/tune?max=&turn=&accel=&span=&db=&idle=` | change settings (any subset) |
| `GET /api/cal?on=1`, `/api/hold?on=1` | calibration mode / hold neutral |
| `GET /api/test?i=0&v=35` | spin wheel i (0..5) at v % |
| `GET /api/calset?i=&t=&d=` | trim (µs) and direction (±1) of a wheel |
| `GET /api/calsave`, `/api/calreset`, `/api/reboot` | |
| `GET /api/cam?q=12&vf=0&hm=0` | JPEG quality, flip, mirror |
| `GET /api/vcal?v=7.94`, `/api/vcal?reset=1` | calibrate the divider against a multimeter |
| `GET :81/stream` | 640×480 MJPEG stream |
| `WS /ws` | `d,<throttle>,<steering>` in −100..100; `?` returns the status JSON |

## Next

- **OTA:** firmware updates over Wi-Fi, so you don't have to reach the USB under the lid.
- **ELRS (CRSF)** on GPIO42/47 as the main command source from a TX12 radio, plus battery telemetry to the radio.
- **MPU6500:** heading hold and rollover protection.
