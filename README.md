# Rocker-Bogie Rover

A small six-wheeled rover with Mars-rover-style rocker-bogie suspension. The body is 3D-printed. It is driven from a phone over Wi-Fi and streams video from its camera.

![Assembled rover](04_assembly/1_overview.png)

- **Wheels:** 6 × MG90S 360° (continuous rotation servos), one motor per wheel.
- **Brain:** GOOUUU ESP32-S3-CAM (N16R8) with an OV5640 camera (OV2640 is supported too).
- **Power:** 2 × 18650 (2S, 7.4–8.4 V), 2S BMS, USB-C charger (IP2326), LM2596 buck converter at 5.3 V for the servos.
- **Control:** a web page in the phone's browser with a joystick and 640×480 fullscreen video.
- **Printing:** PLA+ on a Bambu Lab A1 mini; no part needs supports.

## What's where

| Folder | Contents |
|---|---|
| [`06_final_print/`](06_final_print) | **The final set of parts to print.** Print this |
| [`06_firmware/`](06_firmware) | ESP32-S3 firmware (PlatformIO / Arduino IDE) and its [README](06_firmware/README.md) |
| [`ASSEMBLY.md`](ASSEMBLY.md) | **Build guide:** what to buy, what to print, assembly order, wiring, first run |
| [`04_assembly/`](04_assembly) | Assembly drawings (images) |
| [`05_electronics/power_wiring.png`](05_electronics/power_wiring.png) | Power and signal wiring, as built |
| [`05_electronics/layout_final.png`](05_electronics/layout_final.png) | Where each module sits inside the body |
| [`rocker.3mf`](rocker.3mf) | Bambu Studio / OrcaSlicer project with all final parts laid out on plates |
| [`cad/`](cad) | Parametric CadQuery (Python) model that all STLs were generated from. Current body: `body_final.py`; `export_final.py` rebuilds `06_final_print` |
| `01_test_pod_wheel/`, `02_suspension/`, `03_body/`, `03_body_v2/` | Earlier iterations, kept as design history. Don't print them: everything current is in `06_final_print` |

> The other images in `05_electronics/` and `03_body_v2/` belong to earlier iterations and have Ukrainian labels. The current wiring and layout are the two files above.

## Quick start

1. Print everything in [`06_final_print/`](06_final_print). The number of copies is in the file name (`_x2`, `_x6`).
2. Build it following [ASSEMBLY.md](ASSEMBLY.md).
3. Flash the board following [06_firmware/README.md](06_firmware/README.md).
4. Connect your phone to the `Rover` Wi-Fi network (password `12345678`) and open http://192.168.4.1.

> The access point password is set in [`06_firmware/rover/config.h`](06_firmware/rover/config.h) (`AP_PASS`). Change it before taking the rover out in public.

## Project status

Working now:
- driving from a phone: joystick, smooth acceleration, link-loss failsafe;
- per-wheel calibration;
- 640×480 video;
- battery monitoring with a power limit when the battery runs low.

Planned:
- over-the-air firmware updates (OTA);
- control from a RadioMaster TX12 over ELRS (CRSF), with battery telemetry;
- MPU6500 gyro for heading hold and rollover protection;
- FPV video transmitter control (SmartAudio);
- autonomy.

## License

- **Firmware and CAD scripts:** [MIT](LICENSE).
- **3D models, schematics, images and documentation:** [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

Both licenses let anyone print, modify and share the project, including commercially, as long as they credit the author and link to this repository. See [LICENSE](LICENSE) for details.
