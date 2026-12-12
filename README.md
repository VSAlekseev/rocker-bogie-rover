# Rocker-Bogie Rover

A small six-wheeled rover with Mars-rover-style rocker-bogie suspension. The body is 3D-printed. It is driven from a phone over Wi-Fi and streams video from its camera.

![Assembled rover](docs/1_overview.png)

- **Wheels:** 6 × MG90S 360° (continuous rotation servos), one motor per wheel.
- **Brain:** GOOUUU ESP32-S3-CAM (N16R8) with an OV5640 camera (OV2640 is supported too).
- **Power:** 2 × 18650 (2S, 7.4–8.4 V), 2S BMS, USB-C charger (IP2326), LM2596 buck converter at 5.3 V for the servos.
- **Control:** a web page in the phone's browser with a joystick and 640×480 fullscreen video.
- **Printing:** PLA+ on a Bambu Lab A1 mini; no part needs supports.

## Repository layout

```
├── README.md        overview (this file)
├── ASSEMBLY.md      build guide: parts, printing, assembly, wiring, first run
├── LICENSE
├── print/           all STL files to print + rocker.3mf (slicer project)
├── cad/             CadQuery (Python) source of the printed parts
├── firmware/        ESP32-S3 firmware (PlatformIO / Arduino IDE)
└── docs/            drawings: assembly, wiring, layout inside the body
```

| Folder | Contents |
|---|---|
| [`print/`](print) | **Every part to print**, one STL per part. The number of copies is in the file name (`_x2`, `_x6`). [`rocker.3mf`](print/rocker.3mf) is a Bambu Studio / OrcaSlicer project with all parts laid out on plates |
| [`cad/`](cad) | Parametric CadQuery model the STLs come from. `export_final.py` regenerates them; see [ASSEMBLY.md, Appendix A](ASSEMBLY.md#appendix-a-fits-and-tuning-for-your-printer) |
| [`firmware/`](firmware) | Firmware and its [README](firmware/README.md): flashing, web UI, settings, API |
| [`docs/`](docs) | [Wiring](docs/power_wiring.png), [layout inside the body](docs/layout_final.png) and the assembly drawings used in [ASSEMBLY.md](ASSEMBLY.md) |

Earlier design iterations (test wheel, first suspension and body versions) are not in the current tree; they are in the first commits of the git history.

## Quick start

1. Print everything in [`print/`](print). The number of copies is in the file name (`_x2`, `_x6`).
2. Build it following [ASSEMBLY.md](ASSEMBLY.md).
3. Flash the board following [firmware/README.md](firmware/README.md).
4. Connect your phone to the `Rover` Wi-Fi network (password `12345678`) and open http://192.168.4.1.

> The access point password is set in [`firmware/rover/config.h`](firmware/rover/config.h) (`AP_PASS`). Change it before taking the rover out in public.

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
