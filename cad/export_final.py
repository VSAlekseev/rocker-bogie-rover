"""Regenerate the final print set (06_final_print) from the CadQuery model.

Usage (from the cad/ folder):  python export_final.py ../06_final_print

Writes 1_changed/ and the body / differential / electronics parts of 2_unchanged/.
The suspension parts in 2_unchanged/ (pod, front_arm, bogie, rocker_hub_L/R, pin_P2)
come from suspension.py / pod_wheel.py and are kept as exported for the prototype.
"""
import os, sys
import cadquery as cq
import body_final as b
sys.modules['body'] = b            # elec_v1 imports "body": make it use the final model
import elec_v1 as e1, pod_wheel as pw

out = sys.argv[1] if len(sys.argv) > 1 else '../06_final_print'
CH, UN = f'{out}/1_changed', f'{out}/2_unchanged'
for d in (CH, UN):
    os.makedirs(d, exist_ok=True)

up = lambda p: p.rotate((0, 0, 0), (1, 0, 0), 90)            # model Y-up -> print Z-up


def on_bed(p, rx=0, ry=0):
    if rx: p = p.rotate((0, 0, 0), (1, 0, 0), rx)
    if ry: p = p.rotate((0, 0, 0), (0, 1, 0), ry)
    bb = p.val().BoundingBox()
    return p.translate((-(bb.xmin + bb.xmax) / 2, -(bb.ymin + bb.ymax) / 2, -bb.zmin))


x, y = b.STOPS[0]
wheel = pw.wheel()
changed = {
    'body_tub_x1': on_bed(up(b.tub())),
    'front_panel_lens10_x1': on_bed(b.front_panel(), ry=-90),
    'rear_panel_switch8_x1': on_bed(b.rear_panel(), ry=-90),
    'wheel_L_x3': on_bed(wheel, rx=180),
    'wheel_R_x3': on_bed(wheel.mirror('XZ'), rx=180),
    'bms_tray_48x20_x1': on_bed(up(e1.bms_tray())),
    'charger_clamp_x1': on_bed(up(b.chg_clamp()), rx=180),
    'board_clip_h10_x6': on_bed(up(b.board_clip(10.0))),
}
unchanged = {
    'lid_x1': on_bed(up(b.lid())),
    'deck_x1': on_bed(up(b.deck())),
    'diff_bar_x1': on_bed(up(b.diff_bar())),
    'pivot_bushing_M4_x1': on_bed(up(b.pivot_bushing()), rx=180),
    'diff_link_x2': on_bed(up(b.link())),
    'bushing_lever_4.6_x2': on_bed(b.bushing(b.BUSH_LEVER_L)),
    'bushing_bar_7.3_x2': on_bed(b.bushing(b.BUSH_BAR_L)),
    'pin_P1_x2': on_bed(b.pin_p1(), rx=180),
    'spacer_P1_x2': on_bed(b.spacer_p1()),
    'stop_sleeve_x4': on_bed(b.sleeve(x, y)),
    'lm2596_plate_x1': on_bed(up(b.lm2596_plate())),
}
for d, parts in ((CH, changed), (UN, unchanged)):
    for n, p in parts.items():
        cq.exporters.export(p, f'{d}/{n}.stl', tolerance=0.02, angularTolerance=0.1)
        print(os.path.basename(d), n)
