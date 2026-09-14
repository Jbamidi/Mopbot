# Mopping robot — CAD parts baseline, revision 1

Date: 2026-09-14. Selected for the first mechanical CAD model. This is a component-selection baseline, not a fabrication release or proof of fit. No orders have been placed by the assistant. Quantities are TOTALS required; subtract items already purchased. Synced sources remain unchanged.

## Decisions

- Retain STM32L031K6T7, Pololu 4866 motors, 70 mm wheels, two DRV8876 carriers, and the selected Adafruit regulator/expander/IMU modules.
- Select a Tenergy 31013 protected battery and supported TLP-4000 charger; external charging with pack disconnected from robot.
- Select Adafruit 1150 pump and a NEW DU-BRO 408 8 oz (240 cc) tank dedicated to plain water. First operating fill target: 180 mL, leaving air space. This replaces the earlier generic 250 mL reservoir.
- Select three front ToF sensors and two downward front cliff sensors. Two front sensors do not establish rear cliff protection: limit reverse recovery to known-clear space in the bounded test arena; validate floor response and stopping distance.
- Keep wet tank/pump in rear compartment, battery/electronics in dry compartment, separated by a physical wall. Do not stack water above electronics.
- Passive removable rear mop plate, approximately 120 x 60 mm to start. Cloth wraps around and is mechanically clamped to the plate; no special proprietary mop refill geometry is required.
- Purchased metal motor brackets and purchased caster; PETG chassis, sensor brackets, tank/battery cradles, bumper sections, and mop holder.
- Start CAD with a 200 mm outside-diameter target and approximately 140 mm body-height allowance, excluding projecting switches. These are adjustable DESIGN TARGETS, not a checked fit. Do not preserve the earlier render's apparent height at the expense of real component space.
- MK4 build volume is 250 x 210 x 220 mm. Keep individual flat parts within about 200 x 200 mm so there is some bed margin; divide bumper into sections and use separate decks. Check skirt/brim and slicer placement. Printer source: https://help.prusa3d.com/article/faq-frequently-asked-questions_1932?product=xl

## Purchased-part baseline

| Part | Total quantity | Dimension / CAD rule | Source / order link |
|---|---:|---|---|
| Pololu 4866, 75:1 MP 12 V gearmotor with encoder | 2 | 25D x 69L product envelope; import full shaft/encoder drawing before mounting | https://www.pololu.com/product/4866 |
| Pololu 1425, 70 x 8 mm black wheels | 1 pair | Wheel diameter 70 mm, tread width 8 mm; use hub mounting pattern | https://www.digikey.com/en/products/detail/pololu/1425/10449813 |
| Pololu 1997, 4 mm shaft hubs with M3 holes | 1 two-pack | Required connection between 4 mm motor shafts and wheels; retain hub offset in CAD | https://www.digikey.com/en/products/detail/pololu/1997/10449886 |
| Pololu 2676, 25D metal brackets | 1 pair | Use purchased bracket geometry and supplied motor screws | https://www.digikey.com/en/products/detail/pololu/2676/10449897 |
| Pololu 953, 1/2-inch metal-ball caster | 1 | Nominal unspaced height 0.53 inch = 13.46 mm; use actual dimension drawing because page summaries differ. Printed height-adjustment pedestal | https://www.pololu.com/product/953 |
| Tenergy 31013 protected 3S Li-ion pack | 1 | Published 71 x 55 x 20 mm; 11.1 V, 2600 mAh, 5 A continuous. Reserve 80 x 65 x 28 mm cradle space plus a separate lead/connector exit; straps, no rigid squeeze fit | https://power.tenergy.com/at-tenergy-li-ion-11-1v-2600mah-rechargeable-battery-pack-w-pcb-3s1p-28-86wh-5a-rate/ |
| Tenergy 01281 / TLP-4000 charger | 1 | External accessory, supported by pack supplier. Set to 11.1 V / 3S, 1 A. Stock connection is clips; provide insulated matching battery adapter before routine use | https://power.tenergy.com/tenergy-tlp-4000-universal-1a-smart-charger-for-li-ion-polymer-battery-pack-3-7v-14-8v-1-4-cell/ |
| Adafruit 1150, 12 V peristaltic pump | 1 | Published 72 mm total length, motor diameter 27 mm; flange holes 2.7 mm diameter on 50 mm centers. These do NOT describe the entire pump-head envelope. Reserve 90 x 65 x 65 mm initially and verify head/tube exits before releasing bracket | https://www.digikey.com/en/products/detail/adafruit-industries-llc/1150/5638299 |
| DU-BRO 408, 8 oz / 240 cc tank kit | 1 | Published L x W x H: 123.83 x 58.74 x 49.21 mm. Add cradle clearance and tubing/service clearance beyond the tank. Select the 8 oz variant explicitly | https://www.dubro.com/products/fuel-tanks |
| Pololu 2490, VL53L0X carriers | 3 | Front center and two angled front corners; fixed brackets behind unobstructed bumper openings. Existing cart had one; two more needed for final assembly | https://www.digikey.com/en/products/detail/pololu/2490/10451116 |
| Pololu 4201, QTR-HD-01A analog cliff sensors | 2 | 5 x 20 x 3.9 mm. Adjustable bracket; initial optical-face-to-floor target 5 mm. Do not confuse sensor face with PCB underside | https://www.pololu.com/product/4201 |
| Adafruit 4438, LSM6DSOX IMU | 1 | Rigid dry mounting near center of rotation; import board drawing including connector clearance | https://www.digikey.com/en/products/detail/adafruit-industries-llc/4438/11497501 |
| Omron/Aratas SS-01GL2 roller-lever microswitch | 2 | Low-current bumper sensing; use exact roller-lever model drawing, not a generic microswitch. Slotted mount for trigger adjustment | https://www.digikey.com/en/products/detail/omron-electronics-inc-emc-div/SS-01GL2/369849 |
| Omron A165E-S-02 emergency-stop assembly | 1 | 16 mm mounting family, two NC contacts, twist release; import panel-cutout drawing and under-panel contact-block envelope. Hardware disable-loop input | https://www.digikey.com/en/products/detail/omron-automation-and-safety/A165E-S-02/456234 |
| Adafruit 1504 green momentary start button | 1 | 16 mm panel-mount family; match actual thread, nut and terminal envelope | https://www.adafruit.com/product/1504 |
| NKK S1A master toggle | 1 | 12.5 mm nominal panel cutout; provide room for terminals and nut. Manufacturer specifies 20 A at 30 V DC resistive; system transient/load review still required | https://www.digikey.com/en/products/detail/nkk-switches/S1A/1049381 |

Battery is built to order. Tenergy's general policy states 3–7 business days assembly lead time, additional to processing/shipping; this is not a confirmed dispatch date for this order. Source: https://power.tenergy.com/your-order/

Pump dimensional and tubing source: https://www.adafruit.com/product/1150 . Cliff dimensional source: https://www.pololu.com/product/4201 . Switch rating source: https://www.nkkswitches.com/pdf/Toggles.pdf . Motor/wheel/hub/bracket drawings are available from each Pololu product's Resources tab.

## Fluid connections

- Use the pump's included tubing and couplers for the first build. Adafruit notes that delivered tube size has varied; nominal 2 mm ID / 4 mm OD is not a guaranteed dimension. Do not order fixed-size extra barbs or finalize sealed pass-through bores until measuring it.
- Tank pickup line -> pump inlet -> single outlet fixed against/just above the leading part of the rear mop cloth.
- Tank kit vent line rises above the maximum fill level and terminates in the wet compartment's upper vent area; do not close it during pumping. Fill line is plugged during operation. Keep all hose ends and possible leakage away from dry bay.
- Use a new tank only, assembled with its included stopper and pickup hardware. Plain-water use is a project adaptation of a hobby fuel tank, not a manufacturer water-system certification. Bench-check seals, pickup, venting, tube fit and slosh before mounting near electronics.
- CAD uses an open tube-routing slot with a replaceable clamp/insert at the wet-to-base transition. This permits final tube-size adjustment without reprinting the whole chassis.
- Optional spare: Adafruit 3659 tubing, 1 m, only after checking supplied tube size: https://www.adafruit.com/product/3659 . It is not required for the first pump test.

## Fasteners and consumables

These can be purchased by exact standard dimensions; final installed counts will come from CAD. Quantities below include spares.

| Item | Order quantity | Baseline |
|---|---:|---|
| PETG | 1 kg | 1.75 mm filament; select Prusa PETG material profile and appropriate build sheet/release practice |
| Brass heat-set inserts | 1 pack of 100 | ruthex RX-M3x5.7. Use that exact insert geometry and a fit coupon before production holes |
| M3 machine screws | 20 each length | M3 x 8, 12 and 16 mm, socket/button head; add nuts and washers, 30 each |
| Small machine screw assortment | 1 pack | M2 and M2.5, 6/8/10 mm, with nuts/washers for sensor brackets and pump's small mounting holes; do not force M3 screws through 2.7 mm pump holes |
| Bumper compression springs | 4 | Initial purchase specification: about 5 mm OD, 10 mm free length, 0.3 mm wire, soft spring rate about 0.1 N/mm. Spring rate/installed preload must be tuned with switch travel. Adjustable seats keep this out of the fixed chassis interface |
| Reusable battery/tank straps | 4 | 10–15 mm wide hook-and-loop straps, approximately 200 mm long; printed strap slots |
| Closed-cell padding | 1 small sheet | Approximately 2 mm thick, for battery and tank cradles |
| Microfiber cloths | 3 | Standard washable cloths; cut/fold to cover approximately 120 x 60 mm plate and mechanically clamp edges |
| Small cable ties and heat shrink | 1 assortment each | Wiring retention and insulation |
| Wire | Lab supply or small spools | 18–20 AWG stranded copper for battery/motor trunk; 24–26 AWG for low-current signals |
| Battery connectors | 2 mating sets | Genuine XT30 cable connectors/pigtails; shrouded socket contacts on pack. Separate keyed charger adapter; verify polarity |

Insert source: https://www.ruthex.de/products/ruthex-gewindeeinsatz-m3-100-stuck-rx-m3x5-7-messing-gewindebuchsen

## Electronics retained and mechanical interfaces

Two Pololu 4036 drivers, Adafruit 4739 5 V buck, 4683 3.3 V buck, 5346 expander, STM32/PA0091 adapter and SN74LVC14 level interface remain the baseline. Carry the previously proposed pump MOSFET stage on the controller PCB. Do not buy an additional pump-driver module just for CAD.

The controller PCB has NOT been laid out. Reserve approximately 120 x 85 x 35 mm as an initial dry electronics allowance, with an adjustable slotted mounting tray; verify all module heights and connectors before freezing it. This allowance may grow. It is not a promised finished board size or fixed hole pattern.

Battery fuse/protection, safety-latch circuit, PCB connectors and exact MCU pin map still need electrical review. They do not block component-envelope CAD. The prior PCB checklist is a proposal, not a validated wiring diagram. The electrical review must revisit driver current limiting, ADC loading, power-up/rearm behavior, and all timer/pin assignments.

## CAD release checks

1. Start from manufacturer geometry for wheels, hubs, brackets, motor shafts and encoders. The motors are transverse, with encoder ends facing inward; rendering artwork is not geometry.
2. Make a low base with two drive wheels and front caster. Mop pressure is adjustable, so the mop does not unintentionally unload the drive wheels. Rear-heavy tank placement requires a center-of-mass check at empty and full fill.
3. Place dry battery close to axle and controller above/forward as envelope checks allow. Rear pump/tank may stack only within their wet compartment. Add tank removal and fill/vent access.
4. Check entire wheel/hub width, not just wheel diameter. Protect cable bend radius and motor encoder endcaps.
5. Keep ToF apertures clear through full bumper travel. Check microswitch pretravel/overtravel and bump-stop geometry. Two front cliff sensors require floor/edge testing before use.
6. Print a small insert/hole/sensor-bracket coupon. Use approximately 0.3 mm per-side removable-part clearance only as a starting value; adjust to measured MK4/PETG results.
7. Check actual battery, tank neck, pump head, tube diameter and switch stack before final shells/brackets. Slotted/strapped interfaces permit progress without inventing precise dimensions.
8. Verify weight/traction, driver heating, starting torque and pad drag on a temporary base. A 20-minute runtime target is plausible from battery capacity but remains a measured requirement, not guaranteed performance.

Next CAD deliverable: component-envelope assembly and motor/caster test base. Then check interference and center of mass before adding final decks, bumper and wet bay covers.
