# Building the rover

This guide takes you from a pile of printed parts to a driving rover. Build in this order:

1. [Buy the parts](#1-parts-and-tools) and [print](#2-printing).
2. [Prepare](#3-preparation) the parts (threads, horns, press fits, grease).
3. Assemble the [wheel modules](#4-wheel-modules-6) and the [two sides](#5-sides-2), then [mount the sides on the body](#6-sides-on-the-body).
4. Fit the [electronics](#7-electronics).
5. Add the [panels, lid and differential](#8-panels-lid-and-differential).
6. Run the [mechanical checks](#9-mechanical-checks), then [flash the firmware and calibrate](#10-firmware-first-run-and-calibration).

A full build takes about two evenings once the parts are printed.

![Assembled rover](04_assembly/1_overview.png)

**Directions used in this guide.** Front, rear, left and right are seen from behind the rover, looking forward. "Outside" means away from the body, "inside" means toward the body.

---

## 1. Parts and tools

### Electronics

| Qty | Part | Notes |
|---|---|---|
| 1 | GOOUUU ESP32-S3-CAM (N16R8: 16 MB flash, 8 MB PSRAM) | 67.6 × 28.1 mm. Wires are soldered straight to its pins, no headers |
| 1 | OV5640 (or OV2640) camera on a ~5 cm 24-pin ribbon | 10 mm lens |
| 6 | MG90S **360°** servo (continuous rotation) | Each comes with a cross horn and screws. Leads are ~25 cm long |
| 2 | 18650 cell | Same model and charge state |
| 1 | 2 × 18650 holder | Fits 77 × 39.5 mm |
| 1 | 2S BMS board, 48 × 20 mm | Pads 0V / 4.2V / 8.4V (battery) and ⊕ / ⊖ (load) |
| 1 | 2S USB-C charger module, IP2326 | Board 31.3 × 18.2 mm |
| 1 | LM2596 buck converter module | 43 × 21 mm |
| 1 | Switch, 8 mm round | Sits directly in the battery line: it must be rated for **at least 3 A DC** |
| 1 | 1N5819 Schottky diode | Feeds the ESP32 from the servo bus and stops USB from back-feeding the bus |
| 2 | 1000 µF capacitor, 10–16 V | One on the LM2596 output, one on the perfboard |
| 1 | 100 nF capacitor | Across the lower divider resistor (ADC filter) |
| 1 | 100 kΩ resistor | Battery divider, upper leg |
| 1 | 33 kΩ resistor | Battery divider, lower leg |
| 1 | 30 × 70 mm perfboard | Power buses and servo connectors |
| 6 | 3-pin male header (2.54 mm) | Servo connectors |
| — | Wire: 20 AWG for power, 26–28 AWG for signals | |
| — | Heat shrink, zip ties, a strap up to 20 mm wide | The strap holds the battery holder down |

For later (the pins are already reserved): an ELRS 2.4 GHz receiver (CRSF) and an MPU6500 module (GY-6500).

### Fasteners

All screws go straight into the plastic, with no threaded inserts. The tap holes in the model are already undersized for that.

| Qty | Screw | Where |
|---|---|---|
| 26 | M2 × 6 | Horns into the wheels (24), LM2596 onto its plate (2) |
| 6 | Stock MG90S horn screw | Wheel and horn onto the servo shaft |
| 28 | M2 × 20 | Pods onto the arm discs (18), board clips (6), lid (4) |
| 6 | M2 × 10 | Deck onto the posts in the tub |
| 6 | M2 × 8 | LM2596 plate (2), BMS tray (2), charger clamp (2; M2 × 10 also fits) |
| 6 | M3 × 12 | P1 pins (2), P2 pins (2), links onto the levers (2) |
| 2 | M3 × 16 | Links onto the differential bar |
| 8 | M3 × 20 | Front arms (4), rocker stops (4) |
| 1 | M4 × 12 | Differential bar pivot |

> **Screws under the deck.** The battery holder sits 1.6 mm below the deck. Don't use anything longer than M2 × 8 for the LM2596 plate and the BMS tray, or the tips will dig into the holder.
>
> **Lid screws.** The prototype uses M2 × 20; M2 × 12 also holds.

### Tools and supplies

- Soldering iron and solder.
- Multimeter. You need it to set the LM2596 before anything is connected to it.
- 2 mm drill bit (for the servo horns).
- Fine sandpaper (240–400), a small file.
- Silicone or PTFE grease.
- Double-sided tape or a little hot glue (for the camera).
- Small Phillips and hex drivers for M2 / M3 / M4.

---

## 2. Printing

Print **only** the contents of [`06_final_print/`](06_final_print). Everything else in the repository is design history. The number after `_x` in a file name is the number of copies.

- **Printer:** Bambu Lab A1 mini, 0.4 mm nozzle.
- **Material:** PLA+ (plain PLA also works).
- **Settings:** 0.2 mm layers, 2 walls, 15 % infill, **no supports**.
- **Stronger parts (recommended):** 3–4 walls and 30–40 % infill for the parts that carry the rover's weight: `pin_P1`, `pin_P2`, `rocker_hub_L/R`, `front_arm`, `bogie`, `pod`.
- **Orientation:** the STLs are already oriented for printing. Don't rotate them.
- **Elephant's foot:** turn on elephant-foot compensation (or trim the first layer by hand). Otherwise the first layer swells, and the pins and pods won't fit.
- **Ready-made project:** [`rocker.3mf`](rocker.3mf), with all parts laid out on plates.

### Test the fit first

Holes in the model are 0.4 mm oversize, tuned to the author's printer. Before printing everything, print one `pin_P1_x2` and one `pod_x6` and check:

- the **P1 pin** presses into the body's pillar with interference, by hand or with light taps;
- an **MG90S** slides into the pod without force and doesn't rattle.

If either is off, adjust the model (see [Appendix A](#appendix-a-fits-and-tuning-for-your-printer)) and regenerate the STLs.

### `06_final_print/1_changed/`: changed after the first prototype

| File | Qty | What it is |
|---|---|---|
| `body_tub_x1` | 1 | Body tub: P1 pillars, panel slots, deck posts, battery and charger cradles, cable notches |
| `front_panel_lens10_x1` | 1 | Front panel with a 10.6 mm window for the camera lens |
| `rear_panel_switch8_x1` | 1 | Rear panel: 8 mm switch hole and the charger's USB-C cutout |
| `wheel_L_x3` / `wheel_R_x3` | 3 + 3 | Wheels. The chevron tread of left and right wheels is mirrored |
| `bms_tray_48x20_x1` | 1 | BMS tray (screws to the deck grid) |
| `charger_clamp_x1` | 1 | Clamp that holds the charger board down |
| `board_clip_h10_x6` | 6 | Swivel clips that hold the ESP32 and the perfboard on the deck |

**Mark the wheels** "L" and "R" on the inside as they come off the printer. Otherwise they are hard to tell apart.

### `06_final_print/2_unchanged/`: same as the first prototype

| File | Qty | What it is |
|---|---|---|
| `pod_x6` | 6 | Servo pods. The wheel turns on the pod's collar, so bumps load the pod, not the servo shaft |
| `front_arm_x2` | 2 | Front arms. The disc at the end closes the back of the front pod |
| `bogie_x2` | 2 | Bogies: carry the middle and rear wheels |
| `rocker_hub_L_x1` / `rocker_hub_R_x1` | 1 + 1 | Rocker hubs: P1 joint to the body, P2 joint to the bogie, differential lever, bogie stop arc |
| `pin_P2_x2` | 2 | Rocker-to-bogie pin: Ø12 pressed into the hub, Ø14 shoulder for the bogie |
| `pin_P1_x2`, `spacer_P1_x2` | 2 + 2 | Rocker-to-body pin and the spacer between hub and body |
| `stop_sleeve_x4` | 4 | Rocker stop sleeves (limit rocker travel to ±30°) |
| `deck_x1` | 1 | Deck: the electronics shelf with an M2 grid, 10 mm pitch |
| `lid_x1` | 1 | Lid with an M2 grid for outside modules and the differential post |
| `diff_bar_x1`, `diff_link_x2` | 1 + 2 | Differential bar and links |
| `pivot_bushing_M4_x1`, `bushing_lever_4.6_x2`, `bushing_bar_7.3_x2` | 1 + 2 + 2 | Differential bushings |
| `lm2596_plate_x1` | 1 | LM2596 mounting plate |

---

## 3. Preparation

1. **Threads.** Drive a screw into every tap hole once and back it out before assembly. The screws then go in easily later and don't split the part.
2. **Servo horns.** Lay a cross horn in the pocket of a wheel. Find the 4 horn holes that line up with the 4 holes in the wheel: on the long arms it's the second hole from the end, on the short arms the outermost one. Drill these 4 holes to Ø2 mm, on all 6 horns.
3. **Press fits.** The P1 and P2 pins are tight on purpose. If one won't go in, sand lightly only the Ø12 part that goes **into** the hole. Never sand a surface that something turns on.
4. **Grease.** A thin coat on each pod collar, the Ø14 shoulder of each P2 pin, the running part of each P1 pin, and all differential bushings.

---

## 4. Wheel modules (×6)

![Wheel module](04_assembly/2_wheel_module.png)

A wheel module is a wheel plus a pod with a servo, mounted on the disc of an arm. `front_arm` carries the front wheel; `bogie` carries the middle and the rear wheels. `front_arm` and `bogie` are the same part on both sides; only the wheels differ.

Build the three modules of one side with `wheel_L`, the other three with `wheel_R`.

1. **Horn into the wheel.** Put a cross horn in the pocket on the inner face of the wheel, its raised hub in the Ø8.6 centre hole. Fasten it with 4 × M2 × 6 from the horn side into the wheel disc.
2. **Servo into the pod.** Slide the MG90S in **from the back** of the pod. The shaft comes out through the collar; the mounting tabs stop against the pod's ceiling. The cable lies in the notch at the bottom of the shaft end.
3. **Pod onto the disc.** Pass the servo cable through the 8 mm hole in the arm disc. The 3 screw holes line up in only one position: the servo then lies with its long side along the beam. Fasten with 3 × M2 × 20 from the arm side; the heads sit in counterbores on bosses. The disc now holds the servo in from behind.
4. **Wheel onto the pod.** Grease the collar, push the wheel over it and seat the horn on the servo spline. Fasten it to the shaft with the stock horn screw through the centre hole.

**Check:** the wheel turns by hand (the servo resists a little) and there is a gap all around between wheel and pod.

---

## 5. Sides (×2)

![Side assembly](04_assembly/3_side.png)

The drawing shows the left side with the parts pulled apart along their axes.

**Which hub goes where.** The bogie stop arc above P2 sticks out of one face of the hub: that is the outer face. Hold the hub arc outward, front boss forward, differential lever up. On the left side it must be `rocker_hub_L`, on the right `rocker_hub_R`.

Assemble each rocker off the body:

1. **Bogie onto the pin.** Slide the bogie, pods facing outward, onto the Ø14 shoulder of `pin_P2`. The pin's flange stays on the outside.
2. **Pin into the hub.** Press the narrow Ø12 end into the P2 hole from the outer face of the hub, until the shoulder stops against the hub.
3. **Lock the pin.** Drive an M3 × 12 from the inner face of the hub into the end of the pin (head in the counterbore). Tighten fully: the shoulder clamps the hub, and the bogie stays free on the shoulder.
4. **Front arm.** Lay it on the hub's front boss from the outside, pod facing outward. Fasten with 2 × M3 × 20 from the arm side into the hub (heads in counterbores).

**Check:** the bogie swings freely and stops against the arc at 30° each way.

---

## 6. Sides on the body

1. **Spacer.** Put `spacer_P1` on the outside of the P1 hole in the body's side wall.
2. **Side.** Hold the rocker with its inner face against the spacer, P1 hole aligned with the hole in the body, differential lever pointing up.
3. **P1 pin.** Push `pin_P1` from the outside through the hub and the spacer into the body's pillar, all the way to the bottom of the hole (press fit).
4. **Lock P1.** From inside the tub, drive an M3 × 12 through the pillar into the end of the pin, head in the pillar's counterbore. A 0.3 mm gap stays between the pin's flange and the hub, so the rocker turns freely.
5. **Rocker stops.** Above P1 there are two holes in the wall, one on each side of the differential lever. Put a `stop_sleeve` on an M3 × 20 and drive it into each hole until the sleeve sits against the wall. These holes are tight on purpose: drive the screw in slowly.
6. Repeat for the other side.

**Check:** each rocker turns freely through ±30° and stops with the lever and the beam against the sleeves.

Route the servo cables along the beams with zip ties, leaving enough slack at P1 and P2 for full travel. They enter the body through the notches in the top edge of the side walls, behind P1. The front wheels' leads are the tightest, so keep them close to the beams.

---

## 7. Electronics

![Wiring](05_electronics/power_wiring.png)

![Layout inside the body](05_electronics/layout_final.png)

### 7.1 Power path

```
2×18650 ─ BMS ⊕ ─┬─ switch ─ V_SW (6.4–8.4 V) ─┬─ LM2596 IN+ ─ OUT 5.3 V ─┬─ servo bus (6 servos) + C1, C2
                 │                              │                          └─ 1N5819 ─ ESP32 5V
                 │                              └─ 100k ─┬─ GPIO1
                 │                                       └─ 33k ∥ 100 nF ─ GND
                 └─ charger IP2326 B+  (the charger sits before the switch, so it charges with the rover off)
BMS ⊖ ─ LM2596 IN− ─ GND bus ─ ESP32 GND ─ charger B−
```

- The servos are powered **directly from the 5.3 V bus**, not through the ESP32. From the ESP they get only the signal and a common GND.
- Run separate wires from the LM2596 to the bus, and from the bus to each part. Don't daisy-chain the ESP32 behind a servo.
- The 1N5819 lets you plug the ESP32 into a computer over USB while the rover is on: USB power can't flow back into the servo bus.

### 7.2 BMS and battery

**Do not mix up the two sides of the BMS.**

- **Battery pads**, the cells only:
  - **8.4V** to battery + (top of cell 1);
  - **4.2V** to the joint between the two cells;
  - **0V** to battery − (bottom of cell 2).
- **Load pads ⊕ / ⊖**: everything else (switch, LM2596, charger).

Do this on the bench, before the BMS goes into its tray. Order of work:

1. Insert the cells in the holder. Check with the multimeter: about 7–8.4 V across the holder, and about half of that at the middle joint.
2. Solder the battery wires to the BMS in this order: **0V first, then 4.2V, then 8.4V**.
3. Measure ⊕ to ⊖. If it reads 0 V, the BMS is still asleep: connect the charger to USB-C once to wake it.
4. The charger needs only **two wires**: its B+ to ⊕ and its B− to ⊖. Nothing goes to the 0V / 4.2V / 8.4V pads.

### 7.3 Set the LM2596 before connecting anything to it

> ⚠️ Out of the box an LM2596 can output anything up to the input voltage. That is 8.4 V, which kills the servos and the ESP32.

1. Connect only IN+ (through the switch) and IN−. Nothing on the output.
2. Switch on, measure OUT+ to OUT−, and turn the trimmer until it reads **5.3 V**.
3. Switch off. Solder C1 (1000 µF) across OUT+ / OUT−, observing polarity.

### 7.4 Floor (under the deck)

1. **Battery holder.** Set it in the middle of the floor and pull a strap or two zip ties through the two pairs of slots in the floor.
2. **Charger.** Fit the rear panel in its slot first, so you can line up the USB-C with the cutout. Lay the charger board in its cradle at the rear-left, USB-C toward the panel. Put `charger_clamp` across it and drive 2 × M2 × 8–10 into the bosses in the floor. The clamp presses only the board edges and leaves 4 mm in the middle for the wires.
3. **Switch.** Fit it into the Ø8 hole in the rear panel and fix it with its nut (or a drop of glue).
4. Lead the wires up from the floor while it is still open: the battery leads and the charger's B+ / B− go to the BMS (rear right of the deck), the switch wires go to ⊕ and to the LM2596 (rear left). Cut them long enough to lift the deck out later.

### 7.5 Deck

1. Screw the deck onto the 6 posts with 6 × M2 × 10, heads on top.
2. Rear left: mount the LM2596 on `lm2596_plate` with 2 × M2 × 6, then screw the plate to the deck grid with 2 × M2 × 8.
3. Rear right: put the BMS in `bms_tray_48x20` and screw the tray to the grid with 2 × M2 × 8.
4. Front: the ESP32-S3-CAM sits on the left, with the antenna forward and USB toward the rear. The perfboard sits on the right. Between the body pillars there are 62 mm for 58 mm of boards, so keep them close together.
5. Hold each board with 2–3 `board_clip` clips. A clip goes on any grid hole that is 2.5–5 mm outside the board's edge, at a spot where no wires leave the board.
   - **Fitting a clip:** drive an M2 × 20 through the clip into the grid, loosely. Turn the clip until its slot catches the board edge, then tighten.
   - The board edge sits 10 mm above the deck, which leaves room for the wires soldered underneath.
   - Shift a board a few millimetres if needed so its edges land within reach of the grid holes.

![Board clip and charger clamp](06_final_print/new_parts.png)

### 7.6 Perfboard

Use the wiring diagram above.

- **Power buses.** Run a **5.3 V bus** and a **GND bus** along the board with thick wire or tinned bridges. Feed them from the LM2596 OUT+ / OUT−.
- **Servo connectors.** Solder the 6 three-pin headers at the rear end of the board, with pins in the order GND – V+ – S. Tie GND to the GND bus and V+ to the 5.3 V bus.
  - MG90S lead colours: brown is GND, red is V+, orange is the signal.
  - Label each connector L1…R3.
- **C2 (1000 µF).** Solder it across the buses, **lying flat**: standing up, it hits the lid.
- **D1 (1N5819).** From the 5.3 V bus to the ESP32's 5V pin, with the stripe toward the ESP32.
- **Battery divider.** Run a wire from V_SW (after the switch) to a 100 kΩ resistor. Connect the other end to a node, then 33 kΩ from the node to GND, with the 100 nF across the 33 kΩ. Run a wire from the node to GPIO1.
- **Signals.** Run six separate wires from the ESP32 to the S pins:

| Connector | Wheel | ESP32 GPIO |
|---|---|---|
| L1 | left front | 14 |
| L2 | left middle | 21 |
| L3 | left rear | 38 |
| R1 | right front | 39 |
| R2 | right middle | 40 |
| R3 | right rear | 41 |

Plus the ESP32's GND to the GND bus.

> **Don't insert a microSD card.** The slot on the back of the board uses GPIO38/39/40, the same pins as L3, R1 and R2.

### 7.7 Camera

Stick the camera to the inside of the front panel with double-sided tape or a little hot glue, lens centred in the Ø10.6 window. Hold the panel next to its slot and plug the ribbon into the ESP32, contacts facing the right way (check before closing the latch). The ribbon is only ~5 cm long: if it doesn't reach the connector, turn the ESP32 around on the deck. The panel goes into its slot in [section 8](#8-panels-lid-and-differential).

### 7.8 Before closing up

- With the servos unplugged, switch on and measure 5.3 V on the bus and ~5.0 V on the ESP32's 5V pin (after the diode).
- Plug in the servos and check each plug's orientation: brown to GND.

---

## 8. Panels, lid and differential

![Differential](04_assembly/4_differential.png)

1. **Front panel.** Slide the front panel (with the camera on it) into its slot from above, outer face forward. The rear panel is already in place. The lid holds both panels in.
2. **Bar on the lid.** Set `diff_bar` on the post of the lid. Put `pivot_bushing_M4` into the bar's centre hole from above, flange up, and drive an M4 × 12 through it into the post. Tighten fully: the bushing is clamped, and the bar turns freely on it.
3. **Lid.** Put the lid on the body with the differential post toward the rear. Fasten it with 4 screws into the corners.
4. **Neutral.** Stand the rover on a flat surface. Both differential levers should point straight up and the bar should lie straight across the body.
5. **Links onto the levers.** Each link has two eyes:
   - the eye with the **horizontal** hole goes on the rocker's lever;
   - the eye with the **vertical** hole goes under the end of the bar.

   Push `bushing_lever_4.6` through the lever eye from the body-centre side, flange toward the centre. Drive an M3 × 12 into the top hole of the lever.
6. **Links onto the bar.** Push `bushing_bar_7.3` up through the other eye from below and drive an M3 × 16 from below into the end of the bar.
7. Repeat for the other link.

**To open the rover later:** remove the 2 × M3 × 16 at the ends of the bar and the 4 lid screws. The links stay on the levers.

---

## 9. Mechanical checks

- [ ] On a flat surface the body is level and the bar lies straight across.
- [ ] Put a ~4 cm block under one front wheel. That side's rocker turns one way and the other side's rocker turns the opposite way. The body tilts by only half the angle, and all six wheels stay on the ground.
- [ ] Each rocker stops against its sleeves at ±30°, and each bogie against its arc at ±30°. Nothing rubs.
- [ ] At the extreme angles, the links and their screws don't touch the lid: they move in the notches along the lid's edges.
- [ ] No wheel rubs its pod in any suspension position.
- [ ] The servo cables have slack at P1 and P2 over the full travel and don't get pinched by the links.

---

## 10. Firmware, first run and calibration

See [06_firmware/README.md](06_firmware/README.md) for details. In short:

1. Flash the board with PlatformIO (`cd 06_firmware`, `pio run -t upload`) through the USB-C port marked **TTL**.
2. Switch the rover on. Connect your phone to the `Rover` Wi-Fi network (password `12345678`) and open http://192.168.4.1.
3. **Calibration** (Calibration tab). Put the rover on a stand so the wheels hang free. For each wheel:
   - set the neutral trim until the wheel stands still;
   - check the direction of rotation with ▶;
   - save.
4. **Battery** (Settings → Battery). Measure the battery with a multimeter and enter the value: the divider factor adjusts itself.
5. **Camera** (Settings → Camera). If the picture is upside down or mirrored, turn on flip or mirror.
6. **Drive** tab: joystick, video, ⛶ for fullscreen.

If the video never appears and the log says `camera: … no frame`, the problem is the camera module or its ribbon, not Wi-Fi.

---

## 11. Charging and battery safety

- Charge through the USB-C in the rear panel. The switch can be off: the charger is on the battery side of the switch.
- The firmware warns at 6.9 V and limits speed to 30 % below 6.5 V. Stop driving and charge then; the BMS cuts off at its own lower limit.
- Use two matched cells. Never short the holder or the BMS pads while working on the wiring, and keep the cells out of the rover when you solder near them.

---

## Appendix A. Fits and tuning for your printer

All STLs come from the CadQuery scripts in [`cad/`](cad). Model holes are the nominal size + 0.4 mm (`SHRINK`), which suits the author's Bambu A1 mini. On a different printer, tune these values and regenerate:

| Fit | Model size | Parameter (file) |
|---|---|---|
| MG90S in the pod | 23.9 × 12.9 mm pocket for a 23.2 × 12.2 mm servo | `FIT`, `SHRINK` (`pod_wheel.py`) |
| Cross horn in the wheel | arm width + 0.7 mm | `HORN_FIT` (`pod_wheel.py`) |
| Wheel on the pod collar | Ø43.4 bore on a Ø42 collar | `SLIP_GAP` (`pod_wheel.py`) |
| P1 / P2 pins pressed in | Ø12.3 hole for a Ø12 pin | `P1_PRESS` (`body_final.py`), `PIN_PRESS` (`suspension.py`) |
| Bogie on the P2 shoulder | Ø14.7 for Ø14 | `PIN_RUN` (`suspension.py`) |
| Rocker on the P1 pin | Ø12.7 for Ø12 | `P1_RUN` (`suspension.py`) |
| M2 / M3 / M4 screwed into plastic | Ø2.05 / Ø3.1 / Ø4.1 (rocker stop holes: Ø2.9) | `TAP`, `STOP_TAP` (`body_final.py`); `M2_TAP` (`pod_wheel.py`), `M3_TAP` (`suspension.py`) |
| M2 / M3 / M4 clearance | Ø3.0 / Ø3.8 / Ø4.8 | `CLR` (`body_final.py`); `M2_CLR` (`pod_wheel.py`), `M3_CLR` (`suspension.py`) |
| Screw head counterbore | Ø5.8 × 3 mm (M4: Ø7.8 × 4 mm) | `HEAD` (`body_final.py`); `HEAD_D`, `HEAD_H` (`pod_wheel.py`) |

To regenerate the final set, install CadQuery (`pip install cadquery`) and run from `cad/`:

```bash
python export_final.py ../06_final_print
```

This rebuilds everything in `1_changed/` and the body, differential and electronics parts in `2_unchanged/`. The suspension parts (`pod`, `front_arm`, `bogie`, `rocker_hub_L/R`, `pin_P2`) are defined in `suspension.py` and `pod_wheel.py`; the STLs in the repository are the ones the prototype was printed from.
