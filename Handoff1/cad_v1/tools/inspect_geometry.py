from pathlib import Path
import FreeCAD as A,Part,json
R=Path(__file__).resolve().parents[1]/'references'
paths=[R/'4866_models/25d-metal-gearmotor-75-99-encoder.step',R/'pololu-25d-mm-metal-gearmotor-bracket.step',R/'pololu-universal-aluminum-mounting-hub-for-4mm-shaft-m3-holes.step',R/'1425_models/pololu-wheel-70x8mm-black.step',R/'pololu-ball-caster-with-0-500in-ball.step',R/'vl53l0x-vl53l1x-vl53l3cx-vl53l4cd-carrier-model.step',R/'4201_models/qtr-hd-01x.step']
for p in paths:
 s=Part.read(str(p));b=s.BoundBox
 print('\nMODEL',p.name,'BB',[round(v,3) for v in [b.XMin,b.XMax,b.YMin,b.YMax,b.ZMin,b.ZMax]],'SOLIDS',len(s.Solids),flush=True)
 cs=set()
 for f in s.Faces:
  surf=f.Surface
  if isinstance(surf,Part.Cylinder):
   c=surf.Center;a=surf.Axis
   if surf.Radius>=1:cs.add(tuple(round(v,3) for v in [surf.Radius,c.x,c.y,c.z,a.x,a.y,a.z]))
 print('CYLINDERS',sorted(cs)[:60],flush=True)
