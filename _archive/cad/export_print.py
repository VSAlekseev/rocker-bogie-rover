import sys; sys.path.insert(0,'.')
import cadquery as cq, pod_wheel as pw, suspension as s
out=sys.argv[1]
def on_bed(p, flip=False):
    if flip: p=p.rotate((0,0,0),(1,0,0),180)
    bb=p.val().BoundingBox()
    return p.translate((-(bb.xmin+bb.xmax)/2,-(bb.ymin+bb.ymax)/2,-bb.zmin))
hub=s.hub()
parts={
 'pod_x6':on_bed(pw.pod()),
 'wheel_x6':on_bed(pw.wheel(),True),
 'front_arm_x2':on_bed(s.front_arm(),True),
 'bogie_x2':on_bed(s.bogie(),True),
 'rocker_hub_L_x1':on_bed(hub),
 'rocker_hub_R_x1':on_bed(hub.mirror('XY'),True),
 'pin_P2_x2':on_bed(s.pin(),True),
}
for n,p in parts.items():
    cq.exporters.export(p,f'{out}/{n}.stl',tolerance=0.02,angularTolerance=0.1)
    cq.exporters.export(p,f'{out}/{n}.step')
    bb=p.val().BoundingBox(); print(n,round(bb.xlen,1),round(bb.ylen,1),round(bb.zlen,1),round(bb.zmin,2))
asm=cq.Assembly()
for n,p in s.left_side(0).items(): asm.add(p,name=n)
asm.save(f'{out}/assembly_left_side.step')
