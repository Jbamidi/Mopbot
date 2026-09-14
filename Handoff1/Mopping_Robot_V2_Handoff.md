# ECE395 mopping robot — V2 continuation handoff

Prepared 14 September 2026. This document transfers the project into a fresh conversation. It summarizes evidence and previous decisions; it is not a replacement for the user's current request, a course syllabus, an electrical sign-off, or authorization to order parts.

## 1. Start here

We are developing a small autonomous mopping robot. V1 mechanical CAD exists, but the user subsequently clarified that the main electronics must be implemented at chip level on a custom PCB. The user also requested a larger STM32 instead of an I/O expander and cheaper encoder motors. We have researched and documented a V2 major-component proposal. **No V2 schematic, routed PCB, fabrication BOM, or revised mechanical CAD has been produced.**

The user confirmed directly:

> Any STM32 is allowed; some off-board sensors are fine; nothing has been ordered yet.

Do not re-ask these three questions. In particular, the old handoff's assertion that STM32L031K6T7 is mandatory is superseded. Nothing in an older document should silently undo these clarifications.

The next engineering task is to review and finalize the component proposal, make a verified MCU pin map and complete schematic, and establish PCB placement/interfaces before designing the V2 enclosure. Work on the electrical/mechanical interfaces together. Do not treat an arbitrary empty rectangle as a finished PCB or design a new shell around the V1 module stack.

The user has requested this handoff, not a new task creation or a purchase. When continuing, follow the new conversation's actual request.

## 2. Decision status and precedence

| Status | Meaning | Current examples |
|---|---|---|
| User-confirmed requirement | Explicit user instruction | Any STM32; no main-board eval/carrier modules; remote sensor exceptions; no orders placed |
| User preference | Design direction, with normal practical flexibility | Affordable parts, preferably DigiKey/Amazon; Prusa MK4; appearance resembling supplied image |
| Assistant-proposed baseline | Concrete recommendation, not independently approved or fully validated | G071 MCU, Cytron drivetrain, three DRV8876 ICs, single 3.3 V buck, revised E-stop |
| Historical target | Reported in original handoff, not independently checked against syllabus | Demo metrics, register-level C requirement, dates |
| Unresolved engineering | Must be completed before release | Pin assignments, complete electrical BOM, circuit checks, PCB outline, physical traction/fit |

The latest user instructions outrank the older handoffs. Preserve the V2 baseline as the starting point, but change a proposed part if research exposes a real incompatibility and explain the reason. Do not label all parts 'locked' simply because a previous response used 'selected' or 'baseline.' The user has not individually confirmed every part in the V2 proposal.

## 3. Project goal and scope

Historical project context: UIUC ECE395 Advanced Digital Systems Laboratory, Fall 2026, two-person team. The original handoff reports register-level embedded C and citation of AI assistance as course requirements. It also gives a mid-September PCB milestone and early-December final demo; these dates need confirmation if used for scheduling because the old phased plan conflicts with its PCB milestone.

Robot function: differential-drive navigation over a bounded hard floor; a peristaltic pump meters plain water onto a passive, removable microfiber pad. Coverage/navigation is the technical centerpiece. Target approach: back-and-forth overlapping lanes, encoder odometry, gyro-assisted heading, a coarse occupancy/coverage grid, obstacle and stuck-recovery state machines.

Historical final-demo targets to retain unless the user changes them:

- Bounded 2.5 × 2.5 m arena with stationary obstacles.
- At least 80% of accessible cells covered within 12 minutes.
- At least 20 minutes operation, with electronics remaining dry.
- Physical start input; obstacle/cliff handling; measured motion, coverage, water flow and safety behavior.
- Water only while safely moving forward; off during turns, stops, faults and recovery.

Scope exclusions inherited from the project: no camera SLAM, multi-room navigation, docking/self-charging, driven mop disks, phone app, or vacuum system. Do not expand these without a user request.

First functional milestone: both motors/encoders working, speed feedback over UART, closed-loop wheel control, obstacle stop, controlled pump delivery, and hardware motor/pump stop. Temporary test fixtures do not waive the user's no-evaluation-board requirement for the robot.

## 4. Proposed V2 major parts

Installed quantities for one robot; spares are additional. Links below preserve the sources used in the revision. Prices were checked during the preceding work and are snapshots, not fresh quotes or guaranteed availability.

### Main custom PCB

| Function | Proposed MPN | Qty | Reason / limitation |
|---|---|---:|---|
| MCU | STM32G071RBT6 | 1 | 64-pin LQFP; 128 KB flash, 36 KB RAM; direct I/O instead of expander |
| IMU | LSM6DSOXTR | 1 | Bare LGA14 chip; accelerometer + gyro, not a breakout |
| Wheel drivers | DRV8876PWPR | 2 | Bare HTSSOP16 PowerPAD; one per motor, current feedback/limiting |
| Pump driver | DRV8876PWPR | 1 | Proposed reuse of same driver for one-direction pump and current diagnostics |
| Logic buck | TPS54302DDCR | 1 | Bare IC with external power components, set to 3.3 V |
| Service | SWD and 3.3 V UART connectors | 1 each | External programming/debug tools; no MCU development board on robot |
| Protection and stop circuitry | Exact MPNs pending schematic | 1 set | Fuse, polarity/transient protection, hardware disable/rearm and signal conditioning |

[STM32 datasheet](https://www.st.com/resource/en/datasheet/stm32g071rb.pdf), [STM32 at DigiKey](https://www.digikey.com/en/products/detail/stmicroelectronics/STM32G071RBT6/9749146), [LSM6DSOX datasheet](https://www.st.com/resource/en/datasheet/lsm6dsox.pdf), [DRV8876 specifications](https://www.ti.com/product/DRV8876/part-details/DRV8876PWPR), [driver at DigiKey](https://www.digikey.com/en/products/detail/texas-instruments/DRV8876PWPR/10270191), [TPS54302 specifications](https://www.ti.com/product/TPS54302/part-details/TPS54302DDCR), [buck at DigiKey](https://www.digikey.com/en/products/detail/texas-instruments/TPS54302DDCR/6572466).

The driver was listed at $1.95 each and MCU around $4.36. The third driver is an assistant recommendation, not a user requirement; it avoids a separate pump MOSFET circuit but still needs its own application and protection review. No additional standalone pump flyback circuit should be copied blindly from the superseded low-side MOSFET design into this H-bridge implementation.

### Drivetrain

| Part | Qty | Notes |
|---|---:|---|
| Cytron SPG30E-GR131, with encoder | 2 | Proposed affordable replacement, $19 each before shipping |
| Cytron HD-BK-SPG brackets | 2 individual | Matching purchased metal brackets |
| Pololu 1430 wheels | 1 pair | 80 × 10 mm black wheels |
| Pololu 1999 hubs | 1 two-pack | 6 mm shafts, M3 holes |
| Pololu 953 caster | 1 | Purchased ball caster; new pedestal height needed |

[Motor and dimensional drawing](https://www.cytron.io/p-12v-37mm-dc-geared-motor-with-encoder-spg30e-gr131), [bracket](https://www.cytron.io/p-dc-geared-motor-bracket-spg30-spg50), [wheel](https://www.pololu.com/product/1430), [hub](https://www.pololu.com/product/1999), [caster](https://www.pololu.com/product/953).

Published motor information from prior research: 12 V, 131:1, 76 rpm unloaded / 60 rpm rated load, 0.4 A rated / 1.2 A stall, 5 kgf·cm rated torque; 37 mm body, 6 mm D shaft with 15 mm length; encoder supply 3.3–5 V. Verify the complete axial envelope, gearbox mounting drawing and encoder cable exit before CAD. Verify pulse-count convention before odometry; do not silently treat PPR as quadrature counts per output-shaft revolution.

The cost reduction comes with a larger motor diameter than the old Pololu 25D. It does not prove the old motors were overpowered. At 80 mm wheel diameter and 60 rpm, calculated speed is 0.251 m/s; initial target is 0.10–0.20 m/s. No wet-pad traction test has been performed.

The previous 70 mm wheel/4 mm hub combination must not carry over. The 70 mm wheel is not listed as compatible with the new 6 mm universal hub. Verify the replacement 80 mm wheel/hub assembly including screw lengths and axial offsets.

### Sensors, wet system, battery and controls

| Part | Qty | Proposed disposition |
|---|---:|---|
| Pololu 2490 VL53L0X carrier | 3 | Remote front-center and front-corner sensors |
| Pololu 4201 QTR-HD-01A | 2 | Remote downward front cliff sensing |
| Omron SS-01GL2 roller-lever switch | 2 | Bumper sensing |
| Adafruit 1150 peristaltic pump | 1 | Rear wet compartment |
| DU-BRO 408, 8 oz / 240 cc tank | 1 | New tank, plain-water adaptation; initial 180 mL fill |
| Tenergy 31013 protected 3S pack | 1 | 11.1 V nominal, 2600 mAh, published 5 A continuous |
| Tenergy 01281 / TLP-4000 charger | 1 | External charging of disconnected pack; verify matching adapter |
| Adafruit 1504 momentary button | 1 | Start/rearm input |
| NKK S1A toggle | 1 | Main power switch |
| Omron A165E-S-03U | 1 | Proposed replacement emergency-stop switch; interface still undesigned |

[ToF](https://www.pololu.com/product/2490), [cliff sensor](https://www.pololu.com/product/4201), [pump](https://www.adafruit.com/product/1150), [tank — select 8 oz](https://www.dubro.com/products/fuel-tanks), [battery](https://power.tenergy.com/at-tenergy-li-ion-11-1v-2600mah-rechargeable-battery-pack-w-pcb-3s1p-28-86wh-5a-rate/), [charger](https://power.tenergy.com/tenergy-tlp-4000-universal-1a-smart-charger-for-li-ion-polymer-battery-pack-3-7v-14-8v-1-4-cell/), [bumper switch](https://www.digikey.com/en/products/detail/omron-electronics-inc-emc-div/SS-01GL2/369849), [start button](https://www.adafruit.com/product/1504), [master switch](https://www.digikey.com/en/products/detail/nkk-switches/S1A/1049381), [E-stop lineup](https://www.ia.omron.com/products/family/1104/lineup.html).

Microfiber cloth, straps, foam, springs, heat-set inserts, fasteners, wire and connectors are also required. Existing V1 counts are not a V2 purchase quantity. Favor standard stocked retailers; do not select anonymous Amazon motor listings without repeatable specifications and drawings solely to meet a retailer preference.

## 5. Electrical work that is still required

### Power

Proposed distribution: protected 3S pack → fuse/master switch/polarity protection → motor/pump driver bus and 3.3 V buck. Pack maximum is 12.6 V, not regulated 12 V. Review full voltage range, motor/pump maximum input, inrush, simultaneous starts, stall limits, braking transients and undervoltage behavior. PWM duty alone is not a blanket proof of motor overvoltage compatibility.

3.3 V supplies MCU, IMU, encoder electronics and remote sensor VIN. A 5 V rail is not currently needed. Select buck inductor, capacitors, feedback values and voltage/current/thermal ratings from the actual load budget and manufacturer design procedure. Account for capacitor DC bias and input transients. Do not copy the old dual-buck-module BOM.

The DRV8876's 3.5 A figure is peak capability, not a PCB continuous-current promise. Set per-channel current limits, IPROPI scaling/filtering and fault behavior. Solder the thermal pads and provide appropriate copper/vias. Validate temperatures and supply stability with both wheels and pump operating.

### Pin map

Reserve TIM2 CH1/CH2 and TIM3 CH1/CH2 for the wheel encoders. Their quadrature support was verified in ST's datasheet, but physical pin assignments have NOT been checked. Use another timer for two wheel PWM outputs and a third PWM for the pump. Reserve direction inputs as needed, three driver fault inputs, three current ADC channels, battery ADC and two cliff ADC channels, I2C, three XSHUT lines, IMU interrupt, bumper/start/safety signals, LEDs, SWD and UART.

Consider separate I2C buses for local IMU and remote ToF. Validate all alternate functions and ADC channels simultaneously in the LQFP64 package, retaining debug access and useful spare pins. Do not reuse L031 pin numbers, boot configuration or CubeMX settings without checking G071 documentation.

### Sensors

Power ToF carrier VIN at 3.3 V so bus pull-ups match the MCU. XSHUT is not level-shifted: drive low or release with open-drain, without an added 3.3 V pull-up. Address the three same-address sensors sequentially after reset. Check bus capacitance, parallel pull-ups and cable length; start with 100 kHz. Preserve short, secure cabling separated from motor wires.

Two front cliff sensors do not protect rear edges. Restrict reverse recovery to verified clear space and test floor reflectance, optical height and stopping distance. Never infer cliff reliability just from a clear analog reading on one surface.

Place the bare IMU rigidly on the main PCB, away from switching-current loops and mechanical stress. The old separate IMU bridge is obsolete. A six-axis IMU provides gyro-assisted yaw, not an absolute compass heading; drift still needs calibration and navigation strategy.

### Hardware stop and protection

The earlier A165E-S-02 choice has an unsuitable minimum load for a simple low-current 3.3 V loop. The proposed A165E-S-03U has a listed microload minimum of 5 V / 1 mA, so it still needs a suitable interface rather than a direct GPIO pull-up. Proposed approach: current-limited battery-voltage NC loop, logic translation and hardware latch/gating. Exact parts and circuit are not selected. [Omron ratings](https://www.ia.omron.com/products/family/1104/specification.html).

Stop activation or a broken loop must disable all three drivers independently of normal firmware execution. Releasing the button must not restart the robot; require deliberate rearm. Define reset/brownout/default states, watchdog response and bumper recovery. Verify stop response and residual coasting rather than equating driver disable with an instantaneous mechanical stop. This prototype design has no certified safety integrity claim.

Finish battery protection coordination, actual fuse selection, reverse-polarity/transient protection, ADC dividers, pull-ups, connectors and test points. Do not use a blanket 'JST-PH everywhere' policy for power wiring; rate the actual connector contacts, wires and PCB traces for the intended currents. The pack is already protected: do not automatically add a second generic BMS.

### Assembly and release

The LGA IMU and exposed driver pads need stencil/reflow or an assembly service. Confirm the team's assembly resources before finalizing the manufacturing approach. A four-layer board is proposed for ground integrity and routing; it is not an instructor requirement. Prefer 0603/0805 passives where practical and leave accessible probe points. Release only after ERC, footprint/pin mapping review, current/thermal calculations, connector verification and a coherent assembly BOM.

## 6. Mechanical direction and known envelopes

The user wants an appearance like the supplied reference: rounded white upper shell, dark spring-loaded front bumper, wheel arches, visible wheels, transparent/smoked electronics window, and an exposed rear tank/pump area with tubing. Front controls include a mushroom stop, start button and status indicators. A passive microfiber pad trails underneath the rear.

The image is visual inspiration, not a dimensioned design. Its illustrated sensor faces and pump details do not establish actual selected hardware. The ToF carriers are not necessarily the dual-round-window modules depicted. Show the actual components accurately in later CAD renders.

Keep tank and pump in a rear wet bay, physically separated from dry electronics and battery; no water tank over the PCB. Use a purchased reservoir, vented appropriately while pumping, and leak-test the assembled fluid system. Design filling, tank removal, wiring access and hose bend clearance. A sealed-looking lid is not evidence of watertightness, and a 3D-printed partition is not a certified water barrier.

| Component | Prior dimensional reference | Limit |
|---|---|---|
| Battery | 71 × 55 × 20 mm | Add foam, straps, wires and removal clearance |
| Tank | 123.83 × 58.74 × 49.21 mm | Add neck/stopper, tubes and service path |
| Pump | 72 mm overall length, 27 mm motor diameter | Full head envelope and tube exits remain unverified |
| ToF carrier | Approximately 13 × 18 × 2 mm | Use manufacturer drawing and actual header orientation |
| Cliff carrier | Approximately 5 × 20 × 3.9 mm | Adjustable optical height; initial 5 mm floor gap was a V1 target |
| Mop plate | V1 approximately 120 × 60 mm | New pressure/height/coverage analysis required |

The pump's Ø55 × 26 mm head in V1 was an assumption. Its tubing size can vary; do not freeze a barb diameter from the old nominal 2 mm ID / 4 mm OD. Use replaceable clips/clamps until the delivered tubing is measured.

For drivetrain adequacy, measure loaded wet-pad drag on the target floor. Approximate required torque per wheel as (drag force + robot mass × acceleration) × wheel radius / 2, then add margin and check traction. Compare with rated operating torque. V1 estimated mass was approximately 1.93 kg including approximate purchased masses and printed support material; this is neither measured mass nor a V2 mass budget.

Freeze the PCB outline, mounting-hole coordinates, connector exits and tall-component envelopes after initial placement. V1's 120 × 85 mm PCB rectangle and 110 × 75 mm mounting pattern were placeholders and must not become an unexplained V2 constraint.

## 7. Printing and CAD expectations

User expects to print on a Prusa MK4 and needs approachable CAD instructions. They previously said they had no CAD program and later asked how to open the model in FreeCAD. Do not assume Fusion 360 proficiency or an installed/current PCB toolchain just because the old handoff claimed it.

Working printing baseline: ordinary unfilled 1.75 mm PETG, standard 0.4 mm nozzle, approximately 0.20 mm layers, four perimeters, 25% gyroid and five top/bottom layers. Use the current matching Prusa material/printer preset; re-slice V2 and choose supports per part. MK4 nominal build volume is 250 × 210 × 220 mm; leave brim and clearance space, split large shells as needed. Transparent window material/manufacturing has not been chosen; do not promise an optically clear PETG print.

V2 should include editable construction sources/native CAD, assembly STEP, individual printable STL/3MF, interface dimensions, a hardware BOM and clear assembled/cutaway/exploded views rendered from the actual CAD. Distinguish CAD render from AI concept art. Check assembly/service clearance, bumper travel, wheel/tube motion and individual print fit before claiming readiness.

## 8. Firmware continuity and known traps

Original handoff reports an L031 PB0 LED exercise and PA2/PA3 UART exercise working. Treat that as reported historical lab progress; no robot firmware has been inspected here. New G071 firmware needs matching startup, linker/device files, clock/reset and peripheral setup.

Maintain register-level work for GPIO, timers/PWM/encoders, ADC and I2C where course-required. A vendor ToF algorithm can sit above the team's register-level transport if permitted and cited; do not promise a fully documented raw VL53L0X register map. Implement fault handling and water interlocks before autonomous coverage.

Instrument encoder counts, speed/current, heading, sensor values, faults, battery voltage, pump duty and coverage early. The old '20 × 20 grid = 50 bytes' statement assumes exactly one bit per cell; occupancy states, coverage, counters and telemetry need separate memory accounting. Gyro drift and wheel slip limit odometry, so coverage success must be measured independently rather than assumed from commanded travel.

## 9. Existing files and what they mean

Local project root:

`C:/Users/jassu/.codex/.chatgpt-projects/g-p-6aa79e36a5a08191b0fc3c11b3ad661c`

- `Mopping_Robot_V2_Handoff.md` — this self-contained continuation document.
- `Mopping_Robot_V2_Component_Revision.md` — preceding component proposal; consistent with this handoff but not a fabrication BOM.
- `PROJECT_MEMORY.md` — concise local project continuity note.
- `handoff_assets/V2_appearance_reference.png` — copied user reference, if present in this package.
- `Mopping_Robot_CAD_Parts_Freeze_v1.md` — historical V1 selection, mostly superseded in electronics/drivetrain.
- `cad_v1/START_HERE.md` — V1 documentation and limitations.
- `cad_v1/build_model.py` and `cad_v1/parameters.json` — V1 construction source.
- `cad_v1/output/Mopping_Robot_V1.FCStd` — V1 FreeCAD model.
- `cad_v1/output/Mopping_Robot_V1_Assembly.step` — V1 assembly exchange model.
- `cad_v1/output/stl/` and `cad_v1/output/prusa/` — 45 historical print exports each, including coupon.
- `cad_v1/output/renders/` — CAD-derived V1 views.
- `cad_v1/output/validation/` — historical geometric/slicing checks.
- `Mopping_Robot_CAD_V1.zip` — separate historical CAD delivery; not included in the small handoff bundle.

V1 has named B-rep solids; it is not a fully constrained FreeCAD assembly or Sketcher feature history. Its documentation reports geometric/interference and slicing checks, but no physical build, traction or thermal test. Those checks do not validate V2. The V1 main body was 220 mm diameter with split printed parts and approximately 170.5 mm maximum control height, not a required V2 size.

Original older handoff: `C:/Users/jassu/Downloads/Mopping_Robot_Handoff.md`. Its key project targets have been preserved above. Do not rely on its exact MCU, module BOM, old CAD status or old sequencing.

Original appearance image: `C:/Users/jassu/AppData/Local/Temp/codex-clipboard-1d9591b7-664d-4190-b759-05f8bf0465ea.png`. A persistent copy is included because temporary files can disappear.

All `sources/` files in the local ChatGPT project mirror are read-only references. Do not alter synced project files. The local continuity note is a normal workspace file, not a claimed update to ChatGPT's cloud project memory. A new chat may not inherit this local folder; attach the handoff bundle or the main Markdown document and image explicitly.

## 10. Suggested continuation sequence

1. Read this handoff and revision; inspect available local files. State the current baseline accurately without repeating resolved questions.
2. Verify major-component compatibility, supplier drawings and stock. Resolve any actual mismatch before purchasing or CAD. Confirm assembly resources and PCB tool preference only if needed for the requested work.
3. Deliver the exact MCU pin map with verified timer/ADC/I2C/debug mapping. Complete the power budget and motor-driver/current-limit design.
4. Complete a schematic including all support, protection, stop/rearm, connectors and test points; produce a complete MPN BOM with quantities and assembly spares. Separate purchasable mechanical parts from PCB release parts.
5. Place components and connectors, determine board outline/mounting holes, and export the mechanical interface. Review schematic and physical layout before PCB fabrication release.
6. Build V2 component-envelope CAD, then the printable test base and sensor mounts. Incorporate physical dimensions and traction tests as hardware arrives; do not claim unperformed testing.
7. Complete the enclosure styling, fluid separation, service access, print exports and CAD renders using the reference as appearance guidance.

Open facts that may require a short question later: access to reflow/assembly; actual PCB software preference/version; current milestone dates; any updated budget or subsequently placed orders. Do not make these a reason to stop independent research or documentation.

## 11. Starter message for the next chat

Read the attached Mopping_Robot_V2_Handoff.md thoroughly and use it as project context, distinguishing my confirmed requirements from the assistant's proposed components. Any STM32 is allowed, some remote sensor boards are allowed, and nothing had been ordered at handoff time. The main MCU, IMU, regulator and drivers must be chips on our custom PCB, with no I/O expander. Continue by reviewing the V2 parts, verifying the pin map and completing the schematic/PCB placement so we can freeze real dimensions before V2 CAD. Keep the Prusa MK4 and attached appearance reference in mind. Flag actual incompatibilities and unresolved checks; do not call the current proposal a fully validated ordering BOM.
