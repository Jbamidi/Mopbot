"""Build millimetre B-rep CAD with FreeCAD 1.1's bundled Python.
Edit parameters.json, then run build_model.py. Purchased parts are reference geometry.
Native document contains individually editable solids; the generator is the parametric source.
"""
from pathlib import Path
import json, math, sys, time
import FreeCAD as A, Part, Mesh, MeshPart, Import
V=A.Vector
ROOT=Path(__file__).resolve().parent
P=json.loads((ROOT/'parameters.json').read_text())
REF=ROOT/'references'; OUT=ROOT/'output'
for q in ['stl','step','meshes','validation','renders']: (OUT/q).mkdir(parents=True,exist_ok=True)
DOC=A.newDocument('MoppingRobot_V1')
groups={k:DOC.addObject('App::DocumentObjectGroup',k) for k in ['Printed_parts','Purchased_parts','Electronics','Hardware','Routing']}
items=[]; models={}
COL={'shell':(0.77,0.81,0.84),'frame':(0.22,0.29,0.34),'accent':(0.94,0.38,0.09),'motor':(0.64,0.66,0.69),'metal':(0.77,0.79,0.82),'black':(0.07,0.09,0.11),'pcb':(0.05,0.43,0.35),'blue':(0.10,0.36,0.65),'tank':(0.86,0.89,0.85),'battery':(0.1,0.32,0.65),'tube':(0.55,0.74,0.85)}
R=P['body_radius']; Z=P['base_bottom']; T=P['base_thickness']; YAX=P['axle_y']; ZA=P['axle_z']; FX=P['motor_face_x']

def box(dx,dy,dz,x=0,y=0,z=0):return Part.makeBox(dx,dy,dz,V(x,y,z))
def cyl(r,h,x=0,y=0,z=0,axis=(0,0,1)):return Part.makeCylinder(r,h,V(x,y,z),V(*axis))
def compound(ss):return Part.makeCompound(ss)
def fuse(ss):
 s=ss[0]
 for t in ss[1:]:s=s.fuse(t)
 return s.removeSplitter()
def cut(s,ss):
 if ss:s=s.cut(compound(ss))
 return s.removeSplitter()
def xyhole(x,y,z,h,d=3.4):return cyl(d/2,h,x,y,z)
def slot(x,y,z,length,width,h,along='x'):
 if along=='x':return fuse([box(length-width,width,h,x-(length-width)/2,y-width/2,z),cyl(width/2,h,x-(length-width)/2,y,z),cyl(width/2,h,x+(length-width)/2,y,z)])
 return fuse([box(width,length-width,h,x-width/2,y-(length-width)/2,z),cyl(width/2,h,x,y-(length-width)/2,z),cyl(width/2,h,x,y+(length-width)/2,z)])
def placed(s,rot=A.Rotation(),pos=(0,0,0)):
 s=s.copy();s.Placement=A.Placement(V(*pos),rot).multiply(s.Placement);return s
def bounded(s):
 try:return s.optimalBoundingBox()
 except:return s.BoundBox
def rounded(dx,dy,dz,x,y,z,r=2):
 s=box(dx,dy,dz,x,y,z)
 try:return s.makeFillet(r,[e for e in s.Edges if abs(e.Vertexes[-1].Point.z-e.Vertexes[0].Point.z)>dz-.01])
 except:return s
def add(name,s,group='Printed_parts',color='shell',note='',source='',orient=None,mass=None,visible=True):
 assert not s.isNull(),name
 o=DOC.addObject('Part::Feature',name);o.Label=name.replace('_',' ');o.Shape=s
 for prop,val in [('DesignNote',note),('Source',source),('Category',group)]:o.addProperty('App::PropertyString',prop,'Documentation');setattr(o,prop,val)
 rgb=COL.get(color,color);o.addProperty('App::PropertyColor','DisplayColor','Documentation');o.DisplayColor=rgb
 groups[group].addObject(o)
 b=bounded(s)
 rec={'name':name,'group':group,'color':rgb,'note':note,'source':source,'bbox':[b.XMin,b.YMin,b.ZMin,b.XMax,b.YMax,b.ZMax],'valid':s.isValid(),'solids':len(s.Solids),'volume_mm3':s.Volume,'mass_est_g':mass,'visible':visible,'object':o,'shape':s,'orient':orient}
 items.append(rec);print('ADDED',name,flush=True);return s
def vendor(file):
 if file not in models:models[file]=Part.read(str(REF/file))
 return models[file]

# Base, with exact imported bracket slot positions and a bolted seam.
posts=[(-75,-55),(75,-55),(-77,58),(77,58)]
base=cyl(R,T,0,0,Z)
base=cut(base,[box(60,78,10,86,YAX-39,Z-2),box(60,78,10,-146,YAX-39,Z-2)])
mount_holes=[]
for side in [-1,1]:
 for xx in [47.075,66.125]:
  for yy in [-10.85,10.85]:mount_holes.append((side*xx,YAX+yy))
tof_feet=[]
for a in [-35,0,35]:
 th=math.radians(a)
 for xx in [-5,5]:tof_feet.append((math.sin(th)*92+math.cos(th)*xx,-math.cos(th)*92+math.sin(th)*xx))
cliff_feet=[(-81,-66),(81,-66)]
battery_posts=[(-30,-78),(30,-78),(-42,-10),(42,-10)]
bumper_station_holes=[(side*40+xx,-32) for side in [-1,1] for xx in [-9,9]]
baseholes=mount_holes+posts+[(x,y) for x in [-25,25] for y in [-8,8]]+battery_posts+[(x,y) for x in [-24,-6] for y in [40,86]]+[(x,69) for x in [-45,45]]+[(x,38) for x in [-67,67]]+tof_feet+cliff_feet+bumper_station_holes
base=cut(base,[xyhole(x,y,Z-1,T+2) for x,y in baseholes]+[xyhole(x,-78,Z-1,T+2,2.5) for x in [-7.366,7.366]])
base=base.cut(xyhole(55,53,Z-1,T+2,6))
base=cut(base,[box(12,3.5,T+2,-24,y,Z-1) for y in [45,76]])
for side in [-1,1]:
 # Openings let cliff boards move vertically and expose their optical faces.
 base=base.cut(box(14,30,10,side*72-7,-81,Z-2))
 # Bumper slider anchors, located clear of ToF and caster.
 for y in [-83,-67]:base=base.cut(xyhole(side*40,y,Z-1,T+2))
gap=P['seam_gap']
add('P01_Base_front',base.common(box(300,150-gap/2,10,-150,-150,Z-1)),note='Flat bottom on bed. M3 through bolts and seam plates. Exact bracket slot positions.')
add('P02_Base_rear',base.common(box(300,150-gap/2,10,-150,gap/2,Z-1)),note='Flat bottom on bed. Wheel cutouts include tyre sweep.')
for side in [-1,1]:
 s=rounded(22,28,4,side*25-11,-14,Z-4)
 s=cut(s,[xyhole(side*25,y,Z-5,6) for y in [-8,8]])
 add('P03_Seam_plate_'+str(side).replace('-','L'),s,color='frame',note='Two M3 x 12 through bolts per plate.')

# Exact purchased drivetrain. Local motor +Z is the outward output shaft.
motor=vendor('4866_models/25d-metal-gearmotor-75-99-encoder.step')
bracket=vendor('pololu-25d-mm-metal-gearmotor-bracket.step')
hub=vendor('pololu-universal-aluminum-mounting-hub-for-4mm-shaft-m3-holes.step')
wheel=vendor('1425_models/pololu-wheel-70x8mm-black.step')
rotR=A.Rotation(V(1,1,1),120) # x->y, y->z, z->x
for side,label in [(1,'Right'),(-1,'Left')]:
 rot=rotR if side==1 else A.Rotation(V(0,0,1),180).multiply(rotR)
 add('Motor_'+label,placed(motor,rot,(side*FX,YAX,ZA)),'Purchased_parts','motor','Manufacturer 75/99:1 encoder model.','https://www.pololu.com/product/4866',mass=95)
 add('Bracket_'+label,placed(bracket,rot,(side*(FX-12.5),YAX+side,ZA-1)),'Purchased_parts','metal','Pololu supplied bracket and M3 motor screws.','https://www.pololu.com/product/2676',mass=15)
 # Hub rotated 45 degrees to align the wheel's opposite 6.35 mm mounting holes.
 hr=rot.multiply(A.Rotation(V(0,0,1),45))
 add('Hub_'+label,placed(hub,hr,(side*(FX+10),YAX,ZA)),'Purchased_parts','metal',source='https://www.pololu.com/product/1997',mass=4)
 wr=A.Rotation(V(0,0,1),180) if side==1 else A.Rotation()
 add('Wheel_'+label,placed(wheel,wr,(side*(FX+16.5),YAX,ZA)),'Purchased_parts','black','Wheel hub recess faces inward. Verify shaft insertion during dry fit.','https://www.pololu.com/product/1425',mass=20)

# Caster mating plane and levelling spacer, both based on published model.
caster=vendor('pololu-ball-caster-with-0-500in-ball.step')
cb=bounded(caster)
cs=placed(caster,A.Rotation(V(1,0,0),180),(0,-78,cb.ZMax))
add('Caster_953',cs,'Purchased_parts','metal',source='https://www.pololu.com/product/953',mass=9)
caster_top=bounded(cs).ZMax
s=rounded(25,19,Z-caster_top,-12.5,-87.5,caster_top,r=3)
s=cut(s,[xyhole(x,-78,caster_top-1,8,2.5) for x in [-7.366,7.366]])
add('P04_Caster_spacer',s,color='accent',note='Use M2 through bolts; shim after wheel and pad compression check.')

# Four bolted risers support two independently removable upper housings.
for i,(x,y) in enumerate(posts):
 h=P['electronics_floor_z']-(Z+T)
 s=cyl(6,h,x,y,Z+T)
 s=cut(s,[xyhole(x,y,Z+T-1,P['insert_depth']+1,P['insert_pilot']),xyhole(x,y,P['electronics_floor_z']-P['insert_depth'],P['insert_depth']+1,P['insert_pilot'])])
 add(f'P05_Deck_riser_{i+1}',s,color='frame',note='M3 heat-set inserts at both ends; print standing with 5 mm brim.')

# Battery saddle held by four short pedestals, with strap slots.
for i,(x,y) in enumerate(battery_posts):
 s=cyl(5,29.5,x,y,Z+T)
 s=cut(s,[xyhole(x,y,Z+T-1,7.2,4),xyhole(x,y,43.8,7.2,4)])
 add(f'P06_Battery_riser_{i+1}',s,color='frame')
bat=rounded(92,78,3,-46,-83,50,r=4)
bat=fuse([bat,box(2,60,9,-39,-74,53),box(2,60,9,37,-74,53),box(76,2,9,-38,-74,53),box(76,2,9,-38,-16,53)])
bat=cut(bat,[xyhole(x,y,49,6) for x,y in battery_posts]+[xyhole(x,-9,49,7,2.8) for x in [-12,12]]+[box(3.5,16,7,x,-61,49) for x in [-43,39.5]])
add('P07_Battery_cradle',bat,color='accent',note='2 mm foam under pack; strap through slots; published pack envelope plus clearance.')
add('Battery_Tenergy_31013',rounded(71,55,20,-35.5,-71.5,55,r=2),'Purchased_parts','battery','Published envelope; leads routed out of cradle.','https://power.tenergy.com/at-tenergy-li-ion-11-1v-2600mah-rechargeable-battery-pack-w-pcb-3s1p-28-86wh-5a-rate/',mass=150)

# Pump: accurate overall length/motor diameter, conservative inferred head geometry.
py=P['pump_center_y'];pz=P['pump_center_z']
pump=fuse([cyl(13.5,46,-36,py,pz,(1,0,0)),cyl(27.5,26,10,py,pz,(1,0,0))])
add('Pump_Adafruit_1150_ENVELOPE',pump,'Purchased_parts','black','72 mm length, 27 mm motor; head shape is a conservative envelope, measure actual head and tube exits.','https://www.adafruit.com/product/1150',mass=200)
cradle=rounded(43,54,4,-36,37,20.5,r=3)
for x in [-31,-12]:
 block=box(8,34,24,x,py-17,24.5)
 block=block.cut(cyl(14.1,10,x-1,py,pz,(1,0,0)))
 cradle=cradle.fuse(block)
cradle=cut(cradle,[xyhole(x,y,19,8) for x in [-24,-6] for y in [40,86]]+[box(12,3.5,10,-24,y,19) for y in [45,76]])
add('P08_Pump_saddle',cradle,color='accent',note='Strap the motor body to the saddle; verify head envelope and terminal clearance before printing.')

# Stepped bulkhead clears transverse drive motors and protects the dry battery.
bulk=fuse([box(148,3,61.5,-74,32,20.5),box(148,13,4,-74,22,82)])
feet=[box(15,12,4,x,32,20.5) for x in [-74,59]]
bulk=fuse([bulk]+feet)
bulk=fuse([bulk]+[box(15,24,4,x-7.5,11,82) for x in [-67,67]])
bulk=cut(bulk,[xyhole(x,38,19,8) for x in [-67,67]]+[xyhole(x,y,81,7) for x in [-67,67] for y in [15,29]])
add('P09_Lower_wet_partition',bulk,color='shell',note='Print on broad side; raised bridge creates upper tank clearance. Seal seams after physical leak test.',orient=('x',90))

# Upper housings: common removable mounting interface; split behind controller.
floor=P['electronics_floor_z']; lid=P['lid_z']
disc=cyl(R,4,0,0,floor)
ring=cut(cyl(R,lid-floor-4,0,0,floor+4),[cyl(R-2.4,lid-floor-2,0,0,floor+3)])
dryclip=box(300,171.8,100,-150,-150,floor-1)
wetclip=box(300,130,100,-150,22.4,floor-1)
dry=fuse([disc.common(dryclip),ring.common(dryclip)])
wet=fuse([disc.common(wetclip),ring.common(wetclip),box(208,2.4,lid-floor-4,-104,22.4,floor+4)])
dry=cut(dry,[xyhole(x,y,floor-1,7) for x,y in posts if y<0])
wet=cut(wet,[xyhole(x,y,floor-1,7) for x,y in posts if y>0])
# Rear housing has two additional locating feet near its partition; attach through bulkhead bridge.
for x in [-67,67]:
 wet=wet.cut(xyhole(x,29,floor-1,7))
 dry=dry.cut(xyhole(x,15,floor-1,7))
# Cable ports in dry floor and wet tube drop, all accessible as service slots.
dry=cut(dry,[rounded(14,8,8,x,y,floor-2) for x,y in [(-18,10),(15,10),(-65,-30),(51,-30)]])
wet=wet.cut(cyl(4,8,78,44,floor-2))
# PCB supports enforce a declared mechanical interface, independent of unmade routing.
pcbholes=[(x,y) for x in [-55,55] for y in [-69.5,5.5]]
for x,y in pcbholes:
 boss=cut(cyl(3.7,7,x,y,90),[xyhole(x,y,89,10,2.8)])
 dry=dry.fuse(boss)
# Four top-lid screw bosses on each housing (vertical insert bores).
lidpoints=[(-65,-70),(65,-70),(-88,5),(88,5),(-73,61),(73,61),(-35,96),(35,96)]
for x,y in lidpoints:
 boss=cut(cyl(5,10,x,y,lid-10),[xyhole(x,y,lid-6.2,8,4)])
 # Wall bridge provides a real connection from the ring to the screw boss.
 a=math.atan2(y,x);dx=math.cos(a);dy=math.sin(a)
 bridge=box(R-math.hypot(x,y)+1,8,10,0,-4,lid-10)
 bridge=placed(bridge,A.Rotation(V(0,0,1),math.degrees(a)),(x,y,0))
 boss=boss.fuse(bridge.common(cyl(R,lid,0,0,0)))
 boss=boss.cut(xyhole(x,y,lid-6.2,8,4))
 if y<=21.8:dry=dry.fuse(boss)
 else:wet=wet.fuse(boss)
add('P10_Dry_electronics_housing',dry.removeSplitter(),note='Print floor down, use painted supports only under upper screw-boss bridges. Upper module arrangement is provisional.')
# Bolted tank stops and straps avoid dependence on adhesive.
stop_points=[(-70,40),(70,40),(-70,70),(70,70)]
wet=cut(wet,[xyhole(x,y,85,7) for x,y in stop_points]+[box(3.5,17,8,x,49,85) for x in [-70,66.5]])
add('P11_Wet_tank_housing',wet.removeSplitter(),note='Tank sits above pump only. Print floor down. This printed tray is a splash barrier, not a certified watertight vessel.')

# Tank, foam, straps and stops; conservative rounded published envelope.
tx,ty,tz=P['tank_size'];cy=P['tank_center_y']
tank=rounded(tx,ty,tz,-tx/2,cy-ty/2,92,r=4)
add('Tank_DUBRO_408_ENVELOPE',tank,'Purchased_parts','tank','Published outer dimensions; stopper and cap represented within envelope, verify fittings and removal path.','https://www.dubro.com/products/fuel-tanks',mass=244)
for i,(x,y) in enumerate(stop_points):
 side=1 if x>0 else -1
 stop=box(10,8,3,x-5,y-4,90)
 stop=stop.fuse(box(3,8,7,63.5 if side>0 else -66.5,y-4,90))
 stop=cut(stop,[xyhole(x,y,89,6)])
 add(f'P12_Tank_stop_{i+1}',stop,color='accent',note='M3 x 12 through bolt and nut; 1.5 mm minimum side allowance; strap carries retention load.')

# Roof halves and three fixed panel controls.
roof=cyl(R,3,0,0,lid)
front=roof.common(box(300,171.8,5,-150,-150,lid-1));rear=roof.common(box(300,130,5,-150,22.4,lid-1))
front=cut(front,[xyhole(x,y,lid-1,5) for x,y in lidpoints if y<22]+[xyhole(40,-35,lid-1,5,16.3),xyhole(0,-86,lid-1,5,16.3),xyhole(-40,-55,lid-1,5,12.7)])
rear=cut(rear,[xyhole(x,y,lid-1,5) for x,y in lidpoints if y>22]+[slot(0,76,lid-1,35,10,5)])
add('P13_Dry_lid',front,color='shell',note='Flat outside face down; verify E-stop antirotation notch before final print.',orient=('x',180))
add('P14_Wet_lid',rear,color='shell',note='Separate tank access; slot is service/vent routing access.',orient=('x',180))
estop=fuse([box(22.2,18,28.5,28.9,-44,lid-28.5),cyl(8,3,40,-35,lid),cyl(15,20,40,-35,lid+3)])
add('EStop_A165E_S_02_ENVELOPE',estop,'Purchased_parts',(0.85,0.08,0.045),'Mechanical envelope only. Electrical correction: supplier minimum load is 5 V / 150 mA; earlier direct 3.3 V logic-loop suggestion must be revised.','https://files.omron.eu/downloads/latest/datasheet/en/a165e_emergency_stop_switch_(16mm_dia.)_datasheet_en.pdf',mass=25)
add('Start_1504_ENVELOPE',fuse([cyl(8,22,0,-86,lid-22),cyl(9,3,0,-86,lid+3)]),'Purchased_parts',(0.12,0.65,0.3),source='https://www.adafruit.com/product/1504',mass=8)
add('Master_S1A_ENVELOPE',fuse([box(20,14,25,-50,-62,lid-25),cyl(6.2,7,-40,-55,lid),cyl(2.5,17.5,-40,-55,lid+7)]),'Purchased_parts','metal',source='https://www.digikey.com/en/products/detail/nkk-switches/S1A/1049381',mass=20)

# Controller board is a declared envelope, not an electrically designed PCB.
pcb=box(120,85,1.6,-60,-74.5,97)
pcb=cut(pcb,[xyhole(x,y,96,4,3.2) for x,y in pcbholes])
add('Controller_PCB_MECHANICAL_ONLY',pcb,'Electronics','pcb','120 x 85 mm mechanical placeholder; four 3.2 mm holes on 110 x 75 mm rectangle. No routing or electrical validation.',mass=45)
def module(name,dx,dy,x,y,z,source,color='blue',component_h=4):
 s=box(dx,dy,1.6,x-dx/2,y-dy/2,z)
 s=s.fuse(box(max(4,dx*.32),max(4,dy*.35),component_h,x-dx*.16,y-dy*.175,z+1.6))
 return add(name,s,'Electronics',color,'Board envelope / simplified components; connector access allowance required.',source,mass=8)
module('STM32_PA0091',25.4,40.64,-25,-31,107,'https://www.chipquik.com/store/product_info.php?products_id=2210102',component_h=2)
module('MCP23017_5346',43,18,15,0,106,'https://www.adafruit.com/product/5346')
module('Buck_5V_4739',17.8,10.2,25,-63,104,'https://github.com/adafruit/Adafruit-MPM3610-PCB')
module('Buck_3V3_4683',17.8,10.2,47,-63,104,'https://github.com/adafruit/Adafruit-MPM3610-PCB')
for i,x in enumerate([-43,-18]):
 s=vendor('drv887x-single-brushed-dc-motor-driver-carrier.step');b=bounded(s)
 s=placed(s,pos=(x-b.Center.x,-61-b.Center.y,104-b.ZMin))
 add(f'DRV8876_4036_{i+1}',s,'Electronics','pcb','Manufacturer STEP.','https://www.pololu.com/product/4036',mass=5)
module('Encoder_interface_and_safety_logic',18,26,0,-31,99,'Prior schematic proposal','black',2)
for i,x in enumerate([42,52]):add(f'Motor_bulk_capacitor_{i+1}',cyl(4,14,x,-11,99),'Electronics','black','470 uF envelope; verify selected capacitor height.',mass=3)
# IMU is kept off the wet partition and separated from the high-current board.
imu=module('IMU_LSM6DSOX_4438',25.6,17.8,0,3,77,'https://www.adafruit.com/product/4438','pcb',3)
imu_mount=box(34,25,3,-17,-13,73)
imu_mount=fuse([imu_mount,box(6,8,20,-15,-13,53),box(6,8,20,9,-13,53)])
imu_mount=cut(imu_mount,[xyhole(x,-9,52,26) for x in [-12,12]])
add('P15_IMU_bridge',imu_mount,color='accent',note='M3 x 30 through bolts attach feet to battery tray. IMU held on 1 mm foam tape; verify board outline and add insulating standoffs if needed.')

# Three ToF carriers point outwards from fixed mounts. Lens face is local +Z.
tof=vendor('vl53l0x-vl53l1x-vl53l3cx-vl53l4cd-carrier-model.step')
for i,a in enumerate([-35,0,35]):
 th=math.radians(a);out=V(math.sin(th),-math.cos(th),0);tangent=V(math.cos(th),math.sin(th),0)
 rot=A.Rotation(tangent,V(0,0,1),out,'ZXY')
 pos=out*102+V(0,0,48)
 s=placed(tof,rot,tuple(pos-rot.multVec(V(6.35,8.89,0))))
 add(f'ToF_2490_{i+1}',s,'Purchased_parts','pcb',source='https://www.pololu.com/product/2490',mass=2)
 # Backplate includes direct holes matching manufacturer positions; foot attaches to base.
 # At a=0, PCB rear is y=-102. Foot and upright are wholly behind it.
 plate=fuse([box(18,3,36.5,-9,-101.5,20.5),box(18,17,3,-9,-102,20.5)])
 plate=cut(plate,[cyl(1.2,8,3.81,-104,48+yy-8.89,(0,1,0)) for yy in [2.54,15.24]]+[xyhole(xx,-92,19,6) for xx in [-5,5]])
 plate=placed(plate,A.Rotation(V(0,0,1),a))
 add(f'P16_ToF_holder_{i+1}',plate,color='accent',note='Foot uses two M3 x 12 bolts into base. Two M2 carrier screws on exact 12.7 mm pitch, with 0.5 mm insulating washer clearance. Print foot down with brim.')

# Two cliff boards at optical height ~5 mm; vertical adjustment via printed shims.
qtr=vendor('4201_models/qtr-hd-01x.step')
for i,x in enumerate([-72,72]):
 rot=A.Rotation(V(1,0,0),180);b=bounded(qtr);s=placed(qtr,rot,(x-2.54,-62,5+b.ZMax))
 add(f'Cliff_QTR4201_{i+1}',s,'Purchased_parts','pcb','Lowest sensor envelope at 5 mm above floor.','https://www.pololu.com/product/4201',mass=.3)
 side=1 if x>0 else -1
 sh=box(12,23,2.5,x-6,-83,10)
 # Narrow upright stays inside base opening; mounting ear rests on base.
 wallx=x+3 if side>0 else x-6
 sh=sh.fuse(box(3,13,10.5,wallx,-74,12.5))
 sh=sh.fuse(box(10,13,2.5,x if side>0 else x-10,-74,20.5))
 sh=cut(sh,[xyhole(x,-79.5,9,6,2.4),xyhole(x+side*9,-66,19,6)])
 add(f'P17_Cliff_bracket_{i+1}',sh,color='accent',note='M3 x 12 base bolt, M2 x 6 board bolt. 1.4 mm insulating washer above board; add thin shims to tune optical height.',orient=('y',90))

# Passive pad holder with detachable height-adjustable hangers.
padplate=rounded(120,60,3,-60,41,4,r=5)
padplate=cut(padplate,[xyhole(x,69,3,5) for x in [-45,45]]+[xyhole(x,45,3,5) for x in [-42,32]]+[xyhole(x,98,3,5) for x in [-42,42]]+[xyhole(45.5,52,3,5)])
add('P18_Mop_plate',padplate,color='accent',note='Cloth mechanically clamped. Tune height to avoid unloading wheels.')
add('Microfiber_pad',rounded(124,64,4,-62,39,0,r=5),'Purchased_parts',(0.21,0.53,0.69),'Cloth thickness/compression approximate.',mass=20)
for i,x in enumerate([-45,45]):
 s=cut(cyl(5,9.5,x,69,7),[xyhole(x,69,6,12)])
 add(f'P19_Mop_spacer_{i+1}',s,color='frame',note='Through bolt; replace with shorter/longer spacer after pad pressure test.')
for i,y in enumerate([43,96]):
 s=box(88 if i==0 else 100,4,3,-50,y,8)
 s=cut(s,[xyhole(x,y+2,7,5) for x in ([-42,32] if i==0 else [-42,42])])
 add(f'P20_Mop_clamp_{i+1}',s,color='frame',note='Matching plate holes to be used with M3 through fasteners.')

# Lower front bumper: two sliding sectors with spring seats and switch targets.
def arc_band(a0,a1,rin,rout,z,h):
 pts=[]
 for j in range(49):
  a=math.radians(a0+(a1-a0)*j/48);pts.append(V(rout*math.cos(a),rout*math.sin(a),z))
 for j in range(49):
  a=math.radians(a1-(a1-a0)*j/48);pts.append(V(rin*math.cos(a),rin*math.sin(a),z))
 return Part.Face(Part.makePolygon(pts+[pts[0]])).extrude(V(0,0,h))
for side,label in [(-1,'Left'),(1,'Right')]:
 a0,a1=(190,269.5) if side==-1 else (270.5,350)
 shell=arc_band(a0,a1,108.5,113,24,39)
 # Open optical band. Only bottom and top rails cross sensor sightlines.
 for a in [-35,0,35]:
  th=math.radians(a);o=V(math.sin(th),-math.cos(th),0)
  cutter=box(24,16,24,-12,-8,36)
  cutter=placed(cutter,A.Rotation(V(0,0,1),a),(o.x*109,o.y*109,0))
  shell=shell.cut(cutter)
 # Long tongues at z24 tie the curved bumper to two straight sliding guides.
 xx=side*40;radialY=-math.sqrt(110**2-xx**2)
 tongue=box(10,-57-radialY,4,xx-5,radialY,24)
 tongue=fuse([tongue,box(26,4,10,xx-13,-61,28),box(12,6.5,6,xx-6,-61,37)])
 shell=shell.fuse(tongue)
 shell=cut(shell,[slot(xx,yy-1.5,23,6.4,3.4,7,'y') for yy in [-83,-67]])
 add('P21_Bumper_'+label,shell.removeSplitter(),color='frame',note='3 mm inward travel between slot stops. Two 5 mm OD x 10 mm free springs, 8 mm installed. Adjust roller trigger on slotted station to 0.5–1.5 mm travel; verify return and overtravel.')
 # One fixed station supports the adjustable switch and both spring ends.
 station=box(28,20,3,xx-14,-49,20.5)
 station=fuse([station,box(28,4,13,xx-14,-39,23.5),box(28,14,3,xx-14,-49,33.5)]+[box(6,3,10.5,xx+dx-3,-49,23.5) for dx in [-9,9]])
 station=cut(station,[xyhole(xx+dx,-32,19,6) for dx in [-9,9]]+[slot(xx+dx,-41,32,7,2.4,6,'y') for dx in [-4.75,4.75]])
 add('P22_Bumper_station_'+label,station,color='accent',note='Two M3 x 12 base bolts. Two M2 x 12 bolts/washer/nut for switch; 9.5 mm pitch with fore/aft adjustment. Print on broad side; calibrate switch pose.',orient=('x',90))
 switch=cut(box(19.8,10.2,6.4,xx-9.9,-48.2,36.5),[xyhole(xx+dx,-41,35,10,2.4) for dx in [-4.75,4.75]])
 switch=fuse([switch,box(14.5,1.2,.3,xx-8,-50,39.55),cyl(1.6,3.2,xx+4.6,-52.9,38.1)])
 add('Bumper_switch_'+label,switch,'Purchased_parts','black','SS-01GL2 simplified envelope and illustrative preloaded lever pose; 19.8 x 10.2 x 6.4 body, 9.5 mm mounting pitch. Physical calibration required.','https://omronfs.omron.com/en_US/ecb/products/pdf/en-ss.pdf',mass=3)
 for j,yy in enumerate([-83,-67]):
  sp=cut(cyl(3.2,3.3,xx,yy,20.5),[xyhole(xx,yy,19,6)])
  add(f'P23_Bumper_guide_{label}_{j}',sp,color='accent',note='3.3 mm spacer below slider; M3 bolt with washers and locknut. Set 0.2 mm running clearance.')
 for j,dx in enumerate([-9,9]):
  # Reference spring shown as a helical wire, already compressed to 8 mm length.
  helix=Part.makeHelix(1.14,8,2.35)
  edge=Part.makeCircle(.15,V(2.35,0,0),V(0,1,0));spring=Part.Wire(helix.Edges).makePipeShell([Part.Wire([edge])],True,True)
  spring=placed(spring,A.Rotation(V(1,0,0),-90),(xx+dx,-57,31))
  add(f'Bumper_spring_{label}_{j}',spring,'Hardware','metal','5 mm OD, 0.3 mm wire, 10 mm free / 8 mm installed; rate and preload require testing.',mass=.2)

# Replaceable outlet clip and indicative tubing routes; supplied tubing varies.
clip=fuse([box(17,19,3,42,36,7),box(9,19,6,50,36,10)])
clip=cut(clip,[cyl(2.3,21,55,35,12.2,(0,1,0)),xyhole(45.5,52,6,5)])
add('P24_Outlet_tube_clip',clip,color='accent',note='Nominal 4.6 mm bore for provisional 4 mm OD tube; measure tube first. M3 x 10 to mop plate; print on rear face.',orient=('x',90))
def route(name,points,r,color):
 ss=[]
 for a,b in zip(points,points[1:]):
  va,vb=V(*a),V(*b);delta=vb-va
  ss.append(Part.makeCylinder(r,delta.Length,va,delta))
 for q in points[1:-1]:ss.append(Part.makeSphere(r,V(*q)))
 add(name,compound(ss),'Routing',color,'Illustrative route corridor only. Hose bend radius, fitting geometry and wiring lengths require a physical dry fit.')
route('Tube_tank_to_pump',[(62,55,116),(78,55,116),(78,44,108),(78,44,80),(45,70,79),(36,70,72)],2,'tube')
route('Tube_pump_to_mop',[(36,57,60),(50,55,59),(55,53,30),(55,46,22),(55,48,12.2),(55,35,12.2)],2,'tube')
route('Tube_tank_vent',[(62,59,119),(82,59,119),(82,45,143)],2,'tube')
route('Battery_power_harness',[(35.5,-44,66),(47,-44,72),(57,-26,81),(57,-26,96),(49,-22,103)],1.7,(.85,.13,.07))
for side in [-1,1]:
 xx=-12 if side<0 else 20
 route('Encoder_harness_'+str(side),[(side*12,15,49),(side*23,13,70),(xx,13,82),(xx,13,94),(side*50,10,102)],1.4,'black')
add('Battery_foam',box(71,55,2,-35.5,-71.5,53),'Routing','black','2 mm closed-cell foam.')
add('Tank_foam',box(tx,ty,2,-tx/2,cy-ty/2,90),'Routing','black','2 mm closed-cell foam.')
add('Pump_strap',fuse([box(10,1,53,-23,46,15.5),box(10,1,53,-23,77,15.5),box(10,32,1,-23,46,67.5),box(10,32,1,-23,46,15.5)]),'Routing','black','10 mm wide, 250 mm long strap through saddle AND matching base slots; 0.6 mm compliant liner in saddle.')
for name,s in [('Battery_strap',fuse([box(1,15,27,-42,-60,49),box(1,15,27,41,-60,49),box(84,15,1,-42,-60,75),box(84,15,1,-42,-60,49)])),('Tank_strap',fuse([box(1,15,58,-68,50,85),box(1,15,58,67,50,85),box(136,15,1,-68,50,142),box(136,15,1,-68,50,85)]))]:add(name,s,'Routing','black','Flexible hook-and-loop strap envelope. Use 250 mm battery strap and 450 mm tank strap minimum; overlap to suit actual closure.')

# Representative installed vertical fasteners. Threads and washers are simplified.
fasteners=[]
def screws(label,pts,z,length,d=3):
 for j,(x,y) in enumerate(pts):
  s=fuse([cyl(d/2,length,x,y,z-length),cyl(d*.95,1.7,x,y,z)])
  add(f'Fastener_{label}_{j+1}',s,'Hardware','metal',f'M{d} x {length} reference screw; use washers/nuts as specified in guide.',mass=.5)
 fasteners.append({'location':label,'quantity':len(pts),'size':f'M{d} x {length} mm'})
screws('motor_brackets',mount_holes,22.5,12)
screws('base_seams',[(x,y) for x in [-25,25] for y in [-8,8]],20.5,12)
screws('upper_deck',posts,90,8)
screws('upper_seam',[(x,y) for x in [-67,67] for y in [15,29]],90,12)
screws('battery_cradle',battery_posts,53,8)
screws('pump_saddle',[(x,y) for x in [-24,-6] for y in [40,86]],24.5,12)
screws('wet_partition',[(x,38) for x in [-67,67]],24.5,12)
screws('lid',lidpoints,149,8)
screws('tank_stops',stop_points,93,12)
screws('bumper_guides',[(x,y) for x in [-40,40] for y in [-83,-67]],28.2,16)
screws('bumper_stations',bumper_station_holes,23.5,12)
screws('ToF_feet',tof_feet,23.5,12)
screws('cliff_feet',cliff_feet,23,12)
# Heads below the chassis: model by reflecting the upward standard screws.
for i,(x,y) in enumerate(posts+battery_posts):
 s=fuse([cyl(1.5,8,x,y,16.5),cyl(2.85,1.7,x,y,14.8)])
 add(f'Fastener_riser_bottom_{i+1}',s,'Hardware','metal','M3 x 8 from base underside; heat-set insert in riser.',mass=.5)
fasteners.append({'location':'riser_bottom','quantity':8,'size':'M3 x 8 mm'})
(OUT/'mechanical_fasteners.json').write_text(json.dumps(fasteners,indent=2))

# Insert / screw fit coupon is the first print.
coupon=box(64,25,9,0,0,0)
for i,d in enumerate([3.2,3.4,3.6,3.9,4.0,4.1]):coupon=coupon.cut(xyhole(7+i*10,12.5,-1,11,d))
add('P00_Fit_coupon',coupon,color='accent',note='Off-assembly coupon: holes left to right 3.2,3.4,3.6,3.9,4.0,4.1 mm; test insert and bolt fits.',visible=False)

# Explicit mechanical interface export and individually oriented printable meshes.
DOC.recompute()
manifest=[]
for it in items:
 o=it['object'];s=it['shape'];name=it['name']
 mesh=MeshPart.meshFromShape(Shape=s,LinearDeflection=.12,AngularDeflection=.25,Relative=False)
 mesh.write(str(OUT/'meshes'/f'{name}.stl'))
 if it['group']=='Printed_parts':
  sp=s.copy()
  if it['orient']:
   axis,ang=it['orient'];sp=placed(sp,A.Rotation(V(*(dict(x=(1,0,0),y=(0,1,0),z=(0,0,1))[axis])),ang))
  b=bounded(sp);sp.translate(V(-b.XMin,-b.YMin,-b.ZMin))
  m=MeshPart.meshFromShape(Shape=sp,LinearDeflection=.07,AngularDeflection=.18,Relative=False)
  m.write(str(OUT/'stl'/f'{name}.stl'))
  b=m.BoundBox
  it['print_size_mm']=[b.XLength,b.YLength,b.ZLength]
  it['fits_mk4']=b.XLength<=250 and b.YLength<=210 and b.ZLength<=220
  it['mesh_closed']=m.isSolid();it['mesh_components']=m.countComponents()
  s.exportStep(str(OUT/'step'/f'{name}.step'))
 manifest.append({k:v for k,v in it.items() if k not in ['object','shape','orient']})
DOC.saveAs(str(OUT/'Mopping_Robot_V1.FCStd'))
Import.export([it['object'] for it in items if it['visible']],str(OUT/'Mopping_Robot_V1_Assembly.step'))
(OUT/'manifest.json').write_text(json.dumps(manifest,indent=2))
(OUT/'mechanical_interfaces.json').write_text(json.dumps({'units':'mm','coordinates':{'front':'-Y','right':'+X','up':'+Z','floor_z':0},'parameters':P,'motor_bracket_base_holes':mount_holes,'deck_supports':posts,'pcb_holes':pcbholes,'pcb_outline':[120,85],'pcb_hole_diameter':3.2,'lid_screws':lidpoints},indent=2))
print('BUILD_COMPLETE',len(items),flush=True)
