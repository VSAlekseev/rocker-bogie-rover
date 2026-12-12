"""Rocker-Bogie rover — suspension (left side; right side = mirror).
Frame: X = along rover (0 = front wheel axis), Y = height above ground,
Z = lateral, outward positive (left side). Track ~189.

Lateral planes:
  inner plane (rocker hub)      Z 50.2 .. 60.2
  outer plane (bogie, front arm) Z 60.2/60.7 .. 73.7
  pod cap discs                  Z 70.7 .. 73.7  (pod side face = 73.7)
"""
import math
import cadquery as cq
import pod_wheel as pw

# ---- side-view geometry ----
W1, W2, W3 = (0.0, 35.0), (105.0, 35.0), (210.0, 35.0)
P1, P2 = (105.0, 95.0), (157.5, 65.0)
LEVER_TOP = (105.0, 120.0)        # differential lever ball stud
BOGIE_LIMIT = 30.0                # deg each way

# ---- lateral ----
Z_HUB0, Z_HUB1 = 50.2, 60.2
Z_ARM0 = 60.2                     # front arm touches hub
Z_BOG0 = 60.7                     # 0.5 running gap to hub
Z_OUT = 73.7                      # pod-side face of arms
CAP_T = pw.CAP_T
POD_Z0 = Z_OUT - pw.POD_BOTTOM          # pod origin lateral (93.4)

BEAM_W = 14.0
DISC_R = pw.POD_D / 2

# ---- fasteners / fits (user rules) ----
M3_TAP, M3_CLR = 3.2 - 0.1, 3.8   # v4: tap -0.1
PIN_D, PIN_SH_D = 12.0, 14.0
PIN_PRESS = PIN_D - 0.1 + pw.SHRINK          # 12.3
PIN_RUN = PIN_SH_D + pw.SHRINK + 0.3         # 14.7 (bogie on shoulder)
P1_RUN = PIN_D + pw.SHRINK + 0.3             # 12.7 (rocker on body pin)
HUB_FLOOR = 5.0                     # v4: room for 3 mm head recess
BOSS_R = pw.HEAD_D / 2 + 2.2       # boss around recessed heads on discs


def ang(a, b):
    return math.atan2(b[1] - a[1], b[0] - a[0])


def along(p, a, s):
    return (p[0] + s * math.cos(a), p[1] + s * math.sin(a))


def slab2d(wp_fn, z0, z1):
    return wp_fn(cq.Workplane("XY").workplane(offset=z0)).extrude(z1 - z0)


def cyl(c, r, z0, z1):
    return slab2d(lambda w: w.center(*c).circle(r), z0, z1)


def bar(p1, p2, w, z0, z1, round_ends=True):
    L = math.dist(p1, p2)
    a = math.degrees(ang(p1, p2))
    b = (cq.Workplane("XY").box(L, w, z1 - z0)
         .translate((L / 2, 0, (z0 + z1) / 2))
         .rotate((0, 0, 0), (0, 0, 1), a).translate((p1[0], p1[1], 0)))
    if round_ends:
        b = b.union(cyl(p1, w / 2, z0, z1)).union(cyl(p2, w / 2, z0, z1))
    return b


def sector(c, r0, r1, a0, a1, z0, z1, n=24):
    pts = [(c[0] + r1 * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
            c[1] + r1 * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
    pts += [(c[0] + r0 * math.cos(math.radians(a1 - (a1 - a0) * i / n)),
             c[1] + r0 * math.sin(math.radians(a1 - (a1 - a0) * i / n))) for i in range(n + 1)]
    if r0 == 0:
        pts = pts[:n + 1] + [c]
    return slab2d(lambda w: w.polyline(pts).close(), z0, z1)


def local_to_world(c, a, lx, ly):
    return (c[0] + lx * math.cos(a) - ly * math.sin(a),
            c[1] + lx * math.sin(a) + ly * math.cos(a))


def cap_disc(c, a):
    """Pod cap disc (replaces separate pod_cap): local +X of pod points along a."""
    z0, z1 = Z_OUT - CAP_T, Z_OUT
    d = cyl(c, DISC_R, z0, z1)
    for lx, ly in pw.CAP_SCREWS:   # bosses on the back so heads sink 3 mm
        d = d.union(cyl(local_to_world(c, a, lx, ly), BOSS_R, z0 - pw.HEAD_H, z0 + 0.01))
    return d


def cap_cuts(part, c, a):
    z0, z1 = Z_OUT - CAP_T, Z_OUT
    for lx, ly in pw.CAP_SCREWS:
        p = local_to_world(c, a, lx, ly)
        part = part.cut(cyl(p, pw.M2_CLR / 2, z0 - 20, z1 + 1))
        part = part.cut(cyl(p, pw.HEAD_D / 2, z0 - 20, z0))
    near = pw.BODY_CX - (pw.BODY_L + pw.FIT + pw.SHRINK) / 2
    x0, x1 = near - 4.5, near + 1
    hole = (cq.Workplane("XY").box(x1 - x0, pw.CABLE_W, 40)
            .translate(((x0 + x1) / 2, 0, z1))
            .rotate((0, 0, 0), (0, 0, 1), math.degrees(a)).translate((c[0], c[1], 0)))
    return part.cut(hole)


# ---------------- parts ----------------
A_FRONT = ang(W1, P1)
FA_END = 60.0                              # front arm length along beam from W1
FA_BOLTS = (40.0, 54.0)
HUB_FRONT = 30.0                           # hub front extension starts here (from W1)


def front_arm():
    a = A_FRONT
    p = cap_disc(W1, a).union(bar(along(W1, a, -4), along(W1, a, FA_END), BEAM_W, Z_ARM0, Z_OUT))
    p = cap_cuts(p, W1, a)
    for s in FA_BOLTS:
        p = p.cut(cyl(along(W1, a, s), M3_CLR / 2, Z_ARM0 - 1, Z_OUT + 1))
        p = p.cut(cyl(along(W1, a, s), pw.HEAD_D / 2, Z_OUT - pw.HEAD_H, Z_OUT + 1))
    return p


def hub():
    a = A_FRONT
    z0, z1 = Z_HUB0, Z_HUB1
    h = bar(along(W1, a, HUB_FRONT), P1, BEAM_W, z0, z1)
    h = h.union(cyl(P1, 14, z0, z1))
    h = h.union(bar(P1, P2, BEAM_W, z0, z1))
    h = h.union(cyl(P2, 12, z0, z1))
    h = h.union(bar(P1, LEVER_TOP, 12, z0, z1))
    # bogie stop: plate sector + lug into outer plane
    lim = BOGIE_LIMIT
    a_w3 = math.degrees(ang(P2, W3))       # -29.7
    a_w2 = math.degrees(ang(P2, W2)) % 360  # 209.7
    s0 = a_w3 + lim + 30.0                  # contact at r=14 for 14 mm wide arm
    s1 = a_w2 - lim - 30.0
    h = h.union(sector(P2, 0, 22, s0, s1, z0, z1))
    h = h.union(sector(P2, 14, 22, s0, s1, z1 - 0.01, Z_OUT - 3.5))
    # holes
    h = h.cut(cyl(P1, P1_RUN / 2, z0 - 1, z1 + 1))
    h = h.cut(cyl(P2, PIN_PRESS / 2, z0 + HUB_FLOOR, z1 + 1))
    h = h.cut(cyl(P2, M3_CLR / 2, z0 - 1, z1))
    h = h.cut(cyl(P2, pw.HEAD_D / 2, z0 - 1, z0 + pw.HEAD_H))
    h = h.cut(cyl(LEVER_TOP, M3_TAP / 2, z0 - 1, z1 + 1))
    for s in FA_BOLTS:
        h = h.cut(cyl(along(W1, a, s), M3_TAP / 2, z0 - 1, z1 + 1))
    return h


def bogie():
    z0 = Z_BOG0
    b = cyl(P2, 12, z0, Z_OUT)
    for w in (W2, W3):
        a = ang(w, P2)
        b = b.union(cap_disc(w, a)).union(bar(along(w, a, -4), P2, BEAM_W, z0, Z_OUT))
    for w in (W2, W3):
        b = cap_cuts(b, w, ang(w, P2))
    b = b.cut(cyl(P2, PIN_RUN / 2, z0 - 1, Z_OUT + 1))
    return b


def pin():
    """P2 pin: Ø12 into hub (press), Ø14 shoulder for bogie, Ø20 flange."""
    z_a = Z_HUB0 + HUB_FLOOR + 0.3      # gap so the shoulder clamps the hub
    z_b = Z_HUB1
    z_c = Z_OUT + 0.3
    p = cyl(P2, PIN_D / 2, z_a, z_b).union(cyl(P2, PIN_SH_D / 2, z_b, z_c))
    p = p.union(cyl(P2, 10, z_c, z_c + 2))
    p = p.cut(cyl(P2, M3_TAP / 2, z_a - 1, z_a + 10))
    return p


# ---------------- assembly helpers ----------------
def place_pod(part, c, a):
    return (part.rotate((0, 0, 0), (0, 0, 1), math.degrees(a))
            .translate((c[0], c[1], POD_Z0)))


def rot_about(part, c, deg):
    return part.rotate((c[0], c[1], 0), (c[0], c[1], 1), deg)


def left_side(bogie_deg=0.0):
    pod, wheel = pw.pod(), pw.wheel()
    parts = {"front_arm": front_arm(), "hub": hub(), "pin": pin()}
    parts["pod1"] = place_pod(pod, W1, A_FRONT)
    parts["wheel1"] = place_pod(wheel, W1, A_FRONT)
    b = bogie()
    for i, w in ((2, W2), (3, W3)):
        a = ang(w, P2)
        parts[f"pod{i}"] = rot_about(place_pod(pod, w, a), P2, bogie_deg)
        parts[f"wheel{i}"] = rot_about(place_pod(wheel, w, a), P2, bogie_deg)
    parts["bogie"] = rot_about(b, P2, bogie_deg)
    return parts
