# Mopping robot V2 — component revision

Date: 2026-09-14. Major-component design baseline, not a PCB fabrication release. No V2 CAD has been created by this revision. V1 files are preserved for reference; their electronics stack and drivetrain interfaces are superseded here.

## Confirmed requirements

The user confirmed that any STM32 is allowed, some remote sensor boards are allowed, and nothing has been ordered. The older handoff's exact STM32L031 requirement is therefore superseded. Use bare MCU, IMU, voltage regulator and driver ICs on our own main PCB. Eliminate the I/O expander and all main-board evaluation/carrier modules. Remote ToF and cliff boards are the sensor exceptions used below.

## Main PCB baseline

Quantities are installed quantities for one robot, not quantities including assembly spares.

| Function | Selected component | Qty | Implementation |
|---|---|---:|---|
| Controller | STM32G071RBT6 | 1 | LQFP64, 128 KB flash and 36 KB RAM; solder directly to main PCB |
| IMU | LSM6DSOXTR | 1 | Bare LGA14 device, I2C and interrupt, local decoupling |
| Left/right wheel drivers | DRV8876PWPR | 2 | HTSSOP16 with exposed thermal pad; individual current feedback and hardware current regulation |
| Pump driver | DRV8876PWPR | 1 | Reuse the same driver circuit for the brushed pump, operated in one direction; adds current feedback without a separate MOSFET/flyback design |
| Logic supply | TPS54302DDCR | 1 | Bare switching-regulator IC, configured for 3.3 V, with external inductor, capacitors, feedback divider and bootstrap capacitor |
| Programming | SWD connector and reset circuit | 1 set | External ST-Link is a programming tool; no development board installed in robot |
| Debug | 3.3 V UART header | 1 | External USB-to-UART tool, if needed |
| Safety and protection | Discrete interface, latch/gating, fuse, polarity and transient protection | 1 set | Exact electrical BOM finalized with schematic; default motors and pump off at startup/reset |

The third driver is a design choice for consistent circuits and pump diagnostics, not a requirement to reverse the pump. Driver prices checked at DigiKey were $1.95 each in single quantities. The advertised 3.5 A rating is peak capability, not guaranteed continuous PCB current. Thermal-pad soldering and copper area are required.

Sources: [STM32 datasheet](https://www.st.com/resource/en/datasheet/stm32g071rb.pdf), [IMU datasheet](https://www.st.com/resource/en/datasheet/lsm6dsox.pdf), [driver specifications](https://www.ti.com/product/DRV8876/part-details/DRV8876PWPR), [driver at DigiKey](https://www.digikey.com/en/products/detail/texas-instruments/DRV8876PWPR/10270191), [buck specifications](https://www.ti.com/product/TPS54302/part-details/TPS54302DDCR).

DigiKey ordering references: [STM32G071RBT6](https://www.digikey.com/en/products/detail/stmicroelectronics/STM32G071RBT6/9749146), [TPS54302DDCR](https://www.digikey.com/en/products/detail/texas-instruments/TPS54302DDCR/6572466). Choose cut tape for small quantities. Component selection does not establish assembler inventory or a final delivered price.

### Power architecture

Protected 3S battery → main fuse and master switch → protected battery bus. This bus supplies all three motor drivers and the 3.3 V buck. A fully charged 3S pack reaches 12.6 V; it is not a regulated 12 V source. Verify motor/pump operation at maximum pack voltage and constrain drive commands as required.

Supply the MCU, IMU, encoders and remote sensor-board inputs at 3.3 V. No separate 5 V rail is needed for this component baseline. The buck's nominal 3 A capability provides headroom; it is not the expected logic consumption. Establish an actual worst-case load budget, including simultaneous ToF peaks and cliff emitters, before sizing the inductor/capacitors.

Keep motor current loops away from the IMU and analog sensing. Use a continuous ground reference with deliberate placement and return paths, local driver bulk/ceramic capacitors, and motor-lead noise suppression. Start with a four-layer PCB for routing and ground integrity; size and mounting holes follow placement and thermal review.

### Peripheral allocation to reserve

| Function | Reservation |
|---|---|
| Wheel encoders | TIM2 CH1/CH2 and TIM3 CH1/CH2; four pins |
| Wheel commands | Two PWM channels on a different timer, plus direction pins |
| Pump command | Another PWM channel; direction may be fixed in hardware |
| Motor feedback | Three ADC current inputs and three fault inputs |
| Other analog inputs | Two cliff inputs and one battery-voltage input |
| Sensors | Two I2C buses if pin placement permits: local IMU and remote ToF |
| ToF reset/addressing | Three dedicated XSHUT controls |
| Safety/user interface | Two bumper inputs, start input, safety status/rearm, status LEDs |
| Service | SWD, reset, UART and spare GPIO |

TIM2 and TIM3 explicitly support quadrature decoding in ST's datasheet. This is a peripheral budget, not a validated physical pin assignment. Check alternate functions, ADC channels and debug pin preservation together before wiring the schematic. No expander is planned.

## Drivetrain revision

Select two **Cytron SPG30E-GR131, with encoder, 131:1** as the lower-cost V2 baseline. Manufacturer price is US$19 each before shipping/tax. Published specifications: 12 V, 76 rpm unloaded, 60 rpm rated-load speed, 5 kgf·cm rated torque, 0.4 A rated current and 1.2 A stall current. The body is 37 mm diameter and shaft is 6 mm D-shaped, 15 mm long. Encoder supply is 3.3–5 V. [Motor source and drawings](https://www.cytron.io/p-12v-37mm-dc-geared-motor-with-encoder-spg30e-gr131).

This reduces motor purchase cost substantially, but increases motor diameter compared with the old 25D choice. It is not evidence that the original motor was mechanically excessive. Final loaded operation still needs a wet-pad traction test. Avoid ordering a similarly named version without its encoder.

| Item | Qty | Revision |
|---|---:|---|
| Cytron SPG30E-GR131 encoder motor | 2 | Replaces Pololu 4866 |
| Cytron HD-BK-SPG metal bracket | 2 individual brackets | Replaces 25D brackets |
| Pololu 1430 black 80 × 10 mm wheels | 1 pair | Replaces 70 × 8 mm wheels |
| Pololu 1999, 6 mm shaft hubs, M3 holes | 1 two-pack | Replaces 4 mm hubs |
| Pololu 953 ball caster | 1 | Retain; redesign pedestal height around 80 mm wheels |

[Bracket and supplied screws](https://www.cytron.io/p-dc-geared-motor-bracket-spg30-spg50), [80 mm wheels](https://www.pololu.com/product/1430), [6 mm hubs](https://www.pololu.com/product/1999), [caster](https://www.pololu.com/product/953).

The 80 mm wheels accept the universal hubs used here. Do not assume the old 70 mm wheels accept this 6 mm hub: the manufacturer's compatibility table excludes that combination. Check hub offset, wheel clearance and screw engagement in the mechanical assembly.

Calculated speed with 80 mm wheels at 60 rpm is approximately 0.251 m/s. Target initial mopping speed is 0.10–0.20 m/s under closed-loop control. This is a design target, not measured performance.

Before final shell release, measure the force required to drag the loaded wet mop over the intended floor. Per-wheel torque requirement is approximately (drag force + mass × acceleration) × wheel radius / 2, with design margin and traction allowance. Compare against rated operating torque, not stall torque. Use adjustable mop pressure so the pad cannot unload the wheels.

## Remote sensors and retained hardware

| Item | Qty | Location / decision |
|---|---:|---|
| Pololu 2490 VL53L0X carrier | 3 | Front center and angled front corners; permitted remote sensor boards |
| Pololu 4201 QTR-HD-01A | 2 | Front underside cliff sensing, height-adjustable mounts |
| Omron SS-01GL2 | 2 | Mechanical bumper switches |
| Adafruit 1150 12 V peristaltic pump | 1 | Rear wet bay; motor driven by third on-board DRV8876 |
| DU-BRO 408 8 oz tank | 1 | Rear wet bay; initial fill 180 mL |
| Tenergy 31013 protected 3S 2600 mAh pack | 1 | Separate dry cradle |
| Tenergy 01281 / TLP-4000 charger | 1 | External, disconnected-pack charging |
| Adafruit 1504 momentary button | 1 | Start/rearm input |
| NKK S1A toggle | 1 | Main battery power switch |
| Omron A165E-S-03U emergency stop | 1 | Replaces earlier A165E-S-02; interface at battery voltage with limited sensing current and translation to logic |

Sensor sources: [ToF board](https://www.pololu.com/product/2490), [cliff board](https://www.pololu.com/product/4201). Feed ToF VIN with 3.3 V so its I2C pull-ups match STM32 logic. XSHUT is not level-shifted: use MCU open-drain low/released operation, with no added 3.3 V pull-up on that signal. Assign distinct sensor addresses after every reset. Check parallel pull-ups and cable capacitance; begin with 100 kHz I2C. Two front cliff sensors do not provide rear-edge coverage; reverse only into verified clear space in the test arena.

The revised emergency-stop model supports microloads; its listed minimum is 5 V/1 mA, so it should not simply be connected to a 3.3 V GPIO pull-up. Use a current-limited battery-voltage sensing loop and a suitable logic interface. Opening the loop must clear a hardware enable latch and disable all three drivers independently of firmware. Releasing the button must not automatically restart motion. Exact interface/latch parts remain schematic work. This is a prototype stop circuit, not a certified safety controller. [Omron ratings](https://www.ia.omron.com/products/family/1104/specification.html), [exact model lineup](https://www.ia.omron.com/products/family/1104/lineup.html).

Retained mechanical dimensions and supplier links are recorded in Mopping_Robot_CAD_Parts_Freeze_v1.md; retain those only for the unchanged parts above. Battery, tank and pump mounts need the full envelopes, not just nominal dimensions. Pump tube diameter can vary; use replaceable tube clamps. Keep the tank and all possible leaks physically separated from electronics.

## Removed from the ordering list

- STM32L031K6T7 and its adapter board.
- MCP23017 and its breakout board.
- Adafruit IMU and buck breakout boards.
- Pololu motor-driver carrier boards.
- Pololu 4866 motors, 2676 brackets, 1997 hubs and 1425 wheels.
- Earlier A165E-S-02 stop-switch selection.

## What is frozen, and what still needs engineering

This revision selects the main ICs and drivetrain as the working V2 baseline. It does not claim a complete order-ready PCB BOM: resistor/capacitor values, buck inductor, protection parts, current-limit settings, latch/interface parts, connector models, test points and assembly spares must come from the completed schematic and its review.

Do the schematic and an initial PCB placement before committing to the V2 enclosure dimensions. Lock board outline, mounting holes, connector exits, tall-component envelopes and thermal clearance from that placement. Then build the V2 CAD around those interfaces and manufacturer drivetrain drawings. Verify motor full axial length, bracket holes and encoder cable exits before freezing track width; a nominal 37 mm diameter alone is insufficient.

Plan stencil/reflow or PCB assembly for the LGA IMU and driver thermal pads. An iron-only assembly plan is unsuitable for those hidden pads. No additional software/plugin or evaluation board is needed to choose these components.

A sensible first hardware order is the motor pair, brackets, wheel/hub set, pump, tank, battery/charger and remote sensors. These enable physical measurements and a temporary traction test. Order the PCB production BOM after schematic review and confirming assembly availability. Prices and stock are snapshots, and a shipping quote has not been obtained.
