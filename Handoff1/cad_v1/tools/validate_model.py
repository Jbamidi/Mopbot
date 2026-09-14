from pathlib import Path
import json, itertools, time
import FreeCAD as A, Part
R=Path(__file__).resolve().parents[1]; O=R/'output'
D=A.openDocument(str(O/'Mopping_Robot_V1.FCStd'))
M=json.loads((O/'manifest.json').read_text())
M=[m for m in M if m['visible'] and m['group'] not in ['Hardware','Routing']]
collisions=[]; tested=0
for a,b in itertools.combinations(M,2):
 ba,bb=a['bbox'],b['bbox']
 if any(min(ba[k+3],bb[k+3])-max(ba[k],bb[k])<.01 for k in range(3)):continue
 s,t=D.getObject(a['name']).Shape,D.getObject(b['name']).Shape
 try:
  v=s.common(t).Volume;tested+=1
  if v>.05:
   row={'a':a['name'],'b':b['name'],'overlap_mm3':round(v,3)};collisions.append(row);print(row,flush=True)
 except Exception as e:collisions.append({'a':a['name'],'b':b['name'],'error':str(e)})
res={'tested_bbox_overlaps':tested,'positive_intersections':collisions,'printed_part_checks':[{'name':m['name'],'valid':m['valid'],'solid_count':m['solids'],'mesh_closed':m.get('mesh_closed'),'mesh_components':m.get('mesh_components'),'fits_mk4':m.get('fits_mk4')} for m in M if m['group']=='Printed_parts']}
(O/'validation'/'geometry_checks.json').write_text(json.dumps(res,indent=2))
print('COMPLETE',tested,len(collisions),flush=True)
hardware=[]
for a in [m for m in json.loads((O/'manifest.json').read_text()) if m['name'].startswith('Fastener')]:
 for b in [m for m in M if m['group']=='Printed_parts']:
  ba,bb=a['bbox'],b['bbox']
  if any(min(ba[k+3],bb[k+3])-max(ba[k],bb[k])<.01 for k in range(3)):continue
  v=D.getObject(a['name']).Shape.common(D.getObject(b['name']).Shape).Volume
  if v>.05:hardware.append({'a':a['name'],'b':b['name'],'overlap_mm3':round(v,3)})
res['fastener_to_print_intersections']=hardware
travel=[]
for a in [m for m in M if m['name'].startswith('P21')]:
 for delta in [1.5,3.0]:
  s=D.getObject(a['name']).Shape.copy();s.translate(A.Vector(0,delta,0));ba=s.BoundBox
  for b in M:
   if b['name'].startswith(('P21','Bumper_switch')):continue
   t=D.getObject(b['name']).Shape;bb=t.BoundBox
   if not ba.intersect(bb):continue
   v=s.common(t).Volume
   if v>.05:travel.append({'bumper':a['name'],'travel_mm':delta,'part':b['name'],'overlap_mm3':round(v,3)})
res['bumper_travel_intersections']=travel
(O/'validation'/'geometry_checks.json').write_text(json.dumps(res,indent=2))
print('HARDWARE',hardware,'TRAVEL',travel,flush=True)
