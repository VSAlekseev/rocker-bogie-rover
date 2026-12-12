"""Rocker-Bogie rover — test motor pod + wheel (MG90S 360).
Axes: servo shaft = Z, +Z outward (toward wheel face). Shaft at origin.
Rule for user's printer: holes/pockets are modelled +0.4 mm over the real size.
"""
import math
import cadquery as cq

SHRINK = 0.4      # hole shrink on user's A1 mini
FIT = 0.3         # extra clearance for servo pocket

# ---- MG90S (seller drawing) ----
BODY_L, BODY_W = 23.2, 12.2
BELOW_TAB = 17.2          # body height below tabs
TAB_T = 2.4
TAB_L = 32.4
HOUSING_TOP = 8.7         # above tab top
SPLINE_TOP = 12.4         # above tab top
SHAFT_TO_END = 5.9        # shaft axis -> near end of body
BODY_CX = BODY_L / 2 - SHAFT_TO_END   # body centre X relative to shaft (= 5.7)

# ---- cross horn ----
HORN_LONG = 35.8
HORN_SHORT = 18.8
HORN_HUB_D = 7.4
HORN_ARM_W_HUB, HORN_ARM_W_TIP = 6.5, 4.5   # measured by user
HORN_FIT = 0.2 + 0.5                        # total extra width (v3: +0.5)
HORN_T = 1.8 + 0.5                          # pocket depth
HUB_HOLE_D = 8.6                            # through hole for raised hub boss

# ---- M2 fasteners (user rule) ----
M2_TAP = 2.0 + 0.15 - 0.1  # screw-in hole (v4: -0.1)
WHEEL_TAP = 2.0 + 0.15     # horn screws in wheel: OK as is
M2_CLR = 2.0 + 0.8 + 0.2   # clearance hole (v3: +0.2)
HEAD_D = 5.8               # head recess (user rule, M2/M3)
HEAD_H = 3.0
M2_HEAD_D, M2_HEAD_H = HEAD_D, HEAD_H
CABLE_W = 8.0 + SHRINK
CABLE_H = 8.0
HORN_ARM_BOTTOM = 11.6    # Z of horn arm underside (estimated)

# ---- pod ----
POD_D = 52.0
COLLAR_D = 42.0
COLLAR_TOP = 9.0
POD_BOTTOM = -(BELOW_TAB + TAB_T) - 0.1   # -19.7
CAP_T = 3.0

# ---- wheel ----
RIM_D = 64.0
LUG_H = 3.0
RIM_WALL = 2.5
WHEEL_W = 32.0
DISC_IN = HORN_ARM_BOTTOM
DISC_T = 5.5
DISC_OUT = DISC_IN + DISC_T                 # 15.6
WHEEL_IN = DISC_OUT - WHEEL_W               # -16.4
SLIP_GAP = 0.5                               # radial gap collar <-> wheel bore
BORE_D = COLLAR_D + 2 * SLIP_GAP + SHRINK    # 43.4
SKIRT_D = BORE_D + 5.0
SKIRT_BOTTOM = 1.0
N_LUGS = 12
LUG_ANGLE = 45


def box(x0, x1, y0, y1, z0, z1):
    return (cq.Workplane("XY")
            .box(x1 - x0, y1 - y0, z1 - z0, centered=False)
            .translate((x0, y0, z0)))


def pod():
    pl = BODY_L + FIT + SHRINK
    pw = BODY_W + FIT + SHRINK
    tl = TAB_L + FIT + SHRINK
    body = (cq.Workplane("XY").workplane(offset=POD_BOTTOM)
            .circle(POD_D / 2).extrude(-POD_BOTTOM))
    collar = cq.Workplane("XY").circle(COLLAR_D / 2).extrude(COLLAR_TOP)
    p = body.union(collar)
    # body pocket (through, open at back and through collar)
    p = p.cut(box(BODY_CX - pl / 2, BODY_CX + pl / 2, -pw / 2, pw / 2,
                  POD_BOTTOM - 1, COLLAR_TOP + 1))
    # tab pocket (servo inserted from the back, tabs stop on ceiling z=0)
    p = p.cut(box(BODY_CX - tl / 2, BODY_CX + tl / 2, -pw / 2, pw / 2,
                  POD_BOTTOM - 1, 0))
    # cable exit at the shaft-side end, bottom
    near = BODY_CX - pl / 2
    p = p.cut(box(near - 4.5, near + 1, -CABLE_W / 2, CABLE_W / 2,
                  POD_BOTTOM - 1, POD_BOTTOM + CABLE_H))
    # 3 cap screw holes, M2x20 screw-in, ends below z=0 (inside body, not collar)
    for x, y in CAP_SCREWS:
        p = p.cut(cq.Workplane("XY").workplane(offset=POD_BOTTOM - 1)
                  .center(x, y).circle(M2_TAP / 2).extrude(1 + 19.4))
    return p


CAP_SCREWS = [(-17.0, 0.0), (9.0, 17.5), (9.0, -17.5)]


def cap():
    near = BODY_CX - (BODY_L + FIT + SHRINK) / 2
    zb = POD_BOTTOM - CAP_T
    c = (cq.Workplane("XY").workplane(offset=zb)
         .circle(POD_D / 2).extrude(CAP_T))
    for x, y in CAP_SCREWS:
        c = c.cut(cq.Workplane("XY").workplane(offset=zb - 1)
                  .center(x, y).circle(M2_CLR / 2).extrude(CAP_T + 2))
        # head recess on the outer (back) face
        c = c.cut(cq.Workplane("XY").workplane(offset=zb - 1)
                  .center(x, y).circle(M2_HEAD_D / 2).extrude(1 + M2_HEAD_H))
    # cable hole, under the shaft-side end of the servo
    c = c.cut(box(near - 4.5, near + 1, -CABLE_W / 2, CABLE_W / 2,
                  zb - 1, POD_BOTTOM + 1))
    return c


def horn_pocket(z0, depth):
    """Cross horn outline offset by clearance, extruded from z0 upward."""
    off = HORN_FIT / 2
    wp = cq.Workplane("XY").workplane(offset=z0)
    hub = wp.circle(HORN_HUB_D / 2 + off).extrude(depth)
    r_long = HORN_LONG / 2
    r_short = HORN_SHORT / 2
    shapes = hub
    for ang, r, w0, w1 in [(0, r_long, HORN_ARM_W_HUB, HORN_ARM_W_TIP),
                           (180, r_long, HORN_ARM_W_HUB, HORN_ARM_W_TIP),
                           (90, r_short, HORN_ARM_W_HUB, HORN_ARM_W_TIP),
                           (270, r_short, HORN_ARM_W_HUB, HORN_ARM_W_TIP)]:
        a0, a1 = w0 / 2 + off, w1 / 2 + off
        tip = r - w1 / 2
        arm = (cq.Workplane("XY").workplane(offset=z0)
               .polyline([(0, -a0), (tip, -a1), (tip, a1), (0, a0)]).close()
               .extrude(depth))
        arm = arm.union(cq.Workplane("XY").workplane(offset=z0)
                        .center(tip, 0).circle(a1).extrude(depth))
        shapes = shapes.union(arm.rotate((0, 0, 0), (0, 0, 1), ang))
    return shapes


def wheel():
    r_rim = RIM_D / 2
    rim = (cq.Workplane("XY").workplane(offset=WHEEL_IN)
           .circle(r_rim).circle(r_rim - RIM_WALL).extrude(WHEEL_W))
    disc = (cq.Workplane("XY").workplane(offset=DISC_IN)
            .circle(r_rim - 0.1).extrude(DISC_T))
    skirt = (cq.Workplane("XY").workplane(offset=SKIRT_BOTTOM)
             .circle(SKIRT_D / 2).circle(BORE_D / 2)
             .extrude(DISC_IN - SKIRT_BOTTOM))
    w = rim.union(disc).union(skirt)
    # chevron lugs
    half = WHEEL_W / 2
    zc = (WHEEL_IN + DISC_OUT) / 2
    lug_len = half / math.cos(math.radians(LUG_ANGLE))
    embed = 1.5
    for i in range(N_LUGS):
        a = 360 / N_LUGS * i
        for side in (1, -1):
            # bar along Z, centred at half-width, tilted about radial (X) axis
            # oversize radially, trimmed to r_rim+LUG_H below -> uniform height
            rad = LUG_H + embed + 1.5
            bar = (cq.Workplane("XY")
                   .box(rad, 3.0, lug_len + 3)
                   .translate((r_rim - embed + rad / 2, 0, 0))
                   .rotate((0, 0, 0), (1, 0, 0), side * LUG_ANGLE)
                   .translate((0, 0, zc + side * half / 2))
                   .rotate((0, 0, 0), (0, 0, 1), a))
            w = w.union(bar)
    # trim lugs to wheel width
    w = w.intersect(cq.Workplane("XY").workplane(offset=WHEEL_IN)
                    .circle(r_rim + LUG_H).extrude(WHEEL_W))
    # horn pocket in inner face of disc + centre hole for horn screw
    w = w.cut(horn_pocket(DISC_IN - 0.01, HORN_T))
    # through hole for the raised horn hub + shaft screw access
    w = w.cut(cq.Workplane("XY").circle(HUB_HOLE_D / 2).extrude(50))
    # horn screws: M2 from the servo side through the horn, screw into the disc
    for x, y in [(13.5, 0), (-13.5, 0), (0, 7.5), (0, -7.5)]:
        w = w.cut(cq.Workplane("XY").workplane(offset=DISC_IN - 1)
                  .center(x, y).circle(WHEEL_TAP / 2).extrude(DISC_T + 2))
    return w


if __name__ == "__main__":
    import sys
    out = sys.argv[1]
    parts = {"pod": pod(), "pod_cap": cap(), "wheel": wheel()}
    for name, p in parts.items():
        cq.exporters.export(p, f"{out}/{name}.step")
        cq.exporters.export(p, f"{out}/{name}.stl", tolerance=0.02, angularTolerance=0.1)
        bb = p.val().BoundingBox()
        print(name, round(bb.xlen, 1), round(bb.ylen, 1), round(bb.zlen, 1),
              "vol", round(p.val().Volume() / 1000, 1), "cm3")
