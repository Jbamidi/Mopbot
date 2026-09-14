"""Orthographic rendering of exported CAD meshes, no generated imagery."""
from pathlib import Path
import vtk,json,math
from PIL import Image,ImageDraw,ImageFont
R=Path(__file__).resolve().parents[1];O=R/'output';DEST=O/'renders';DEST.mkdir(exist_ok=True)
M=json.loads((O/'manifest.json').read_text())
FONT='C:/Windows/Fonts/segoeui.ttf';BOLD='C:/Windows/Fonts/segoeuib.ttf'
def font(n,b=False):return ImageFont.truetype(BOLD if b else FONT,n)
def render(filename,mode,camera,size=(1600,1400)):
 ren=vtk.vtkRenderer();ren.SetBackground(.95,.96,.97);ren.SetBackground2(.80,.85,.89);ren.GradientBackgroundOn()
 ren.SetUseDepthPeeling(1);ren.SetMaximumNumberOfPeels(100);ren.SetOcclusionRatio(.05)
 for pos,intensity in [((200,-350,550),.9),((-350,-100,250),.55),((100,350,400),.7)]:
  light=vtk.vtkLight();light.SetLightTypeToSceneLight();light.SetPosition(*pos);light.SetFocalPoint(0,0,70);light.SetIntensity(intensity);ren.AddLight(light)
 for m in M:
  n=m['name']
  if not m['visible']:continue
  if mode in ['open','top','lower'] and (n.startswith(('P13','P14','EStop','Start_','Master_'))):continue
  if mode=='lower' and (n.startswith(('P10','P11','P12','Tank_','Tube_tank','Fastener_upper','Fastener_lid','Fastener_tank')) or m['group']=='Electronics' and not n.startswith('IMU_')):continue
  if mode in ['open','top'] and n.startswith('Fastener_lid'):continue
  if mode=='exploded' and n.startswith(('Tube_','Encoder_harness','Battery_power')):continue
  reader=vtk.vtkSTLReader();reader.SetFileName(str(O/'meshes'/f'{n}.stl'));reader.Update()
  normals=vtk.vtkPolyDataNormals();normals.SetInputConnection(reader.GetOutputPort());normals.SetFeatureAngle(35);normals.SplittingOn();normals.Update()
  mapper=vtk.vtkPolyDataMapper();mapper.SetInputConnection(normals.GetOutputPort())
  # Cut the front-facing shell down to floor height in the interior view.
  if mode in ['open','top'] and n.startswith('P10'):
   plane=vtk.vtkPlane();plane.SetOrigin(0,0,91);plane.SetNormal(0,0,-1);mapper.AddClippingPlane(plane)
  if mode in ['open','top'] and n.startswith('P11'):
   plane=vtk.vtkPlane();plane.SetOrigin(0,0,100);plane.SetNormal(0,0,-1);mapper.AddClippingPlane(plane)
  actor=vtk.vtkActor();actor.SetMapper(mapper);p=actor.GetProperty();p.SetColor(*m['color']);p.SetInterpolationToPhong();p.SetAmbient(.23);p.SetDiffuse(.74);p.SetSpecular(.2);p.SetSpecularPower(28)
  if mode=='exploded':
   dz=0
   if n.startswith(('P13','P14','EStop','Start_','Master_','Fastener_lid')):dz=150
   elif n.startswith(('P10','P11','P12','Tank_','Fastener_upper','Fastener_tank')) or m['group']=='Electronics' and not n.startswith('IMU_'):dz=75
   actor.SetPosition(0,0,dz)
  ren.AddActor(actor)
 # Floor is intentionally omitted from top/underside views.
 if mode not in ['top','bottom']:
  plane=vtk.vtkPlaneSource();plane.SetOrigin(-5000,-5000,-.5);plane.SetPoint1(5000,-5000,-.5);plane.SetPoint2(-5000,5000,-.5)
  mp=vtk.vtkPolyDataMapper();mp.SetInputConnection(plane.GetOutputPort());act=vtk.vtkActor();act.SetMapper(mp);act.GetProperty().SetColor(.94,.95,.97);act.GetProperty().SetAmbient(1);act.GetProperty().SetDiffuse(0);ren.AddActor(act)
 win=vtk.vtkRenderWindow();win.SetOffScreenRendering(1);win.SetAlphaBitPlanes(1);win.SetMultiSamples(8);win.SetSize(*size);win.AddRenderer(ren)
 cam=ren.GetActiveCamera();target=(0,0,148) if mode=='exploded' else (0,0,72) if mode not in ['lower','bottom'] else (0,0,38)
 cam.SetPosition(*camera);cam.SetFocalPoint(*target);cam.SetViewUp(0,1,0) if abs(camera[0])+abs(camera[1])<.1 else cam.SetViewUp(0,0,1)
 cam.ParallelProjectionOn();cam.SetParallelScale(218 if mode=='exploded' else 147 if mode in ['top','bottom'] else 146)
 ren.ResetCameraClippingRange();win.Render()
 grab=vtk.vtkWindowToImageFilter();grab.SetInput(win);grab.SetScale(1);grab.ReadFrontBufferOff();grab.Update()
 w=vtk.vtkPNGWriter();w.SetFileName(str(DEST/filename));w.SetInputConnection(grab.GetOutputPort());w.Write();win.Finalize();print(filename,flush=True)
for args in [('assembled.png','closed',(340,-470,330)),('interior.png','open',(300,-460,405)),('lower_deck.png','lower',(260,-370,420)),('exploded.png','exploded',(330,-460,370)),('top_layout.png','top',(0,0,650)),('underside.png','bottom',(0,0,-600)),('rear_wet_bay.png','lower',(310,470,350)),('lower_top.png','lower',(0,0,650))]:render(*args)
# Clean contact sheet with honest geometry status.
sheet=Image.new('RGB',(2400,2270),'#f5f7f9');d=ImageDraw.Draw(sheet)
d.text((70,43),'ECE395  /  MOPPING ROBOT',font=font(44,True),fill='#1a2d3c')
d.text((70,104),'V1 mechanical prototype  •  CAD geometry render  •  millimetres',font=font(26),fill='#50677a')
cards=[('assembled.png','01  ASSEMBLED','220 mm body • 226 mm bumper • separate tank access'),('interior.png','02  UPPER INTERIOR','Walls cut away to reveal controller and rear water tank'),('lower_deck.png','03  DRIVE + WET BAY','Battery forward • pump rear • encoder motors at centre'),('exploded.png','04  EXPLODED ASSEMBLY','75 mm display offsets between removable deck levels')]
for i,(f,title,sub) in enumerate(cards):
 x=60+(i%2)*1160;y=174+(i//2)*982
 im=Image.open(DEST/f).convert('RGB');im.thumbnail((1120,875));sheet.paste(im,(x+(1120-im.width)//2,y))
 d.text((x+12,y+873),title,font=font(29,True),fill='#1a2d3c');d.text((x+12,y+916),sub,font=font(21),fill='#50677a')
d.text((70,2180),'Vendor STEP: drivetrain, ToF, cliff sensors, motor drivers. Other parts: measured-size or conservative envelopes.',font=font(23),fill='#334e64')
d.text((70,2218),'PCB is a mechanical placeholder. Pump head, tank fittings and switch travel require physical fit checks.',font=font(23),fill='#8d4b24')
sheet.save(DEST/'Mopping_Robot_CAD_Overview.png')
layout=Image.new('RGB',(2400,1730),'#f5f7f9');d=ImageDraw.Draw(layout)
d.text((70,40),'WHERE THE PARTS FIT',font=font(44,True),fill='#1a2d3c');d.text((70,102),'Top views at the same scale. Front of robot is toward the bottom.',font=font(27),fill='#50677a')
sets=[('top_layout.png',[(1,0,55,'240 mL tank; start with 180 mL fill'),(2,-25,-31,'STM32 / PA0091 on proposed controller'),(3,-42,-61,'Two Pololu DRV8876 motor drivers'),(4,37,-63,'5 V and 3.3 V buck modules'),(5,15,0,'MCP23017 I/O expander')]),('lower_top.png',[(6,0,-44,'Tenergy 3S battery, foam and strap'),(7,50,15,'Pololu 4866 motors, hubs and 70 mm wheels'),(8,18,64,'Adafruit 1150 pump envelope'),(9,0,-100,'Three front VL53L0X carriers'),(10,72,-70,'Two downward QTR cliff sensors'),(11,0,3,'LSM6DSOX IMU bridge')])]
for i,(f,labels) in enumerate(sets):
 im=Image.open(DEST/f).convert('RGB');im=im.resize((1160,1015));x=30+i*1180;y=168;layout.paste(im,(x,y))
 for num,wx,wy,label in labels:
  px=x+580+wx*(1015/(294 if i==0 else 292));py=y+507.5-wy*(1015/(294 if i==0 else 292))
  d.ellipse((px-20,py-20,px+20,py+20),fill='#f8fbff',outline='#173950',width=3)
  txt=str(num);bb=d.textbbox((0,0),txt,font=font(23,True));d.text((px-(bb[2]-bb[0])/2,py-17),txt,font=font(23,True),fill='#173950')
 for j,(num,wx,wy,label) in enumerate(labels):d.text((x+30,1210+j*58),f'{num:02d}   {label}',font=font(25),fill='#253f52')
d.text((70,1630),'Component envelopes and proposed hose paths are for fit planning; the PCB layout and wiring are not fabrication files.',font=font(24),fill='#8d4b24')
layout.save(DEST/'Annotated_parts_layout.png')
