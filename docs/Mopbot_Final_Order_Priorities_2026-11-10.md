# Mopbot final-order priorities — 10 November 2026

Scope: one working robot plus modest repair/demo spares. User says today is the last ordering day and provides screenshots of already purchased items. This is a recommendation, not a cart/order or verified shipping commitment. No CAD, purchases or external messages performed. Counts below are recommended quantities, not inferred physical stock.

## Already covered — do not automatically buy again

- User's new screenshots list Tenergy31012 10.8V2200mAh protected3S pack qty1; DU-BRO fuel tank qty1 (size/part not visible, so do not assert408); Cytron SPG30E-GR131 qty2 and SPG30 mounting brackets qty4. Earlier own-inventory record listed a motor too; do not infer exact total beyond the new reported purchase.
- Existing project records identify Pololu1430 wheels(pair),1999 hubs(two) and Adafruit1150 pump. Do not duplicate unless deliberately buying a spare.
- Three Adafruit3317 ToFs and two Pololu4401 cliff modules have been physically tested individually. PanasonicEVQ-P0D07K switches are bought/in use; prior cart listed10, but actual remaining loose count is not newly confirmed.
- The original three-board DigiKey CSV includes all main-board components, mating Phoenix1757242/1792249 interfaces, JSTXH housings/contacts, Harwin housings/contacts, five3A MINI fuses, nylon PCB mounting supplies and some passive/IC overage. Several assembly/repair attempts have consumed unknown quantities. Check remaining bags; do not assume original ordered quantities equal remaining spares.
- ZF KRE2ANA1BBD main switch and Pololu953 caster appeared in the November2 cart, but the current attachments do not prove delivery. Ask/check before duplication. Charger/crimp-tool ownership and budget are pending clarification; proceed with conditional list below.

## Priority1: completion items to order if absent

| Qty | Item / selection | Notes |
|---:|---|---|
| 1 | Tenergy01281 TLP-4000 1A Li-ion charger | Manufacturer lists it as compatible with31012. Current product page is accessible, lists$29.99/in stock; check actual delivery at checkout. Select3S/11.1V mode for this pack; charging handled separately from robot. Existing01211 TLP-2000 0.5A is also manufacturer-listed, but its linked sales page currently404s. Do not replace an already owned compatible01211 merely to buy01281. |
| 2 matched pairs | AMASS XT30U-M / XT30U-F, preferably insulated18AWG pigtails | Recommended external battery/service disconnect family if none already selected; one working pair plus spare/adapter stock. Pack is supplied bare-leaded per manufacturer. Battery/charger mating interface must be checked; an XT30 pair alone is not a matched charger adapter. No charger modification implied. |
| 2m red +2m black | 18AWG stranded copper power wire | For short battery/switch/main-power harnesses at existing3A fuse/4A-pack envelope; verify actual route, terminals and assembly. Do not use tiny signal jumpers for these paths. |
| 1m red +1m black | 22AWG stranded copper | Pump/auxiliary short harness stock; keep actual load/termination ratings in view. Existing1792249 plug can terminate J7 without a new PCB connector. |
| 2–3m per color,6 colors | 26AWG stranded hookup wire | Sensor/contact harnesses; choose insulation diameter fitting the purchased crimp contacts. Enough for harness construction, routing slack and mistakes, not final cut lengths. |
| 1 | Small open-barrel crimper if lab lacks one | EngineerPA-09 is a practical candidate; manufacturer compatibility chart lists JSTBXH-001T-P0.6. Use an appropriate die/process for Harwin contacts too and verify sample crimps. Borrow lab tooling before paying for a duplicate. |
| 1 kit each | Heat-shrink; cable ties; tie anchors/strain relief; hook-and-loop straps | Insulate joints, retain battery/tank and secure harnesses. Match heat-shrink diameters to actual wire/connectors. |
| 10 | Insulated female4.8x0.8mm quick-connect receptacles, sized for18AWG | Only if using ZFKRE2ANA1BBD:2used, extras for rework. It does NOT take originalCarling6.35mm terminals. If another main switch is actually owned, match its tabs instead. |
| 1 if absent | ZFKRE2ANA1BBD maintained DC main-power switch | Already in earlier cart. Manufacturer16A12VDC,4.8x0.8mm tabs. Actual panel cutout/thickness differs from old CarlingCAD; check mounting before printing, no automatic CAD edit. |
| 1 if absent | Pololu953 half-inch metal-ball caster | Earlier cart item; includes spacers and #2-56 screws/nuts. Actual chassis/head clearance and robot support load remain physical checks. |
| 1 if unavailable in lab | Adafruit5335 CP2102N Friend plus USB-C data cable |3.3V UART logging for integration; connectTX/RX/GND only to customJ4, leave adapter5V disconnected. ST-LINK debugging does not substitute for a separate UART interface. |

## Priority2: wet-side and mechanical supplies

| Qty | Item | Selection boundary |
|---:|---|---|
| 1m | Adafruit3659 silicone tubing, or correctly dimensioned tubing matching delivered pump | Current listing2.5mmID/4.7mmOD; existing1150 pump already includes tube and two0.5m extensions. Verify delivered dimensions; extra tube is spare/routing stock, not proof tank fit. |
| 2–4 each after measuring | Small barbed straight connectors/reducers; matching tube retainers/clamps | Must match actual tank fittings and tube IDs. Nominal2mm/2.5mm/3mm/1/8in values are not interchangeable. No exact reducer SKU is justified without dimensions. Measure these before today's order if lab has no fitting assortment. |
| 1 if missing | Tank stopper/cap/uptake/vent hardware matching the purchased DU-BRO tank | Check what the tank kit includes; avoid a duplicate whole tank. Water-use/leak/vent performance unqualified. |
| 2–3 pads | Microfiber mop cloth/pads plus hook-and-loop retention | Final pad size and wet drag must fit actual carrier. Buy washable cuttable material rather than a proprietary replacement requiring another mechanism. |
| 1 sheet | Closed-cell gasket/foam about1mm thick | Lid gasket/cushioning stock, not a waterproofing qualification. |
| 1 sheet if lab cannot supply |3mm clear cast acrylic, at least300x300mm | Stock allowance, not a final lid-cut template. ExistingCAD is unfinished and hardware substitutions affect fit. |
| 1 spool if lab cannot supply | UnfilledPETG,1kg | Proposed print material; no full chassis print release. Check printer filament diameter; use verified coupons first. |
| 1 assortment | MetalM2/M2.5/M3 screws,nuts,flatwashers | IncludeM2x12 andM2.5x10/12 plusM3 lengths4/6/10/12/16/20/25/30mm. ExistingPCB nylon hardware does not cover structural joints. These are flexible prototype stocks, not a reconciled final mechanicalBOM. |
| 6 each if absent | M3x40 andM3x60 screws, with nuts/washers | Long lengths appear in saved mechanical instance list; buy small reserve only. Actual stack/protrusion and changed switch/panel mounts still require fit checks. |
| 10 | M3x12 metal screws,pluswashers | Reserve for latest proposed wheel/hub stack:8used across2wheels. Dry-fit thread engagement and wheel clearance; do not replace blindly with olderM3x6 advice. May already be in the assortment above. |

Do not buy springs, additional DC drivers, Nucleo boards or new custom sensor daughterboards for the present architecture. Do not buy a larger battery or change pump/motor models solely as an unreviewed spare substitution.

## Priority3: repair/demo spare stock targets

These are **loose usable spares to have remaining**, not automatic additional quantities. Order only the shortfall after checking bags and known damaged parts. Do not count suspect salvaged BoardC parts as known-good stock.

| Loose spare target | Exact part | Package / selection |
|---:|---|---|
| 2 | STM32G071RBT6 | LQFP64, exact existing MCU; noF103/F401 substitution |
| 3 | DRV8876PWPR | HTSSOP16 exposed pad, exactPWPpackage |
| 2 | LMR51430XFDDCR |6pinDDC, exact500kHzFPWM variant |
| 2 | DMP3010LK3-13 | TO252, existing orderedQ1 candidate; do not silently substitute schematicDMP3007 or changeCAD |
| 1 | SRP7050WA-6R8M |6.8uH, exact existing inductor |
| 2 | TPS22919DCKR | SC70-6 sensor switch |
| 5 |0297003.WXNV |3A32V MINI fuse, existing fuse type |
| 2 each | SMBJ15A;BZT52C12-TP | SMBTVS/SOD123Zener, exact installed circuit types |
| 1 | Adafruit3317 VL53L0X module | Spare complete external ToF; prioritize over unnecessary extraMCUboard if allICspares already covered |
| 1–2 | Pololu4401 QTRX-HD-01A | Spare analog cliff module, notRCvariant |
| 5 usable total | EVQ-P0D07K | Since10were in earliercart, likely no new order needed after counting3used |
| optional1 | Adafruit1150 pump | Only if budget supports a complete wet-side spare; correct12V model |
| optional1 each | BMI270;MMC5983MA | Only if no known-good loose sensorICs remain or a secondmainboard assembly is planned |

Package/variant choices come from saved ordered CSV, not generic family names. No claim of current distributor stock for these semiconductor rows; select exactMPN and confirm arrival before deadline at checkout.

## Cheap passive/connector top-ups — only if stock is low

| Spare target | Value / package | Ordered MPNs |
|---:|---|---|
| 25 each |10kOhm and1kOhm,±1%,1/8W,0805 | RC0805FR-0710KL;RC0805FR-071KL |
| 10 each |100k/4.7k/2.2k/1.5k/13.3kOhm and100Ohm,±1%,1/8W,0805 | RC0805FR-07100KL;RC0805FR-074K7L;RC0805FR-072K2L;RC0805FR-071K5L;RC0805FR-0713K3L;RC0805FR-07100RL |
| 5 each |47.5kOhm and10.2kOhm,±0.1%,1/8W,0805 | RT0805BRD0747K5L;RT0805BRD0710K2L |
| 25 |100nF,±10%,50V,X7R,0805 | CC0805KRX7R9BB104 |
| 10 each |10nF and22nF,±10%,50V,X7R,0805 | CC0805KRX7R9BB103;C0805C223K5RACTU |
| 3 |22uF,±20%,16V,X7R,1210 | CGA6P1X7R1C226M250AC |
| 2 |10uF,±10%,50V,X7R,2220 | C5750X7R1H106K230KB |
| 2 each |1uF25V0805;10uF35V1206,±10%,X7R | GRM219R71E105KA88D;CL31B106KLHNFNE |
| 1 each |470uF35V;220uF35V;100uF50V,±20%radial | EEU-FM1V471;EEU-FR1V221BJ;EEU-FR1H101; retain original diameter/pitch |
| 50–100 loose | JSTXH female contacts | BXH-001T-P0.6; originalorder120beforeusage |
| 30–50 loose | Harwin2.54mm female contacts | M20-1180042; originalorder75beforeusage |
| 3 each loose | XHP-2;XHP-4;XHP-6 housings | Originalorder10eachbeforeusage |
| 3 loose | Harwin1x6female housing | M20-1060600; originalorder10, now also needed on3ToFs besides2motors |
| 2 loose | Phoenix2pinmatingplug |1792249; originalorder10, neededJ1/J2/J7 |

KeepC40DNP; do not order an18kR7 substitution for the original100k/13.3k divider. Existing large orders probably cover many smallpassives, so charger/wiring/consumables and criticalICshortfalls take priority over this optionaltable.

## Practical order sequence

1. Verify charger/main-switch/caster/tool ownership and checkout arrival. Buy missing charger and final wiring/termination materials first.
2. Count usable MCU/buck/driver/Q1 spares after damaged-board work; top up to target.
3. Add one spareToF and one/two sparecliffs if budget allows; then tubing and mechanical supplies unavailable in lab.
4. Leave expensive duplicate motor/pump/battery/wheels/tank off the defaultorder;4motorbracketsalreadyreported is ample for one robot. A complete sparepump is optional, not a missing requiredpump.

## Sources checked

- User purchase screenshots and current physical test history.
- `procurement/2026-10-12-three-boards/DigiKey_cart_export.csv`; `docs/Mopbot_Remaining_Parts_Audit_2026-11-02.md`; mechanicalassemblyguide and instanceCSV. EarlierauditNKK/Carlingproposals are superseded for purchasedPanasoniccontacts and conditionalZFswitchselection. RawCADfastenercounts are not finalpurchasecounts.
- Batteryandcharger: https://power.tenergy.com/tenergy-li-ion-10-8v-2200mah-rechargeable-battery-pack-w-pcb-3s1p-23-76wh-4a-rate/ ; https://power.tenergy.com/tenergy-tlp-4000-universal-1a-smart-charger-for-li-ion-polymer-battery-pack-3-7v-14-8v-1-4-cell/
- ZF switchtabs/DCrating: https://switches-sensors.zf.com/de/wp-content/uploads/sites/7/2024/09/kre2ana1bbd.Rev_.K.pdf
- Crimpercompatibility: https://www.engineertools-jp.com/nl/_files/ugd/104650_d0f165fa6193478890e7f27fffed5ab8.pdf
- Pump/tube: https://www.adafruit.com/product/1150 ; https://www.adafruit.com/product/3659
- UART: https://www.adafruit.com/product/5335
- Caster: https://www.pololu.com/product/953
- Sparefamilies: https://www.ti.com/product/DRV8876 ; https://www.ti.com/product/LMR51430 ; https://www.st.com/en/microcontrollers-microprocessors/stm32g071rb.html

Online information is a planning check; no checkout/shipping promise. No component inventory was physically counted by the assistant.
