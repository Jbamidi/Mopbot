from pathlib import Path
import json,re,zipfile,hashlib,math
import FreeCAD as A,Part
R=Path(__file__).resolve().parents[1];O=R/'output'
M=json.loads((O/'manifest.json').read_text());S=json.loads((O/'validation'/'slicer_checks.json').read_text());G=json.loads((O/'validation'/'geometry_checks.json').read_text())
assert len(S)==45 and all(s['return_code']==0 and not s['messages'] and s['filament_g'] for s in S)
assert all(m['valid'] and m['solids']==1 and m['mesh_closed'] and m['mesh_components']==1 and m['fits_mk4'] for m in M if m['group']=='Printed_parts')
assert not G['fastener_to_print_intersections'] and not G['bumper_travel_intersections']
assert all(c['a'].startswith('Motor_') and c['b'].startswith('Bracket_') and c['overlap_mm3']<.3 for c in G['positive_intersections'])
total_g=sum(float(s['filament_g']) for s in S)
def seconds(t):return sum(int(n)*{'h':3600,'m':60,'s':1}[u] for n,u in re.findall(r'(\d+)([hms])',t))
secs=sum(seconds(s['time']) for s in S);hours=secs/3600
D=A.openDocument(str(O/'Mopping_Robot_V1.FCStd'))
stats={s['name']:s for s in S};massparts=[]
for m in M:
 if not m['visible'] or m['group']=='Routing':continue
 mass=float(stats[m['name']]['filament_g']) if m['group']=='Printed_parts' else m.get('mass_est_g') or 0
 obj=D.getObject(m['name']) or next(o for o in D.Objects if o.Label==m['name'].replace('_',' '))
 solids=obj.Shape.Solids
 c=sum((s.CenterOfMass*s.Volume for s in solids),A.Vector())/sum(s.Volume for s in solids) if solids else obj.Shape.BoundBox.Center
 massparts.append({'name':m['name'],'mass_g':mass,'centroid_mm':[c.x,c.y,c.z]})
def centroid(parts):
 total=sum(p['mass_g'] for p in parts)
 return {'mass_g':total,'centroid_mm':[sum(p['mass_g']*p['centroid_mm'][i] for p in parts)/total for i in range(3)]}
wet=centroid(massparts);empty=centroid([dict(p,mass_g=p['mass_g']-180) if p['name'].startswith('Tank_DUBRO') else p for p in massparts])
est={'method':'Approximation only. Purchased masses are estimates; component mass placed at simplified solid centroid. Printed masses include slicer supports/brim and thus overestimate installed mass. Routing and unlisted nuts/washers are excluded. Confirm balance physically before powered tests.','180_mL_fill':wet,'empty':empty,'wheel_contact_y_mm':15,'caster_contact_y_mm':-78,'parts':massparts}
(O/'validation'/'mass_balance_estimate.json').write_text(json.dumps(est,indent=2))
# A real outline handoff, without pretending to be a routed PCB.
ME=O/'mechanical';ME.mkdir(exist_ok=True)
D.getObject('Controller_PCB_MECHANICAL_ONLY').Shape.exportStep(str(ME/'PCB_envelope_120x85.step'))
dxf=['0','SECTION','2','HEADER','9','$ACADVER','1','AC1009','9','$INSUNITS','70','4','0','ENDSEC','0','SECTION','2','ENTITIES']
for (x1,y1),(x2,y2) in [((0,0),(120,0)),((120,0),(120,85)),((120,85),(0,85)),((0,85),(0,0))]:
 dxf+=['0','LINE','8','PCB_OUTLINE','10',str(x1),'20',str(y1),'30','0','11',str(x2),'21',str(y2),'31','0']
for x in [5,115]:
 for y in [5,80]:dxf+=['0','CIRCLE','8','MOUNT_HOLES','10',str(x),'20',str(y),'30','0','40','1.6']
dxf+=['0','ENDSEC','0','EOF'];(ME/'PCB_outline_120x85_mm.dxf').write_text('\n'.join(dxf)+'\n')

guide=f'''# Mopping robot CAD V1 — start here

Created 14 September 2026 for ECE395. Units: **millimetres**. This is a complete first mechanical prototype assembly with printable parts and purchased-component representations. It has not been physically built or tested.

## Open the design

- Open `output/Mopping_Robot_V1.FCStd` in FreeCAD. The coloured assembly has named parts grouped as Printed parts, Purchased parts, Electronics, Hardware and Routing. Select a part/group and press Space to show/hide it. Select the dry lid and its controls to hide the roof; hide the upper housings to inspect the lower deck.
- `output/Mopping_Robot_V1_Assembly.step` is the solid CAD exchange file for other CAD programs. It is an assembly reference, not one object to print.
- `output/stl/` contains **45 print-oriented STL files**: 44 installed pieces plus one fit coupon. Print each named file once; duplicates already have separate filenames.
- `output/prusa/` contains one configured **3MF project per printed piece**, plus the separate MK4/PETG configuration. Open a 3MF **as a project** in PrusaSlicer. Confirm the printer and filament selections before slicing and exporting your own G-code.
- `output/renders/Mopping_Robot_CAD_Overview.png` shows assembled, cutaway, lower-deck and exploded views. `Annotated_parts_layout.png` labels the main components. `rear_wet_bay.png` and `underside.png` show the pump and mop/caster respectively. These images are rendered from the supplied CAD geometry.

The native model contains individually selectable B-rep solids. It is not a fully constrained FreeCAD Assembly workbench model or a Sketcher feature history. `build_model.py` is the construction source, with principal layout parameters in `parameters.json`; component-specific features and mount coordinates are also defined in the source. Rebuilding after a dimension change requires checking all mounting interfaces again. On this PC, run it with FreeCAD 1.1's bundled Python. The helper tools reproduce exports, geometry checks, slicing and renders.

## Dimensions and arrangement

| Item | V1 value |
|---|---|
| Main body | 220 mm diameter; split front/rear to fit the MK4 |
| Bumper | 113 mm outside radius, i.e. 226 mm nominal circular envelope |
| Roof | 149 mm above the floor; tallest control approximately 170.5 mm |
| Drive wheels | Manufacturer 70 mm wheels; axle at Z=35 mm, Y=15 mm |
| Base | Bottom Z=16.5 mm, 4 mm thick; two halves and two bolted splice plates |
| Upper floors | Z=86–90 mm; dry controller forward, tank rear |
| Battery | 71 × 55 × 20 mm; bottom Z=55 mm; foam and strap cradle |
| Tank | 123.83 × 58.74 × 49.21 mm; bottom Z=92 mm |
| Pump | 72 mm total length, 27 mm motor; provisional head envelope Ø55 × 26 mm |
| Controller allowance | 120 × 85 × 1.6 mm; PCB bottom Z=97 mm |
| PCB holes | Four Ø3.2 mm holes on 110 × 75 mm centres; each 5 mm from its two edges |
| ToF sensors | Three fixed carriers, looking forward at -35°, 0°, +35°; carrier centres Z=48 mm |
| Cliff sensors | Two downward carriers at X=±72 mm; lowest optical envelope Z=5 mm |
| Passive mop | 120 × 60 mm plate; replaceable 9.5 mm hangers and cloth clamps |
| Bumper motion | 3 mm nominal inward travel; switch stations allow trigger adjustment |

Coordinates are +X right, -Y front, +Z up, with the floor at Z=0. Exact mounting locations are in `output/mechanical_interfaces.json`. The PCB outline is also supplied as DXF in `output/mechanical/`; import it in **mm**. Its local lower-left corner is (0,0); hole centres are (5,5), (115,5), (5,80), (115,80). It is an enclosure interface, not a finished PCB layout.

The original 200 mm diameter was a packaging target. The checked V1 layout uses 220 mm to accommodate the selected drive hardware, separated wet bay and service access. Large decks/lids are divided into printable sections. Keep their long dimension along the MK4's 250 mm bed direction.

## What geometry is verified, and what still needs a physical fit

Manufacturer STEP models were used for the Pololu **4866 motors, 2676 brackets, 1997 hubs, 1425 wheels, 953 caster, 2490 ToF carriers, 4201 cliff carriers and 4036 motor drivers**. Sources and the reference models are included. Motor encoder ends face inward; the hubs connect the 4 mm shafts to the wheels.

The battery and tank use published outer dimensions. The Adafruit modules and panel controls are simplified envelopes, not detailed purchased CAD. The pump motor diameter and overall length are published dimensions; its Ø55 mm head is a **conservative assumption**, not a manufacturer-confirmed diameter. The saddle uses a strap so the fit can be adjusted.

Before printing the complete enclosure, verify these against the delivered parts:

1. Pump head diameter/width, motor terminals, actual tube outside diameter and tube exit positions. The outlet clip has a provisional 4.6 mm bore. Use a roughly 0.6 mm compliant liner in the saddle, adjusted to the real motor.
2. Tank stopper/cap and tube fittings, plus the ability to lift the tank out after disconnecting its hoses and releasing the strap. The published tank envelope does not prove the fitting clearance or removal path.
3. E-stop contact-block depth, panel nut and antirotation notch; start button terminals; master toggle terminals. The lid hole diameters are 16.3, 16.3 and 12.7 mm respectively. Finish any keying/notch to the manufacturer's actual hardware.
4. Microswitch lever pose, trigger travel, overtravel, spring force and free return. The roller pose in the model is illustrative. Slide the switch on its station until it triggers within 0.5–1.5 mm of bumper motion, with remaining travel handled by the mechanical stop. Both halves must return reliably.
5. Actual PCB/header/connector heights and wiring bend clearance. The green controller board and simplified circuitry are placeholders. **There are no Gerbers, routed PCB, pin-map validation or electrical sign-off in this package.**

The lower tray is open around the wheels. Printed wet partitions are splash barriers; the purchased tank holds the water. Bench-test the complete fluid circuit and seal relevant joints before assembling it beside powered electronics. Use plain water for the first tests. Two front cliff sensors do not provide rear cliff coverage.

## MK4 printing settings and filament

Recommended material: **1.75 mm Prusament PETG**, ordinary unfilled material. Grey or white makes the shell easy to inspect; orange is useful for removable brackets and holders. PLA is suitable for an appearance mock-up, but use PETG for the actual fit coupon and working robot. Carbon/glass-filled filament and an enclosure are unnecessary for this version. The bumper in this model is rigid PETG on springs; changing it to TPU changes its behaviour and is not covered by this validation.

| Setting | Supplied configuration |
|---|---|
| Printer | Original Prusa MK4 Input Shaper, standard 0.4 mm nozzle |
| Print preset basis | 0.20 mm STRUCTURAL @ MK4IS 0.4 |
| Layer height | 0.20 mm |
| Perimeters | 4 |
| Infill | 25% gyroid |
| Top / bottom layers | 5 / 5 |
| Prusament PETG nozzle | 250 °C first and later layers, from the installed manufacturer preset |
| Bed | 85 °C first layer; 90 °C later layers |
| Brim | 5 mm, 0.1 mm separation |
| Supports | Automatic snug supports, 35° threshold, allowed on the model as needed |
| Support contact gap | 0.25 mm; interface spacing 0.3 mm |
| Cooling and speed | Retain the supplied Prusa preset values |
| Sheet | Textured powder-coated sheet preferred; satin is also supported for PETG |

Use the manufacturer's filament preset if choosing another PETG brand; temperatures are not universal. Smooth PEI needs the appropriate release layer for PETG. Clean and handle the chosen sheet according to Prusa's instructions. Let the bed cool before removing large pieces. Keep PETG dry.

The individual STL/3MF files already have a print orientation. Flat plates are bed-down; risers are upright with brims; some brackets and the wet partition lie on a side and use supports. The supplied supports also handle the upper screw-boss bridges and bumper windows. Inspect the sliced preview before printing. Small screw bores can need light cleanup with the matching drill; do not enlarge the insert holes before trying the coupon.

The current slicer estimate is **{total_g:.1f} g** and **{hours:.1f} printing hours** for all 45 files, including the coupon, supports and brims, with one file printed at a time. This excludes setup, cooling, assembly and reprints. Buy **two 1 kg spools** to leave adjustment/reprint capacity; one full spool is sufficient only for the estimated first set. You can combine small pieces on a bed later, provided they retain their orientation and brim clearance.

Sources: [Prusament PETG properties and printing range](https://prusament.com/materials/prusament-petg/), [Prusa PETG and build-sheet guidance](https://help.prusa3d.com/article/petg_2059). The delivered project settings are flattened from the installed PrusaSlicer 2.9.6 PrusaResearch presets; their exact names and values are recorded in `output/prusa/profile_sources.json`.

## Print and assemble in this order

1. **P00 fit coupon.** Holes from left to right in its supplied orientation are 3.2, 3.4, 3.6, 3.9, 4.0 and 4.1 mm. Check your M3 clearance and ruthex RX-M3x5.7 insert. The insert pilot in the main model is nominally 4.0 mm, 6.2 mm deep. Install one insert in the coupon before making a complete set of parts.
2. **P01–P04 test base.** Join the two base halves using both splice plates. Mount the purchased brackets/motors, hubs, wheels and caster. Use the motor-to-bracket screws supplied by Pololu; do not substitute longer screws that can reach the gears. Check wheel rotation and caster height on a flat surface.
3. **P05–P09 lower supports.** Install inserts in the risers before assembling them. Fit the battery tray and pump saddle, add the foam/liner and straps. The pump strap passes through both the saddle and the matching base slots. Fit the wet partition and keep the encoder cables clear.
4. **P15–P17, P21–P23 sensors and bumper.** Mount the IMU bridge, fixed ToF carriers and downward cliff carriers. Set the two bumper guides per half with washers/locknuts for about 0.2 mm running clearance. Install and tune the two springs per half, then adjust each switch station. Check unobstructed sensor windows throughout travel.
5. **P18–P20 and P24 mop assembly.** Wrap the cloth underneath and around the plate, then clamp its upper edges. There is a nominal 1 mm allowance below each clamp. Install the two hangers and tube clip. Adjust hanger thickness and cloth compression so the drive wheels retain traction and the mop does not lift the caster.
6. **P10–P14 upper compartments.** Install lid inserts before closing the housing. The two front/rear housing bolts at X=±67 mm secure the floor seams to the wet partition's upper tabs. Fit the tank stops, foam, strap and hoses; then place the controller mock-up and check plugs and cables. Finally fit the two lids and panel controls after measuring them.

## Hardware to have on hand

Counts below include hardware not drawn individually. Quantities are for this V1 geometry; add spares. Use washers where plastic is clamped and locknuts for moving bumper guides. The reference CAD screw heads are simplified button-head envelopes; choose head diameter no larger than approximately 5.7 mm in the close-clearance M3 locations.

| Hardware | Installed quantity / use |
|---|---|
| ruthex RX-M3x5.7 inserts | 24: 8 in deck risers, 8 in battery risers, 8 in lid bosses |
| M3 × 8 mm | 28: riser bottoms 8, battery tray 4, upper deck 4, lids 8, controller 4 |
| M3 × 12 mm | 38: motor bracket feet 8, base splice plates 4, upper seam 4, pump 4, partition feet 2, tank stops 4, bumper stations 4, ToF feet 6, cliff feet 2 |
| M3 × 16 mm | 4 bumper guides, with washers and locknuts; adjust the stack to slide freely |
| M3 × 20 mm | 2 mop hangers |
| M3 × 30 mm | 2 IMU bridge bolts |
| M3 × 12 mm | 4 cloth-clamp bolts; use the asymmetric front hole positions shown in CAD |
| M3 × 10 mm | 1 outlet clip bolt |
| M3 nuts and washers | About 55 nuts plus 100 washers; include 4 locknuts for bumper guides |
| M2 × 8 mm | 6 ToF screws and 2 cliff-board screws; insulating washers and nuts |
| M2 × 16 mm | 4 bumper-switch screws with flat washers/nuts, through the 9.5 mm-pitch slots; verify fit against the switch mounting drawing |
| Caster fasteners | 2 M2 through bolts, start with 12 mm plus washers/nuts and confirm purchased caster stack |
| Motor-to-bracket and wheel/hub fasteners | Use the Pololu-supplied hardware and confirm the wheel-to-hub screw length during dry fit |
| Bumper springs | 4, initial Ø5 mm × 10 mm free length, 0.3 mm wire; 8 mm installed, soft rate about 0.1 N/mm; tune for reliable return |
| Battery strap | 10–15 mm wide, at least 250 mm long; 300 mm gives more closure overlap |
| Tank strap | 10–15 mm wide, at least 450 mm long; this replaces the earlier 200 mm strap allowance |
| Pump strap | 10 mm wide, about 250 mm long |
| Padding | 2 mm closed-cell foam for battery/tank; approximately 0.6 mm compliant pump saddle liner; approximately 1 mm IMU mounting tape |
| Sensor spacers | 0.5 mm insulating washers behind ToF carriers; approximately 1.4 mm above cliff boards, adjusted to actual board revision |

The PCB standoffs have 2.8 mm pilot bores; gently tap them M3 before installing the controller screws. The IMU carrier is initially retained by thin insulating mounting tape on the bridge; verify its actual board revision before adding permanent carrier holes. Its bridge itself is bolted to the battery tray.

**Electrical correction before PCB fabrication:** the selected Omron A165E-S-02 is specified with a minimum applicable contact load of 5 V / 150 mA. The earlier proposed direct 3.3 V low-current disable-loop connection needs electrical redesign or a suitable contact variant. The mechanical model retains the chosen switch envelope. See [Omron A165E datasheet](https://files.omron.eu/downloads/latest/datasheet/en/a165e_emergency_stop_switch_(16mm_dia.)_datasheet_en.pdf). The hardware-disable and rearm circuit still needs electrical review.

## Verification completed

- All 45 printable parts are valid single solids with closed, single-component STL meshes.
- Every individual print fits the MK4's 250 × 210 × 220 mm volume. The 5 mm brims also slice successfully.
- All 45 configured projects slice successfully without slicer warnings. The embedded 3MF settings were independently loaded and checked for the MK4 bed, PETG, 0.4 mm nozzle, 4 perimeters, 25% infill and support settings.
- No positive-volume intersection remains between a printed part and another printed/purchased part. The two manufacturer motor/bracket pairs each show only a 0.293 mm³ overlap at their nominal mating geometry; retain these source models and verify that interface during assembly.
- The modeled M3 fasteners clear the printed parts, and the bumper clears the fixed rigid parts at 1.5 and 3.0 mm inward motion. Switch/roller contact and flexible spring/strap/tube behaviour are excluded from that rigid-body sweep.
- The approximate full-fill mass calculation is **{wet['mass_g']/1000:.2f} kg**, with COM near **Y={wet['centroid_mm'][1]:.1f} mm**, ahead of the wheel contact line at Y=15 mm. Empty tank gives approximately **Y={empty['centroid_mm'][1]:.1f} mm**. This is only an estimate: printed masses include support material and purchased masses are approximate. The fore/aft margin is modest, so verify actual balance, mop pressure and stopping/slosh behaviour with the real parts and 0/180 mL fills.

No FEA, watertightness certification, traction test, motor thermal test, or physical tolerance test has been performed. Raw check results are in `output/validation/`. Slicing G-code was generated solely for verification and is intentionally omitted from the delivery ZIP; export it in your own PrusaSlicer after confirming your actual MK4 setup.

## Printed part inventory

Every row below is one supplied STL and one 3MF. Dimensions are the bounding box **in its exported print orientation**, not its assembled orientation. Supports/brims are included in the material and time estimates.

| File stem | Print size X × Y × Z (mm) | PETG (g) | Estimated time |
|---|---|---:|---|
'''
for s in S:
 dims=' × '.join(f'{v:.1f}' for v in s['print_size_mm']);guide+=f"| {s['name']} | {dims} | {s['filament_g']} | {s['time']} |\n"
(R/'START_HERE.md').write_text(guide,encoding='utf-8')
# Compact provenance list for all source-derived bodies, without duplicate rows.
seen=set();lines=['# Component geometry sources','', '| CAD part | Basis / limitation | Source |','|---|---|---|']
for m in M:
 if m['group'] in ['Purchased_parts','Electronics']:
  key=(m['source'],m['note'])
  if key in seen:continue
  seen.add(key);lines.append(f"| {m['name']} | {m['note']} | {m['source']} |")
(R/'GEOMETRY_SOURCES.md').write_text('\n'.join(lines)+'\n',encoding='utf-8')
summary={'printed_parts':len(S),'installed_prints':len(S)-1,'slicer_filament_g':round(total_g,2),'slicer_hours':round(hours,2),'slicer_warnings':0,'geometry_errors':0,'vendor_mating_overlap_mm3':.293,'native_style':(R/'native_style.log').read_text(),'mass_estimate':wet}
(O/'validation'/'release_summary.json').write_text(json.dumps(summary,indent=2))
print(json.dumps(summary,indent=2))
