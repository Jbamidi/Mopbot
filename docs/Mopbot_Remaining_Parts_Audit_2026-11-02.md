# Mopbot remaining-parts audit - 2 November 2026

Scope: one robot. User paused assembly guidance to audit procurement. No purchases, orders, messages, CAD changes or Git actions authorized or performed.

## Confirmed user inventory

### User cart screenshot - 2 November, not an order receipt

Visible rows match intended identities: Adafruit 3317 / 1528-1814-ND qty 3, $44.85; Pololu 4401 / 2183-4401-ND qty 2, $7.50; Panasonic EVQ-P0D07K / P10844S-ND qty 10, $2.93 plus $0.77 estimated tariff; ZF KRE2ANA1BBD / CH932-ND qty 1, $2.54 plus $0.23 estimated tariff; Pololu 953 / 2183-953-ND qty 1, $2.95. Visible merchandise subtotal $60.77 and shown tariff $1.00, hence $61.77 before shipping/tax and any unseen rows/fees. Do not call this a complete checkout total.

Panasonic quantity 10 gives 7 spares for the 3 robot contact roles. Cart display has Immediate for Adafruit/Panasonic/ZF. Pololu rows are supplier shipping; screenshot explicitly identifies the 4401 offer as Marketplace shipped by Pololu, separate shipping may apply. Caster supplier shipping indicated too. User's earlier DigiKey-direct request referred specifically to main switch; the ZF row satisfies that visible cart requirement, not all rows. Matching two insulated 4.8 x 0.8 mm female switch receptacles are not visible. This image does not establish procurement of remaining motor/brackets/battery/charger/tank/wiring/mechanical materials. Candidates present in cart do not authorize CAD alterations or prove purchase/installed substitution.

- One pair Pololu 80 x 10 mm wheels (two wheels); expected selected model 1430, label not newly inspected.
- Two Pololu universal aluminum 6 mm shaft hubs; expected selected model 1999, exact M3-hole variant should be checked before wheel fasteners.
- One Adafruit peristaltic pump; expected selected 12 V product 1150.
- Bare main PCB, stencil and PCB components from final DigiKey cart. Cart is the parts source, not a second separate hardware requirement.
- One Cytron SPG30E-GR131 12 V encoder motor.
- Existing lab equipment: DMM, scope, current-limited supply, waveform generator, microscope, soldering/reflow tools, paste and ST-LINK V2.
- User confirms this robot-parts list is complete and that there are two hubs. No additional purchased robot parts inferred from old proposal records.

## Missing selected robot hardware

| Additional quantity | Item | Purpose / procurement note |
|---|---|---|
| 1 | Cytron SPG30E-GR131 encoder motor | Match existing motor exactly; do not substitute SPG30 without encoder or another gearbox ratio. https://www.cytron.io/p-12v-37mm-dc-geared-motor-with-encoder-spg30e-gr131 |
| 2 | Cytron HD-BK-SPG motor brackets | Selected SPG30/SPG50 compatible bracket. Check included short motor-face screws and chassis fasteners before buying duplicates. https://www.cytron.io/p-dc-geared-motor-bracket-spg30-spg50 |
| 1 | Pololu 953, 1/2-inch metal-ball caster | Selected front support; check included imperial kit fasteners before adding metric screws. https://www.pololu.com/product/953 |
| 3 | Adafruit 3317 VL53L0X breakouts, current QT revision | Left/center/right ranging; no custom ToF daughterboard purchase. https://www.adafruit.com/product/3317 |
| 2 | Pololu 4401 QTRX-HD-01A analog sensors | Cliff sensors; order analog 01A, not RC variant. https://www.pololu.com/product/4401 |
| 3 | NKK GB215AP normally-open contacts | Two bumper contacts and one start/pause contact; one spare optional. These differ from onboard SW1 reset, already in PCB cart. https://www.nkkswitches.eu/pdf/pushbutton_GB2.pdf |
| 1 | Carling V1D1S00B-AZC00-000 maintained main switch | Selected panel and DC-rated switch; compatible insulated 6.35 mm female quick-connects also required, two used. Replacement model must be checked electrically and mechanically. https://www.digikey.com/en/products/detail/carling-technologies/V1D1S00B-AZC00-000/16420744 |
| 1 | Tenergy 31012 protected 3S1P 2200 mAh pack | Selected battery, not needed for first bench bring-up. Preserve initial current-limited bench sequence. https://power.tenergy.com/tenergy-li-ion-10-8v-2200mah-rechargeable-battery-pack-w-pcb-3s1p-23-76wh-4a-rate/ |
| 1 | Tenergy 01211 TLP-2000 external charger | Listed by battery manufacturer at 0.5 A; verify the purchased version, 3S configuration and termination/adapter. Charge disconnected from robot. Manufacturer pack page links compatible charger. |
| 1 | DU-BRO 408, 8 oz / 240 cc tank | Current CAD baseline; specify the 8 oz variant explicitly. Complete cap/stopper/uptake/vent hardware needed. Plain-water use and tank/pump tube fit remain unqualified. https://www.dubro.com/products/fuel-tanks |

Product identity pages checked online 2 November. This audit does not promise current stock, shipping, final price or tested complete-system compatibility.

## Wiring and assembly materials still outside the electronics cart

- Stranded power wiring for pack/switch/PCB and pump; signal wiring for sensors/contacts. Obtain from lab stock where possible. Final gauge, insulation, cut lengths and terminations must match current, routing and connector specifications.
- One insulated polarized battery disconnect pair plus charger-compatible termination/adapter; exact connector family was never frozen. Verify actual battery/charger connectors before ordering adapters.
- Two insulated female 6.35 mm quick-connect terminals for the selected main switch, sized for chosen wire, plus reasonable spares.
- Heat-shrink, cable ties and strain relief; suitable JST XH/Harwin crimp tools or lab access.
- Three six-signal ToF harnesses, two four-signal cliff harnesses and three two-wire contact harnesses. Main-board-side housings/contacts already included in cart. ToF must be wired by signal labels; four-wire QT alone omits independent shutdown. Direct soldered module pigtails avoid unnecessary duplicate module connectors.
- Verify both motors' six-wire cables, length and mating housings. Use supplied harness if compatible; do not buy duplicate headers already in cart.
- One 3.3 V logic USB-UART adapter with USB cable and hookup leads if not available in lab. ST-LINK V2 does not by itself establish a UART interface. SWD leads/USB cable also needed, but programmer already owned.
- Remaining plumbing: tank uptake/vent, pump-to-tank reducer if needed, outlet line and retention. Adafruit currently describes included pump tubing/extensions and warns tube dimensions vary. Inspect and measure existing tubes first; no blind duplicate tubing order. https://www.adafruit.com/product/1150
- One removable microfiber mop pad, nominal 120 x 60 mm carrier area, and hook-and-loop retention; actual thickness/drag to be tested.
- Battery/tank retention bands, foam cushioning, 1 mm closed-cell lid gasket and 3 mm clear cast acrylic stock for the cut lid.
- PETG and print access for chassis, brackets, bumper/flexures, pad carrier and verified coupons. Full chassis is not print-released; preserve latest saved v002 checkpoints and test small coupons first.

## Mechanical fasteners: need, but exact buy quantities not frozen

M2, M2.5 and metal M3 screws, matching nuts/washers and selected spacers are needed beyond the PCB nylon mounting supplies. Use lab stock first. The exported fastener_instances.csv is a CAD instance list from earlier geometry, not a reconciled final shopping BOM; do not bulk-order its counts.

Newest assembly notes supersede the old three-bolt/M3x6 wheel stack: four outer holes per wheel, eight total proposed M3x12 screws with metal washers and printed P43/P44 shims/seats. Proposed engagement is a CAD calculation; physically check wheel/hub/seating/thread depth before finalizing these screws. Do not substitute older M3x6/M3x10 advice from baseline JSON. Caster kit screw-head fit also remains unresolved.

## Already covered: avoid duplicate purchases

Final 53-line DigiKey cart (2026-10-12-three-boards) includes all main-board populated parts, three H-bridges per board, MCU, onboard BMI270/MMC5983MA, regulator, reset switch, fuse holders and 3 A fuses. It also includes Phoenix 1792249 mating plugs, JST XH housings/contacts, Harwin motor/debug housings/contacts, nylon PCB standoffs, M3x6 nylon screws and nylon washers. User reports ordering this final cart; verify bags/counts if a shortage appears. C40 remains DNP. R7=18 kOhm is not required for the chosen original-divider bench baseline. No additional L298N, Nucleo, IMU breakout, custom sensor daughterboards, external arming circuit or purchased bumper coil spring is needed by the current plan.

## Review basis and limits

### DigiKey 3S battery search - 2 November (candidates only)

- Direct DigiKey-stock option found: GlobTek BL5000C21703S1PFTM104IBC1NN, DK 1939-BL5000C21703S1PFTM104IBC1NN-ND, $77.61, approximately 35 listed in stock. https://www.digikey.com/en/products/detail/globtek-inc/BL5000C21703S1PFTM104IBC1NN/22531443 . Manufacturer confirms 3S1P, 10.8 V nominal, 5 Ah, protection circuit, maximum continuous discharge 5 A. 75 x 68 x 31 mm exceeds historical 80 x 65 x 30 mm reservation in width/thickness; actual tray redesign/fit required, not a drop-in. Four-position Mini-Fit Jr interface P+/P-/SCL/SDA. Smart-pack charging requirements and matched charger/mating connector remain unverified; do not assume Tenergy charger applies. Manufacturer https://www.globtek.com/_0/BL5000C21703S1PFTM104IBC1NN/o and https://spec.globtek.info/spec/pdf/BL5000C21703S1PFTM104IBC1NN . PDF reports 5 A discharge; subsequent network timeouts prevented completing charging-interface review.
- Lower-price Marketplace candidate: Dantona L111A26-3-2-2WX, DK 3145-L111A26-3-2-2WX-ND, $27.54, 200 listed; ships from Dantona, not DigiKey warehouse. https://www.digikey.com/en/products/detail/dantona-industries/L111A26-3-2-2WX/13692719 . 3S1P, 11.1 V, 2.6 Ah; manufacturer family sheet states PCB protected. Maximum continuous discharge, protection trip parameters and matched charger/connector not established. Product width is internally inconsistent: 0.07 inch text vs 17.8 mm on DK; do not freeze fit from that typo. Not recommended for checkout until ratings/charging are resolved. Manufacturer https://dantona.com/products/l111a26-3-2-2wx/ and family sheet https://legacy.dantona.com/pdf/Li-Ion_packs_1014.pdf .
- No replacement selected, ordered, or tested. Original Tenergy31012 remains mechanical/procurement baseline. All 3S choices still need measured regulator startup behavior with original R6/R7 and staged bench-first bring-up.

### Lower-cost switch candidates researched 2 November (not selected or purchased)

- **DigiKey-direct main-switch candidate, preferred for user's shipping constraint:** ZF KRE2ANA1BBD, DigiKey CH932-ND, https://www.digikey.com/en/products/detail/zf-electronics/KRE2ANA1BBD/2027281 . Direct-stock listing checked 2 November: 5,630 in stock, single-unit $2.54; product offer has normal DigiKey stock rather than supplier Marketplace shipping. Do not confuse site-wide Marketplace promotional text with this offer. Manufacturer drawing rev K https://switches-sensors.zf.com/de/wp-content/uploads/sites/7/2024/09/kre2ana1bbd.Rev_.K.pdf specifies 16 A at 12 V DC and 6 A at 28 V DC (use manufacturer over conflicting distributor DC summary), maintained SPST, IP65 capable, 4.8 x 0.8 mm quick-connect tabs. Suitable electrical candidate for nominal 3S/3 A fused application; actual inrush remains unqualified. Requires TWO matching insulated 0.187-inch/4.8 mm female receptacles, not prior 6.35 mm ones. Cutout is 19.4 x 13 mm for 0.75-1.5 mm panel or 19.8 x 13 mm for 1.5-2.5 mm panel, with manufacturer tolerances/radii. Original 3 mm Carling panel is unsuitable without local thickness/mounting redesign; no CAD edit authorized/performed. Proposed only, not accepted/ordered. Qty 1. Three proposed Panasonic contacts plus this switch totals $3.56 before tax/shipping; five contacts plus switch $4.24.

- NKK GB215AP alternative: Panasonic EVQ-P0D07K / DigiKey P10844S-ND, $0.34 each in single quantities, listed in stock. Through-hole, normally-open momentary SPST; 6.2 x 6.2 x 7.45 mm, 1.3 N, 0.5 mm maximum pretravel and 0.2 mm minimum overtravel. Manufacturer rating 10 uA at 2 V DC through 50 mA at 30 V DC supports the existing approximately 0.34 mA/3.39 V contact interface. This is an electrical candidate, not mechanical drop-in: existing NKK carriers/caps/follower travel/hard stops require reevaluation. Do not assume existing 0.8-0.9 mm actuation safe. Mount/support switch and strain-relieve wires; no main PCB pad substitution or CAD edit authorized. Buy 3 required, 5 with 2 optional spares.
  - https://industry.panasonic.com/global/en/products/control/switch/light-touch/number/evqp0d07k
  - https://www.digikey.com/en/products/detail/panasonic-electronic-components/EVQ-P0D07K/286331
- Carling alternative: Switch Components SRB1-1A-DC-1-NN; Waytek 44123 listed $5.30 each (minimum 1), RS 74355611 search listing $4.96 (live fetch failed). Manufacturer confirms maintained two-terminal SPST, 21 A at 14 V DC / 10 A at 28 V DC, 6.35 mm quick connects, IP56, nominal cutout 36.6 x 21.2 mm with actual panel-thickness-dependent drawing to be followed. Electrical candidate for 3S pack/3 A fused circuit; input inrush remains unqualified. Not a guaranteed fit in the original Carling 36.83 x 21.08 mm panel; dry-fit revised coupon before print. Lower sealing rating than original IP66/IP68. Does not require a main PCB circuit change; connects through J2 after actual terminal continuity verification. Buy 1.
  - https://www.switchcomp.com/switches/rocker-switch/SRB1-1A-DC-1-NN
  - https://www.waytekwire.com/product/switch-components-SRB1-1A-DC-1-NN-Rectangle-rocker-switch
- Estimated 3 Panasonic contacts + 1 Waytek rocker = $6.32 before shipping/tax. With 5 contacts, $7.00. Shipping across two suppliers may outweigh some savings. Prices/stock provisional.
- Rejected Adafruit 3221 and 3307 as main power substitutes: vendor recommends only 1 A at 24 V or 1-2 A respectively, insufficient basis for this whole-board main-switch role. AC-only markings are not a verified DC switching rating.
- No candidate acceptance, order, cart mutation, CAD change or physical validation recorded.

Reviewed current bring-up/firmware/placement records, relevant running-handoff procurement and external-interface history (Appendices N-T), final cart CSV/review/selected BOM, mechanical parts baseline, CAD handoff and v002 assembly/printing notes, checkpoint records and exported fastener list. Historical selections are not receipts. Newer official wheel/hub corrections and current NKK/Carling choices supersede old geometry and Adafruit 1479/Omron switch proposals. No native CAD session resumed or print release inferred.

Priority: matching second motor; brackets/caster; three ToF plus two cliff modules and three contacts; main switch/wiring; tank/plumbing; battery/charger for later mobile tests; fit-dependent mechanical materials/fasteners. Borrow common tools and consumables where available. Initial bare-board assembly and current-limited bench power do not require purchasing every robot subsystem first.
