import sys; sys.path.insert(0,'.')
import cadquery as cq, body as b
out=sys.argv[1]
def up(p): return p.rotate((0,0,0),(1,0,0),90)          # model Y-up -> print Z-up
def on_bed(p, rx=0, ry=0):
    if rx: p=p.rotate((0,0,0),(1,0,0),rx)
    if ry: p=p.rotate((0,0,0),(0,1,0),ry)
    bb=p.val().BoundingBox()
    return p.translate((-(bb.xmin+bb.xmax)/2,-(bb.ymin+bb.ymax)/2,-bb.zmin))
x,y=b.STOPS[0]
parts={
 'body_tub_x1':on_bed(up(b.tub())),
 'lid_x1':on_bed(up(b.lid())),
 'deck_x1':on_bed(up(b.deck())),
 'front_panel_camera_x1':on_bed(b.front_panel(),ry=-90),
 'rear_panel_x1':on_bed(b.rear_panel(),ry=-90),
 'diff_bar_x1':on_bed(up(b.diff_bar())),
 'pivot_bushing_M4_x1':on_bed(up(b.pivot_bushing()),rx=180),
 'diff_link_x2':on_bed(up(b.link())),
 'bushing_lever_4.6_x2':on_bed(b.bushing(b.BUSH_LEVER_L)),
 'bushing_bar_7.3_x2':on_bed(b.bushing(b.BUSH_BAR_L)),
 'pin_P1_x2':on_bed(b.pin_p1(),rx=180),
 'spacer_P1_x2':on_bed(b.spacer_p1()),
 'stop_sleeve_x4':on_bed(b.sleeve(x,y)),
 'lm2596_plate_x1':on_bed(up(b.lm2596_plate())),
 'bms_tray_x1':on_bed(up(b.bms_tray())),
 'standoff_3mm_x4':on_bed(up(b.standoff(3))),
 'standoff_10mm_x4':on_bed(up(b.standoff(10))),
}
for n,p in parts.items():
    cq.exporters.export(p,f'{out}/{n}.stl',tolerance=0.02,angularTolerance=0.1)
    cq.exporters.export(p,f'{out}/step_{n}.step')
    bb=p.val().BoundingBox(); print(n,round(bb.xlen,1),round(bb.ylen,1),round(bb.zlen,1))
