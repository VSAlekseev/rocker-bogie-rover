# Building the rover

The order is: buy the parts, print, assemble the wheel modules, the sides, the electronics and the body, then flash the firmware and calibrate.

The labels on the drawings are in Ukrainian; each drawing is explained in the text next to it.

![Assembled rover](04_assembly/1_overview.png)

---

## 1. What to buy

### Electronics

| Qty | Part | Note |
|---|---|---|
| 1 | GOOUUU ESP32-S3-CAM (N16R8: 16 MB flash, 8 MB PSRAM) | Board with two USB-C ports (TTL and OTG) |
| 1 | OV5640 (or OV2640) camera, 24-pin ribbon cable, ~5 cm | 10 mm lens |
| 6 | MG90S **360°** servo (continuous rotation) | With cross horns and screws |
| 2 | 18650 cell | |
| 1 | 2 × 18650 holder | Fits a 77 × 39.5 mm space |
| 1 | 2S BMS | Board ~45 × 14.5 mm |
| 1 | 2S USB-C charger module, IP2326 | Board ~18 mm wide |
| 1 | LM2596 buck converter module | 43 × 21 mm |
| 1 | IRF4905 P-MOSFET | Switches the main power |
| 1 | Switch, 8 mm round | Only switches the MOSFET gate, so the current is tiny |
| 1 | 1N5819 diode | Stops the board from feeding USB when connected to a PC |
| 1 | 1000 µF capacitor, 10–16 V | On the servo power bus |
| 1 | 100 nF capacitor | On the ADC input |
| 2 | 100 kΩ resistor | MOSFET gate; upper leg of the divider |
| 1 | 33 kΩ resistor | Lower leg of the divider |
| 1 | 30 × 70 mm perfboard | Power buses and servo connectors |
| 6 | 3-pin header | Servo connectors |
| — | Wire, heat shrink, zip ties or a strap up to 20 mm wide | To hold the battery holder down |

For later (pins are already reserved): an ELRS 2.4 GHz receiver (CRSF) and an MPU6500 module (GY-6500).

### Fasteners

| Qty | Screw | Where |
|---|---|---|
| 26 | M2 × 6 | Horns into the wheels (24), LM2596 onto its plate (2) |
| 24 | M2 × 20 | Arms to the pods (18), board clips `board_clip` (6) |
| 6 | M2 × 8 | LM2596 plate and BMS tray to the deck (4), charger clamp (2, M2 × 10 also fits) |
| 6 | M2 × 10 | Deck to the tub |
| 4 | M2 × 12 | Lid to the tub |
| 6 | M3 × 12 | P1 (2) and P2 (2) pins, differential lever bushings (2) |
| 2 | M3 × 16 | Rocker bar bushings |
| 8 | M3 × 20 | Front arms (4), stop sleeves (4) |
| 1 | M4 × 12 | Rocker bar pivot |

The screw lengths for the deck, lid and plates are derived from the model. If a screw comes out the other side or barely bites, go 2 mm shorter or longer.

Screws go straight into the plastic, no threaded inserts: the tap holes are already undersized in the model.

---

## 2. Printing

Print **only** the contents of [`06_final_print/`](06_final_print). The number after `_x` in a file name is the number of copies.

- **Printer:** Bambu Lab A1 mini, 0.4 mm nozzle.
- **Material:** PLA+.
- **Settings:** 0.2 mm layers, 2 walls, 15 % infill, **no supports**.
- **Orientation:** the STLs are already oriented for printing.
- **Ready-made project:** [`rocker.3mf`](rocker.3mf), with all parts laid out on plates.

> **Tolerances.** Holes in the model are 0.4 mm oversize, tuned to the author's printer. On a different printer, print one `pin_P1_x2` and one `pod_x6` first and check the fit. The P1 pin should press into the body with interference, and the servo should slide into the pod without force.

### `06_final_print/1_changed/`: changed after the first build

| File | Qty | What it is |
|---|---|---|
| `body_tub_x1` | 1 | Body tub |
| `front_panel_lens10_x1` | 1 | Front panel with a window for the 10 mm lens |
| `rear_panel_switch8_x1` | 1 | Rear panel: 8 mm switch and a cutout for the charger's USB-C |
| `wheel_L_x3` / `wheel_R_x3` | 3 + 3 | Wheels: the tread of left and right wheels is mirrored |
| `bms_tray_48x20_x1` | 1 | BMS tray |
| `charger_clamp_x1` | 1 | Charger board clamp |
| `board_clip_h10_x6` | 6 | Swivel board clips for the deck grid |

### `06_final_print/2_unchanged/`: unchanged

| File | Qty | What it is |
|---|---|---|
| `pod_x6` | 6 | Servo pods |
| `rocker_hub_L_x1` / `rocker_hub_R_x1` | 1 + 1 | Rocker hubs with the differential lever |
| `front_arm_x2` | 2 | Front arms |
| `bogie_x2` | 2 | Rear bogies |
| `pin_P1_x2`, `spacer_P1_x2` | 2 + 2 | Pin and spacer for the rocker-to-body joint |
| `pin_P2_x2` | 2 | Pin for the rocker-to-bogie joint |
| `stop_sleeve_x4` | 4 | Rocker stop sleeves |
| `deck_x1` | 1 | Deck (electronics shelf) |
| `lid_x1` | 1 | Lid with an M2 mounting grid, 10 mm pitch |
| `diff_bar_x1`, `diff_link_x2` | 1 + 2 | Differential bar and links |
| `pivot_bushing_M4_x1`, `bushing_lever_4.6_x2`, `bushing_bar_7.3_x2` | 1 + 2 + 2 | Differential bushings |
| `lm2596_plate_x1` | 1 | LM2596 mounting plate |

---

## 3. Wheel modules (×6)

![Wheel module](04_assembly/2_wheel_module.png)

1. Insert the MG90S into the pod **from the back**, mounting tabs against the ceiling.
2. Put the cross horn into the pocket on the inner side of the wheel and fasten it with 4 × M2 × 6.
3. Push the wheel onto the pod's collar so the horn engages the servo spline. Drive the servo's stock horn screw through the center of the wheel.
4. Pass the servo cable through the 8 mm hole in the arm disc (`front_arm` or `bogie`).
5. Screw the pod to the disc with 3 × M2 × 20 from the arm side; the heads sit in counterbores.

Left wheels (`wheel_L`) go on the left side and right wheels (`wheel_R`) on the right, otherwise the chevron tread will point the wrong way.

---

## 4. Sides (×2)

![Side assembly](04_assembly/3_side.png)

The drawing labels, in order: ① spacer `spacer_P1`, ② rocker hub (inner side toward the body), ③ pin `pin_P1` (from outside through the hub and spacer into the body, M3 × 12 from inside), ④ stop sleeves `stop_sleeve` on M3 × 20 into the wall (2 per side). Also shown: pin `pin_P2` (into the hub from outside, M3 × 12 from inside the hub), the bogie (slides onto the `pin_P2` shoulder before the pin is pressed into the hub), and the front arm (onto the hub's front boss, 2 × M3 × 20 from outside).

First assemble the rocker off the body:

1. Slide the bogie onto the shoulder of `pin_P2`. Press the pin into the hub from outside and tighten an M3 × 12 from inside the hub.
2. Screw the front arm onto the front boss of the hub with 2 × M3 × 20 from outside.

Then mount it on the body:

3. Put the `spacer_P1` spacer between the hub and the body wall. The hub's inner side faces the body.
4. Push `pin_P1` from outside through the hub and the spacer and press it into the body. Tighten an M3 × 12 from inside the tub; the head sits in the pillar.
5. Screw 2 `stop_sleeve` sleeves on M3 × 20 into the body wall. They limit the rocker travel.

Check that the rocker swings freely on P1 and the bogie on P2. Route the servo cables into the body through the notches at the top of the side walls.

The hubs are different: `rocker_hub_L` goes on the left side, `rocker_hub_R` on the right.

---

## 5. Electronics

Drawings:
- [`05_electronics/schematic.png`](05_electronics/schematic.png): full schematic;
- [`03_body_v2/wiring.png`](03_body_v2/wiring.png): block diagram;
- [`05_electronics/placement_v1_1.png`](05_electronics/placement_v1_1.png): layout inside the body;
- [`05_electronics/perf_30x70_layout.png`](05_electronics/perf_30x70_layout.png): perfboard layout.

![Schematic](05_electronics/schematic.png)

### Power

```
2×18650 → 2S BMS → IRF4905 P-MOSFET (switch on the gate) → V_SW 7–8.4 V → LM2596 → 5.3 V
                                                               │                     ├─ servo bus + 1000 µF
                                                               │                     └─ 1N5819 → ESP32 5V
                                                               └─ 100k/33k divider → GPIO1 (ADC) + 100 nF to GND
IP2326 charger (USB-C) → BMS B+/B−. It charges even when the rover is switched off.
```

> ⚠️ **Set the LM2596 to 5.3 V before connecting the servos and the ESP32.** Turn its trimmer while measuring with a multimeter. Out of the box the module may output anything up to 12 V, which will kill everything connected to it.

- The servos are powered **directly from the 5.3 V bus**, not through the ESP32. Only the signal and a common GND come from the ESP.
- Run separate wires from the LM2596 to the ESP32 and to the servo bus.
- The measured divider factor is 3.97. Fine-tune it from the web page, see section 8.

### Signals

| What | ESP32-S3 GPIO |
|---|---|
| Servos L1 / L2 / L3 (left front / middle / rear) | 14 / 21 / 38 |
| Servos R1 / R2 / R3 (right front / middle / rear) | 39 / 40 / 41 |
| Battery divider | 1 |
| ELRS RX ← receiver TX / TX → receiver RX (planned) | 42 / 47 |
| MPU6500 SDA / SCL (planned) | 2 / 3 |
| Camera | 24-pin FPC ribbon |

MG90S wire colors: brown is GND, red is +5.3 V, orange is signal.

> **Don't insert a microSD card:** the slot on the back of the board uses GPIO38/39/40, the same pins as servos L3/R1/R2.

### Layout inside the body

![Layout](05_electronics/placement_v1_1.png)

This drawing shows the earlier `e_frame` holder. In the final build the boards are held by `board_clip` clips instead (see below); everything else is in the same place.

- **Floor:**
  - the battery holder is tied down with zip ties or a strap through the slots in the floor;
  - the charger board sits in its cradle at the back, held by `charger_clamp` (2 × M2 × 8–10 into the bosses);
  - the charger's USB-C faces the cutout in the rear panel.
- **Deck:**
  - an M2 hole grid with a 10 mm pitch;
  - at the back, `lm2596_plate` (LM2596 on 2 × M2 × 6) and `bms_tray`, each on 2 × M2 × 8;
  - at the front, the ESP32-S3-CAM (antenna forward, USB to the back) and the 30 × 70 perfboard;
  - both boards are held by swivel `board_clip` clips (M2 × 20 into any grid hole): turn the clip around its screw until it catches the board edge, then tighten.

![Board clips and charger clamp](06_final_print/new_parts.png)

Left: the board slides into the clip's 2.2 mm slot; M2 × 20 into the deck grid, head on top. Right: the charger clamp presses only the board edges and leaves 4 mm in the middle for wires; 2 × M2 × 8–10 into the bosses in the floor.

Screw the deck to the tub with 6 × M2 × 10 (heads on top).

---

## 6. Body and differential

1. Glue the camera (or fix it with double-sided tape) to the inside of the front panel, lens in the 10 mm window.
2. Slide the front and rear panels into the slots of the tub from above.
3. Screw the lid on with 4 × M2 × 12.
4. Assemble the differential:

![Differential](04_assembly/4_differential.png)

1. `diff_link`: the eye with the horizontal hole goes on the hub's lever, the eye with the vertical hole goes under the bar.
2. Push the `bushing_lever_4.6` bushing through the eye from the body-center side and screw an M3 × 12 into the lever.
3. Push the `bushing_bar_7.3` bushing through the eye from below and screw an M3 × 16 into the end of the bar.
4. Insert the `pivot_bushing_M4` bushing into the bar from above and drive an M4 × 12 through it into the lid post.

When one side goes up, the bar should push the other side down. Check that everything moves without binding.

---

## 7. Firmware

See [06_firmware/README.md](06_firmware/README.md) for details. In short, with PlatformIO:

```bash
cd 06_firmware
pio run -t upload
pio device monitor
```

---

## 8. First run and calibration

1. Switch the rover on. Connect your phone to the `Rover` Wi-Fi network (password `12345678`) and open http://192.168.4.1.
2. **Calibration.** Lift the rover so the wheels don't touch the ground. For each wheel:
   - adjust the neutral trim until the wheel stands still;
   - check the direction of rotation;
   - save.
3. **Settings → Battery.** Measure the battery voltage with a multimeter and enter it: the divider factor adjusts itself.
4. **Settings → Camera.** If the image is upside down or mirrored, turn on "Flip upside down" or "Mirror".
5. **Drive** tab: joystick, video, ⛶ button for fullscreen.

If the video never appears and the log says `camera: … no frame`, the camera itself is at fault: the module or the ribbon cable. Wi-Fi has nothing to do with it.
