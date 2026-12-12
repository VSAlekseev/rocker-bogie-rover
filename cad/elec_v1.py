"""Electronics v1 layout: ESP32 plugged into female headers on a 30x70 perfboard held by two rails,
LM2596 on its plate, BMS 48x20 in a new tray. Uses body.py for frame/helpers."""
import math
import cadquery as cq
import body as b

box, ycyl = b.box, b.ycyl
TOP = b.DECK_Y[1]                     # deck top 85

# ---------- BMS 48 x 20 ----------
BMS_L, BMS_W = 48.0, 20.0
BMS_POS = (145.0, -18.0)              # tray centre; screws land on grid (125,-20), (165,-20)
TRAY_T, TRAY_LIP, TRAY_WALL = 5.0, 2.0, 1.5


def bms_tray():
    iL, iW = BMS_L + 0.6, BMS_W + 0.6
    p = b.plate_with_grid_screws(iL + 2 * TRAY_WALL, iW + 2 * TRAY_WALL, TRAY_T, [(-20, -2), (20, -2)])
    p = p.union(box(-iL / 2 - TRAY_WALL, iL / 2 + TRAY_WALL, TRAY_T - 0.01, TRAY_T + TRAY_LIP,
                    -iW / 2 - TRAY_WALL, iW / 2 + TRAY_WALL)
                .cut(box(-iL / 2, iL / 2, TRAY_T - 0.1, TRAY_T + TRAY_LIP + 0.1, -iW / 2, iW / 2)))
    return p


# ---------- perfboard 30 x 70 + rails ----------
PB_X0, PB_L, PB_W, PB_T = 49.0, 70.0, 30.0, 1.6
PB_Y = TOP + 3.0                       # perfboard underside 88
P = 2.54
RAIL_X = (47.0, 118.0)
RAIL_SCREWS_X = (60.0, 100.0)


def rail(sign=1):
    """rail along X gripping the perfboard edge at z = sign*15. Base 3, groove 1.0 x 2.4, lip 1.2."""
    e = PB_W / 2                        # board edge
    zin, zgr, zout = e - 0.8, e + 0.2, e + 8.0
    y0, yb, ys, yl = TOP, PB_Y, PB_Y + PB_T + 0.8, PB_Y + PB_T + 0.8 + 1.2
    x0, x1 = RAIL_X
    zz = lambda a, c: tuple(sorted((sign * a, sign * c)))
    r = box(x0, x1, y0, yb, *zz(zin, zout))
    r = r.union(box(x0, x1, yb - 0.01, ys, *zz(zgr, zout)))
    r = r.union(box(x0, x1, ys - 0.01, yl, *zz(zin, zout)))
    r = r.union(box(x0, PB_X0, y0, yl, *zz(e - 2.0, zout)))           # front stop
    for x in RAIL_SCREWS_X:
        r = r.cut(ycyl(x, sign * 20.0, b.CLR["M2"] / 2, y0 - 1, yl + 1))
        r = r.cut(ycyl(x, sign * 20.0, b.HEAD["M2"][0] / 2, yl - b.HEAD["M2"][1], yl + 1))
    return r


# perfboard hole grid (u along X from board front, v along Z)
def hole(k, j):
    """column k = 0..26 (u), row j = -5..5 (v)"""
    return PB_X0 + 1.27 + P * k, j * P


ESP_FIRST = 0                          # ESP pin 1 in column 0
ESP_ROWS = (5, -5)                     # left row (3V3..5V) at v=+12.7, right row (TX0..GND) at v=-12.7
SERVO_COLS = (25, 26)                  # two rows of servo headers at the free end
LEFT = ['3V3', 'EN', '4', '5', '6', '7', '15', '16', '17', '18', '8', '3', '46', '9', '10', '11', '12', '13', '14', '5V']
RIGHT = ['TX0', 'RX0', '1', '2', '42', '41', '40', '39', '38', '37', '36', '35', '0', '45', '48', '47', '21', '20', '19', 'GND']
ESP_PCB_FRONT = hole(ESP_FIRST, 0)[0] - 1.9
ESP_Y0 = PB_Y + PB_T + 8.5 + 2.5       # ESP PCB underside 100.6
