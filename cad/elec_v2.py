"""Electronics v1.1 layout: ESP32-S3-CAM separate (wires soldered, no headers) + 30x70 perfboard
side by side on ONE printed frame at the front of the deck. Rear deck unchanged: LM2596 plate (145,10),
BMS tray 48x20 (145,-18).
Frame: front bridge with hooks, rear bridge with screw clips, two ties screwed into the deck grid
(60,+-10), (100,+-10) with M2x6. Boards rest only on their ends -> soldered wires under ESP are free.
"""
import cadquery as cq
import body as b

box, ycyl = b.box, b.ycyl
TOP = b.DECK_Y[1]                       # 85

# boards
ESP_L, ESP_W = 67.6, 28.1
PB_L, PB_W = 70.0, 30.0
PCB_T = 1.6
PLAY = 0.4

X_FW0, X_FW1 = 41.5, 43.0               # front walls (cantilever 2.5 mm before deck edge 44)
DIV = (0.4, 1.6)                        # centre rib between pockets (Z)
ESP_Z = (DIV[1], DIV[1] + ESP_W + PLAY)          # 1.6 .. 30.1
PB_Z = (DIV[0] - PB_W - PLAY, DIV[0])            # -30.0 .. 0.4
ESP_X = (X_FW1, X_FW1 + ESP_L + PLAY)            # 43 .. 111
PB_X = (X_FW1, X_FW1 + PB_L + PLAY)              # 43 .. 113.4
ESP_LEDGE, PB_LEDGE = TOP + 9.0, TOP + 5.0       # 94 (wire room under ESP), 90
REAR_WALL = 5.0
FRONT_BR = 49.0                          # front bridge rear face
REAR_LEN = 6.0                           # ledge length under rear board ends
OUT_W = 1.5                              # outer walls (front bridge only; pillars guide at the rear)
GAP_TOP = 0.2                            # board top -> hook / clip underside
HOOK_OV, HOOK_T, HOOK_W = 0.8, 1.2, 6.0
TIE_Z, TIE_W, TIE_T = 10.0, 7.0, 5.0
SCREWS = [(60.0, 10.0), (60.0, -10.0), (100.0, 10.0), (100.0, -10.0)]
CLIP = (6.6, 7.0, 2.0)                   # length X, width Z, thickness
CLIP_OVER = 1.2


def e_frame():
    ey, py = ESP_LEDGE, PB_LEDGE
    et, pt = ey + PCB_T + GAP_TOP, py + PCB_T + GAP_TOP     # hook / clip underside
    zo0, zo1 = PB_Z[0] - OUT_W, ESP_Z[1] + OUT_W
    # front bridge
    f = box(X_FW0, FRONT_BR, TOP, ey, DIV[0], ESP_Z[1])                    # under ESP
    f = f.union(box(X_FW0, FRONT_BR, TOP, py, *PB_Z))                      # under perf
    f = f.union(box(X_FW0, FRONT_BR, TOP, et + HOOK_T, ESP_Z[1], zo1))     # ESP outer wall
    f = f.union(box(X_FW0, FRONT_BR, TOP, pt + HOOK_T, zo0, PB_Z[0]))      # perf outer wall
    f = f.union(box(X_FW0, FRONT_BR, TOP, et + HOOK_T, *DIV))              # centre rib
    f = f.union(box(X_FW0, X_FW1, TOP, et + HOOK_T, ESP_Z[0], ESP_Z[1]))   # ESP front wall
    f = f.union(box(X_FW0, X_FW1, TOP, pt + HOOK_T, PB_Z[0], PB_Z[1]))     # perf front wall
    # front hooks at the corners
    for z0 in (ESP_Z[0], ESP_Z[1] - HOOK_W):
        f = f.union(box(X_FW0, X_FW1 + HOOK_OV, et, et + HOOK_T, z0, z0 + HOOK_W))
    for z0 in (PB_Z[0], PB_Z[1] - HOOK_W):
        f = f.union(box(X_FW0, X_FW1 + HOOK_OV, pt, pt + HOOK_T, z0, z0 + HOOK_W))
    # rear bridge (no outer walls: tub pillars at |Z| 31 guide the boards)
    r = box(ESP_X[1] - REAR_LEN, ESP_X[1] + REAR_WALL, TOP, ey, DIV[0], ESP_Z[1] + 0.3)
    r = r.union(box(ESP_X[1], ESP_X[1] + REAR_WALL, TOP, et, ESP_Z[0], ESP_Z[1] + 0.3))
    r = r.union(box(PB_X[1] - REAR_LEN, PB_X[1] + REAR_WALL, TOP, py, PB_Z[0] - 0.3, PB_Z[1]))
    r = r.union(box(PB_X[1], PB_X[1] + REAR_WALL, TOP, pt, PB_Z[0] - 0.3, PB_Z[1]))
    r = r.union(box(ESP_X[1] - REAR_LEN, ESP_X[1] + REAR_WALL, TOP, et, *DIV))
    # ties
    t = box(FRONT_BR - 0.5, PB_X[1] - REAR_LEN + 0.5, TOP, TOP + TIE_T, TIE_Z - TIE_W / 2, TIE_Z + TIE_W / 2)
    t = t.union(box(FRONT_BR - 0.5, PB_X[1] - REAR_LEN + 0.5, TOP, TOP + TIE_T, -TIE_Z - TIE_W / 2, -TIE_Z + TIE_W / 2))
    p = f.union(r).union(t)
    for x, z in SCREWS:
        p = p.cut(ycyl(x, z, b.CLR["M2"] / 2, TOP - 1, TOP + TIE_T + 1))
        p = p.cut(ycyl(x, z, b.HEAD["M2"][0] / 2, TOP + TIE_T - b.HEAD["M2"][1], TOP + TIE_T + 1))
    # clip screw holes (M2 screw-in) in the rear walls
    for x, z, top in CLIP_SCREWS(et, pt):
        p = p.cut(ycyl(x, z, b.TAP["M2"] / 2, TOP + 0.8, top + 1))
    return p


def CLIP_SCREWS(et, pt):
    return [(ESP_X[1] + REAR_WALL / 2, ESP_Z[1] - 5.0, et),
            (PB_X[1] + REAR_WALL / 2, PB_Z[0] + 6.0, pt)]


def clip():
    """small plate, hole 4.1 from the board-side edge, overlaps the board end by 1.2."""
    L, W, T = CLIP
    c = box(0, L, 0, T, -W / 2, W / 2)
    hx = 3.9                            # board end -> clip edge overlap ~1.0
    c = c.cut(ycyl(hx, 0, b.CLR["M2"] / 2, -1, T + 1))
    return c, hx


def placed_clips():
    et = ESP_LEDGE + PCB_T + GAP_TOP
    pt = PB_LEDGE + PCB_T + GAP_TOP
    c, hx = clip()
    out = []
    for x, z, top in CLIP_SCREWS(et, pt):
        out.append(c.translate((x - hx, top, z)))
    return out


if __name__ == "__main__":
    import sys
    out = sys.argv[1]
    fr = e_frame()
    c, _ = clip()
    for name, part in (("e_frame_x1", fr.translate((0, -TOP, 0)).rotate((0, 0, 0), (1, 0, 0), 90)),
                       ("e_clip_x2", c.rotate((0, 0, 0), (1, 0, 0), 90))):
        cq.exporters.export(part, f"{out}/{name}.step")
        cq.exporters.export(part, f"{out}/{name}.stl", tolerance=0.02, angularTolerance=0.1)
        bb = part.val().BoundingBox()
        print(name, round(bb.xlen, 1), round(bb.ylen, 1), round(bb.zlen, 1), round(bb.zmin, 2), "vol", round(part.val().Volume() / 1000, 1))
