"""Rocker-Bogie rover — body v2: tub, lid (with grid), deck, front (camera) / rear panels,
P1 pins, rocker stops, differential bar + printed links, electronics adapters.
Frame as suspension.py: X along rover (0 = front wheel axis), Y height, Z lateral (+ = left).
"""
import math
import cadquery as cq
import suspension as s

TAP = {"M2": 2.05, "M3": 3.1, "M4": 4.1}      # screw-in holes (user rule)
CLR = {"M2": 3.0, "M3": 3.8, "M4": 4.8}       # through holes
HEAD = {"M2": (5.8, 3.0), "M3": (5.8, 3.0), "M4": (7.8, 4.0)}   # recess D x depth
SHRINK = 0.4

X0, X1 = 30.0, 180.0
ZW = 45.0
Y0, Y1 = 55.0, 110.0      # v2: floor lowered 10 mm (clearance 55)
WALL = FLOOR = 2.4
XI0, XI1, ZI, YF = X0 + WALL, X1 - WALL, ZW - WALL, Y0 + FLOOR
LID_T = 5.0
Y_LID = Y1 + LID_T        # 115

P1 = s.P1
PIL_X = (83.0, 127.0)
PIL_Z = 31.0
PIL_TOP = 109.0
P1_FLOOR = 5.0
P1_PRESS = 12.0 - 0.1 + SHRINK

SLEEVE_OD, SLEEVE_L = 8.0, 10.0
STOP_TAP = TAP["M3"] - 0.2            # final: horizontal stop-screw holes were loose (3.1 -> 2.9)
_r_stop = 21.1
_a = 120 + math.degrees(math.asin((6 + SLEEVE_OD / 2) / _r_stop))
STOPS = [(P1[0] + _r_stop * math.cos(math.radians(a)), P1[1] + _r_stop * math.sin(math.radians(a)))
         for a in (_a, 180 - _a)]

LID_POSTS = [(41.5, 40.0), (168.5, 40.0)]
PANEL_T, PANEL_SLOT = 3.0, 3.0 + 0.4 + 0.2
PANEL_HW = 38.0
OPEN_HW, OPEN_Y = 32.0, (60.0, Y1 + 1)
CABLE_NOTCH = (138.0, 154.0, 100.0)
GRID = 10.0

# deck
DECK_X = (44.0, 173.5)
DECK_HW = 30.0
DECK_Y = (80.0, 85.0)
DECK_POSTS = [(48.0, 26.0), (48.0, -26.0), (105.0, 26.0), (105.0, -26.0), (166.0, -26.0), (166.0, 0.0)]

# electronics (positions in body frame)
BATT = (63.5, 140.5, 19.75, 21.0)          # x0, x1, half width, height  (77 x 39.5)
STRAPS_X = (82.0, 122.0)
CHG_Z = (11.7, 30.5)                         # charger 18.2 + 0.6
CHG_X = (142.0, 173.9)
CHG_LEDGE = 3.0
CHG_PCB_TOP = Y0 + FLOOR + CHG_LEDGE + 1.6     # 62.0 (PCB up to 1.6 thick)
CHG_CLAMP_X = 147.5
CHG_BOSS_Z = (6.5, 35.7)
CHG_BAR_Y0 = CHG_PCB_TOP + 4.0                 # bar underside 66 (4 mm free for wires over the PCB)
CHG_BOSS_TOP = CHG_BAR_Y0 - 0.6                # 0.6 preload: screws bend the bar onto the PCB edges
USB_C = (21.1, 63.2, 12.5, 7.0)               # z, y centre, w, h of rear-panel cut
SWITCH = (-12.5, 64.0, 9.4, 5.0)              # z, y centre (w, h unused since v3)
SWITCH_D = 8.0                                # v3: round switch, real Ø8
CAM_Y, CAM_SQ, CAM_T = 100.0, 8.5 + SHRINK + 0.2, 5.0   # lens centre, module square, module depth
LENS_D = 10.0 + SHRINK + 0.2                  # final: real lens Ø10

# differential
DIFF_X = 145.0
LINK_Z = s.Z_HUB0 - 0.3 - 2.0              # eye centre lateral at lever end (47.9)
EYE_LEVER_T, EYE_BAR_T = 4.0, 7.0
BAR_Y = (122.0, 131.0)                     # v2.1: 9 mm, pivot on flanged bushing
BAR_W = 10.0
BAR_HALF = LINK_Z + 5.0
EYE_D = 10.0
BUSH_OD = 5.0
EYE_WAIST, EYE_FACE = BUSH_OD + SHRINK + 0.2, BUSH_OD + SHRINK + 1.2   # hourglass hole


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0).translate(
        ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))


def cyl_dir(p, d, r, h):
    return cq.Workplane("XY").add(cq.Solid.makeCylinder(r, h, cq.Vector(*p), cq.Vector(*d)))


def zcyl(x, y, r, z0, z1):
    return cyl_dir((x, y, z0), (0, 0, 1), r, z1 - z0)


def ycyl(x, z, r, y0, y1):
    return cyl_dir((x, y0, z), (0, 1, 0), r, y1 - y0)


def xcyl(y, z, r, x0, x1):
    return cyl_dir((x0, y, z), (1, 0, 0), r, x1 - x0)


def cone_dir(p, d, r0, r1, h):
    return cq.Workplane("XY").add(cq.Solid.makeCone(r0, r1, h, cq.Vector(*p), cq.Vector(*d)))


def zs(a, b):
    return tuple(sorted((a, b)))


def both(fn):
    return fn(1).union(fn(-1))


# ---------------- tub ----------------
def tub():
    b = box(X0, X1, Y0, Y1, -ZW, ZW).cut(box(XI0, XI1, YF, Y1 + 1, -ZI, ZI))
    b = b.union(both(lambda sg: box(*PIL_X, YF - 0.01, PIL_TOP, *zs(sg * PIL_Z, sg * (ZI + 0.01)))))
    for xb0, xb1, xs0, xs1 in ((XI0, 44.0, XI0, XI0 + PANEL_SLOT), (166.0, XI1, XI1 - PANEL_SLOT, XI1)):
        b = b.union(both(lambda sg: box(xb0, xb1, YF - 0.01, Y1, *zs(sg * 34.0, sg * (ZI + 0.01)))))
        b = b.cut(box(xs0, xs1, YF, Y1 + 1, -(PANEL_HW + 0.4), PANEL_HW + 0.4))
    for xw0, xw1 in ((X0 - 1, XI0 + 0.01), (XI1 - 0.01, X1 + 1)):
        b = b.cut(box(xw0, xw1, *OPEN_Y, -OPEN_HW, OPEN_HW))
    for x, z in LID_POSTS:
        for sz in (1, -1):
            b = b.cut(ycyl(x, sz * z, TAP["M2"] / 2, Y1 - 18, Y1 + 1))
    for x, z in DECK_POSTS:
        b = b.union(ycyl(x, z, 3.5, YF - 0.01, DECK_Y[0]))
        b = b.cut(ycyl(x, z, TAP["M2"] / 2, DECK_Y[0] - 16, DECK_Y[0] + 1))
    for sg in (1, -1):
        zf, zp = sg * PIL_Z, sg * (PIL_Z + P1_FLOOR)
        b = b.cut(zcyl(*P1, P1_PRESS / 2, *zs(zp, sg * (ZW + 1))))
        b = b.cut(zcyl(*P1, CLR["M3"] / 2, *zs(zf - sg, zp)))
        b = b.cut(zcyl(*P1, HEAD["M3"][0] / 2, *zs(zf - sg, zf + sg * HEAD["M3"][1])))
        for x, y in STOPS:
            b = b.cut(zcyl(x, y, STOP_TAP / 2, *zs(sg * (ZW - 12), sg * (ZW + 1))))
        b = b.cut(box(CABLE_NOTCH[0], CABLE_NOTCH[1], CABLE_NOTCH[2], Y1 + 1, *zs(sg * (ZI - 1), sg * (ZW + 1))))
    for xc in STRAPS_X:
        for sz in (1, -1):
            b = b.cut(box(xc - 10.5, xc + 10.5, Y0 - 1, YF + 1, *zs(sz * 22.3, sz * 25.7)))
    # final: 2 bosses for the charger clamp bar (M2 screw-in)
    for z in CHG_BOSS_Z:
        b = b.union(ycyl(CHG_CLAMP_X, z, 3.0, YF - 0.01, CHG_BOSS_TOP))
        b = b.cut(ycyl(CHG_CLAMP_X, z, TAP["M2"] / 2, YF - 1.5, CHG_BOSS_TOP + 1))
    # charger cradle: ledges under PCB edges + side lips
    z0, z1 = CHG_Z
    for zl0, zl1, h in ((z0, z0 + 1.5, CHG_LEDGE), (z1 - 1.5, z1, CHG_LEDGE),
                        (z0 - 1.5, z0, CHG_LEDGE + 3), (z1, z1 + 1.5, CHG_LEDGE + 3)):
        b = b.union(box(*CHG_X, YF - 0.01, YF + h, zl0, zl1))
    return b


# ---------------- lid ----------------
def lid_keepouts():
    k = [((DIFF_X, 0.0), 11.0)] + [((x, sz * z), 6.0) for x, z in LID_POSTS for sz in (1, -1)]
    return k


def lid():
    l = box(X0, X1, Y1, Y_LID, -ZW, ZW)
    # clearance for link screw heads at the levers and at the bar ends
    l = l.cut(both(lambda sg: box(85.0, 125.0, Y1 - 1, Y_LID + 1, *zs(sg * 38.5, sg * (ZW + 1)))))
    l = l.cut(both(lambda sg: box(82.0, 168.0, Y1 - 1, Y_LID + 1, *zs(sg * 40.0, sg * (ZW + 1)))))
    for x, z in LID_POSTS:
        for sz in (1, -1):
            l = l.cut(ycyl(x, sz * z, CLR["M2"] / 2, Y1 - 1, Y_LID + 1))
            l = l.cut(ycyl(x, sz * z, HEAD["M2"][0] / 2, Y_LID - HEAD["M2"][1], Y_LID + 1))
    l = l.union(ycyl(DIFF_X, 0, 7.0, Y_LID - 0.01, BAR_Y[0]))
    l = l.cut(ycyl(DIFF_X, 0, TAP["M4"] / 2, BAR_Y[0] - 12, BAR_Y[0] + 1))
    # mounting grid M2, pitch 10
    keep = lid_keepouts()
    for i in range(15):
        for j in range(9):
            x, z = 35.0 + GRID * i, -40.0 + GRID * j
            if any(math.dist((x, z), c) < r for c, r in keep):
                continue
            if abs(z) > 37 and 80 <= x <= 170:
                continue
            l = l.cut(ycyl(x, z, TAP["M2"] / 2, Y1 - 1, Y_LID + 1))
    return l


# ---------------- deck ----------------
def deck():
    d = box(*DECK_X, *DECK_Y, -DECK_HW, DECK_HW)
    for x, z in DECK_POSTS:
        d = d.cut(ycyl(x, z, CLR["M2"] / 2, DECK_Y[0] - 1, DECK_Y[1] + 1))
        d = d.cut(ycyl(x, z, HEAD["M2"][0] / 2, DECK_Y[1] - HEAD["M2"][1], DECK_Y[1] + 1))
    for i in range(13):
        for j in range(5):
            x, z = 50.0 + GRID * i, -20.0 + GRID * j
            if x > DECK_X[1] - 4 or any(math.dist((x, z), p) < 6.5 for p in DECK_POSTS):
                continue
            d = d.cut(ycyl(x, z, TAP["M2"] / 2, DECK_Y[0] - 1, DECK_Y[1] + 1))
    return d


# ---------------- panels ----------------
def panel_blank(x_inner_face_sign):
    """panel in assembly position; x_inner_face_sign: +1 front (inner face at +x), -1 rear."""
    if x_inner_face_sign > 0:
        return box(XI0, XI0 + PANEL_T, YF, Y1 - 0.3, -PANEL_HW, PANEL_HW)
    return box(XI1 - PANEL_T, XI1, YF, Y1 - 0.3, -PANEL_HW, PANEL_HW)


CAM_BOSS = (8.0, 16.0, 92.0, 105.0)          # depth, width, y0, y1


def front_panel():
    """v3: no camera boss/channel (blocked the camera); lens window only, camera glued/taped on the inner face."""
    p = panel_blank(1)
    p = p.cut(xcyl(CAM_Y, 0, LENS_D / 2, XI0 - 1, XI0 + PANEL_T + 1))                 # final: Ø10.6 through
    p = p.cut(cone_dir((XI0 - 0.01, CAM_Y, 0), (1, 0, 0), LENS_D / 2 + 1.0, LENS_D / 2, 1.0))  # 1 mm chamfer outside
    return p


def rear_panel():
    p = panel_blank(-1)
    z, y, w, h = USB_C
    p = p.cut(box(XI1 - PANEL_T - 1, XI1 + 1, y - h / 2, y + h / 2, z - w / 2, z + w / 2))
    z, y = SWITCH[0], SWITCH[1]
    p = p.cut(xcyl(y, z, (SWITCH_D + SHRINK) / 2, XI1 - PANEL_T - 1, XI1 + 1))   # v3: round switch Ø8
    return p


# ---------------- differential ----------------
PIV_OD, PIV_FL, PIV_RECESS = 8.0, 11.0, 5.3


def pivot_bushing():
    """M4 through; tube from post top to 0.3 above the recess floor, flange 1 mm."""
    L = (BAR_Y[1] - PIV_RECESS - BAR_Y[0]) + 0.3
    p = ycyl(0, 0, PIV_OD / 2, 0, L).union(ycyl(0, 0, PIV_FL / 2, L - 0.01, L + 1.0))
    return p.cut(ycyl(0, 0, CLR["M4"] / 2, -1, L + 2))


def diff_bar():
    b = box(DIFF_X - BAR_W / 2, DIFF_X + BAR_W / 2, *BAR_Y, -BAR_HALF, BAR_HALF)
    b = b.union(ycyl(DIFF_X, 0, 8.5, *BAR_Y))
    for sz in (1, -1):
        b = b.union(ycyl(DIFF_X, sz * BAR_HALF, BAR_W / 2, *BAR_Y))
    # pivot: bar turns on a flanged bushing (tube Ø8, flange Ø11) clamped by M4 to the post
    b = b.cut(ycyl(DIFF_X, 0, (PIV_OD + SHRINK + 0.2) / 2, BAR_Y[0] - 1, BAR_Y[1] + 1))
    b = b.cut(ycyl(DIFF_X, 0, (PIV_FL + 0.6) / 2, BAR_Y[1] - PIV_RECESS, BAR_Y[1] + 1))
    for sz in (1, -1):
        b = b.cut(ycyl(DIFF_X, sz * LINK_Z, TAP["M3"] / 2, BAR_Y[0] - 1, BAR_Y[1] + 1))
    return b


def hourglass(p, d, length):
    """double-cone hole along unit dir d, centred at p, total length."""
    h = length / 2 + 0.01
    a = cone_dir(p, d, EYE_WAIST / 2, EYE_FACE / 2, h)
    b = cone_dir(p, tuple(-v for v in d), EYE_WAIST / 2, EYE_FACE / 2, h)
    return a.union(b)


LEVER_EYE = (s.LEVER_TOP[0], s.LEVER_TOP[1], LINK_Z)
BAR_EYE_Y = BAR_Y[0] - 0.3 - EYE_BAR_T / 2       # 118.2
BAR_EYE = (DIFF_X, BAR_EYE_Y, LINK_Z)


def link(sg=1):
    """lever eye: disc in XY (pin along Z); bar eye: disc in XZ (pin along Y).
    Body of the link sits between y = lever_y-5 .. bar eye top so it prints flat (y-down)."""
    lx, ly, lz = LEVER_EYE
    bx, by, bz = BAR_EYE
    y_lo = ly - EYE_D / 2                        # 115.0 (common print bed)
    y_hi_bar = BAR_Y[0] - 0.3
    z0, z1 = lz - EYE_LEVER_T / 2, lz + EYE_LEVER_T / 2
    l = zcyl(lx, ly, EYE_D / 2, z0, z1)                                    # lever eye
    l = l.union(box(lx - EYE_D / 2, bx, y_lo, y_hi_bar, z0, z1))           # rod (also supports the eye in print)
    l = l.union(ycyl(bx, bz, EYE_D / 2, y_lo, y_hi_bar))                    # bar eye
    l = l.cut(hourglass((lx, ly, lz), (0, 0, 1), EYE_LEVER_T))
    l = l.cut(hourglass((bx, (y_lo + y_hi_bar) / 2, bz), (0, 1, 0), y_hi_bar - y_lo))
    return l if sg > 0 else l.mirror("XY")


def bushing(length):
    """flange Ø8x1 + tube Ø5 x length, M3 through."""
    b = zcyl(0, 0, 4.0, 0, 1.0).union(zcyl(0, 0, BUSH_OD / 2, 0.99, 1.0 + length))
    return b.cut(zcyl(0, 0, CLR["M3"] / 2, -1, length + 2))


BUSH_LEVER_L = EYE_LEVER_T + 0.6                                  # 0.3 play each side
BUSH_BAR_L = (BAR_Y[0] - (LEVER_EYE[1] - EYE_D / 2)) + 0.3          # 7.3


# ---------------- pins, spacers, sleeves ----------------
def pin_p1():
    z_in = PIL_Z + P1_FLOOR
    z_fl = s.Z_HUB1 + 0.3
    p = zcyl(*P1, 6.0, z_in, z_fl).union(zcyl(*P1, 10.0, z_fl, z_fl + 2))
    return p.cut(zcyl(*P1, TAP["M3"] / 2, z_in - 1, z_in + 10))


def spacer_p1():
    return zcyl(*P1, 11.0, ZW, s.Z_HUB0 - 0.3).cut(zcyl(*P1, (12.0 + 0.6) / 2, ZW - 1, s.Z_HUB0))


def sleeve(x, y):
    return zcyl(x, y, SLEEVE_OD / 2, ZW, ZW + SLEEVE_L).cut(zcyl(x, y, CLR["M3"] / 2, ZW - 1, ZW + SLEEVE_L + 1))


# ---------------- electronics adapters (screw into deck grid) ----------------
def plate_with_grid_screws(L, W, T, holes):
    p = box(-L / 2, L / 2, 0, T, -W / 2, W / 2)
    for x, z in holes:
        p = p.cut(ycyl(x, z, CLR["M2"] / 2, -1, T + 1))
        p = p.cut(ycyl(x, z, HEAD["M2"][0] / 2, T - HEAD["M2"][1], T + 1))
    return p


LM_POS, BMS_POS = (145.0, 10.0), (145.0, -20.0)


def lm2596_plate():
    """LM2596 43.3x21.2: plate 46x24x5, deck screws at +-20 (grid), 2 diagonal standoffs h3
    for the module holes (assumed 30 x 16 diagonal), M2 screw-in."""
    p = plate_with_grid_screws(46, 24, 5, [(-20, 0), (20, 0)])
    for x, z in ((-15, -8), (15, 8)):
        p = p.union(ycyl(x, z, 3.0, 4.99, 8.0)).cut(ycyl(x, z, TAP["M2"] / 2, 2.0, 9.0))
    return p


def bms_tray():
    """BMS 45x14.5: tray base 5 + lips 2, deck screws at +-20."""
    iL, iW = 45 + 0.6, 14.5 + 0.6
    p = plate_with_grid_screws(iL + 3, iW + 3, 5, [(-20, 0), (20, 0)])
    p = p.union(box(-iL / 2 - 1.5, iL / 2 + 1.5, 4.99, 7.0, -iW / 2 - 1.5, iW / 2 + 1.5)
                .cut(box(-iL / 2, iL / 2, 4.9, 7.1, -iW / 2, iW / 2)))
    return p


def chg_clamp():
    """charger clamp bar across the charger near its front end; feet press only the PCB edges."""
    x0, x1 = CHG_CLAMP_X - 3.0, CHG_CLAMP_X + 3.0
    z0, z1 = CHG_BOSS_Z[0] - 3.0, CHG_BOSS_Z[1] + 3.0
    c = box(x0, x1, CHG_BAR_Y0, CHG_BAR_Y0 + 3.0, z0, z1)
    cz0, cz1 = CHG_Z
    for f0, f1 in ((cz0 + 0.3, cz0 + 2.8), (cz1 - 2.8, cz1 - 0.3)):
        c = c.union(box(x0, x1, CHG_PCB_TOP, CHG_BAR_Y0 + 0.01, f0, f1))
    for z in CHG_BOSS_Z:
        c = c.cut(ycyl(CHG_CLAMP_X, z, CLR["M2"] / 2, CHG_BAR_Y0 - 1, CHG_BAR_Y0 + 4))
    return c


def board_clip(h=10.0):
    """universal PCB edge clip: round column Ø10 on any deck grid hole, slot for the board edge at height h.
    Rotate it around the screw to catch the edge, then tighten (M2x20 through, head on top)."""
    r, slot, lip, eng0 = 5.0, 1.6 + SHRINK + 0.2, 2.0, 2.5
    top = h + slot + lip
    c = ycyl(0, 0, r, 0, top)
    c = c.cut(box(eng0, r + 1, h, h + slot, -r - 1, r + 1))
    return c.cut(ycyl(0, 0, CLR["M2"] / 2, -1, top + 1))


def standoff(h):
    return ycyl(0, 0, 3.0, 0, h).cut(ycyl(0, 0, CLR["M2"] / 2, -1, h + 1))


# ---------------- mock-ups for checks / drawings ----------------
CARRIER = (45.0, 115.0, 25.0, DECK_Y[1] + 3.0)     # 70x50 protoboard on 3 mm standoffs


def mocks():
    m = {"battery": box(BATT[0], BATT[1], YF, YF + BATT[3], -BATT[2], BATT[2]),
         "charger": box(CHG_X[0] + 0.3, CHG_X[1] - 0.3, YF + CHG_LEDGE, YF + CHG_LEDGE + 5, CHG_Z[0] + 0.3, CHG_Z[1] - 0.3),
         "carrier": box(CARRIER[0], CARRIER[1], CARRIER[3], CARRIER[3] + 1.6, -CARRIER[2], CARRIER[2]),
         "esp32": box(47.0, 114.6, CARRIER[3] + 1.6 + 11.0, CARRIER[3] + 1.6 + 11.0 + 6.0, -14.05, 14.05),
         "lm2596": box(LM_POS[0] - 21.65, LM_POS[0] + 21.65, DECK_Y[1] + 8, DECK_Y[1] + 8 + 14, LM_POS[1] - 10.6, LM_POS[1] + 10.6),
         "bms": box(BMS_POS[0] - 22.5, BMS_POS[0] + 22.5, DECK_Y[1] + 5, DECK_Y[1] + 8, BMS_POS[1] - 7.25, BMS_POS[1] + 7.25),
         "camera": box(XI0 + PANEL_T, XI0 + PANEL_T + CAM_T - 0.3, CAM_Y - 4.25, CAM_Y + 4.25, -4.25, 4.25)}
    return m


def static_parts():
    p = {"tub": tub(), "lid": lid(), "deck": deck(), "front_panel": front_panel(), "rear_panel": rear_panel(),
         "lm_plate": lm2596_plate().translate((LM_POS[0], DECK_Y[1], LM_POS[1])),
         "bms_tray": bms_tray().translate((BMS_POS[0], DECK_Y[1], BMS_POS[1]))}
    for sg in (1, -1):
        mir = (lambda w: w) if sg > 0 else (lambda w: w.mirror("XY"))
        p[f"pinP1_{sg}"] = mir(pin_p1())
        p[f"spacer_{sg}"] = mir(spacer_p1())
        for i, (x, y) in enumerate(STOPS):
            p[f"sleeve{i}_{sg}"] = mir(sleeve(x, y))
    p.update(mocks())
    return p
