# Mopbot main PCB - three-board DigiKey cart review

Created and verified: 11 October 2026 (America/Chicago).

## Confirmed cart and source facts

- [Open the DigiKey cart copy](https://www.digikey.com/short/rn5502n9). Original saved cart Web ID: **377765794**. Name: **Mopbot main - 3 boards plus spares**. Opening the share link creates a separate copy; it does not place an order.
- **53 purchasing lines**; all quantities and manufacturer part numbers agree between the live cart DOM and DigiKey's downloaded CSV. CSV shows **0 backordered pieces on all lines**. All lines show Immediate availability in the live cart.
- **129 populated electrical references per board**, plus one separate F1 fuse holder = **130 purchased pieces per board**. Every populated reference is covered exactly once; every purchase quantity meets the three-board requirement. C40 is DNP. The 32 test-point footprints are bare copper pads, not purchased test-point components. H1-H4 are holes, with hardware supplied separately.
- Current saved PCB has **166 footprints**, and every footprint identifier matches the freshly exported schematic. PCB SHA-256: `e87bf44ba3f7882243dde1002089ff5112ac3028fa41c871f38d2217805302a8`. Source schematic/project hashes are recorded in `source_hashes.json`.
- Component subtotal **$278.44**, estimated tariffs **$44.27**, displayed FedEx Ground estimate **$8.49**, total estimate **$331.20 before sales tax**. Prices/stock/tariffs/shipping can change at checkout. Shipping remains the pre-existing cart selection; no order has been submitted.
- The prior pump/wheels/hubs cart was preserved using DigiKey's New Cart workflow, separate from this electronics cart. Nothing was purchased or sent to another person.

## Proposed purchasing substitutions - review before ordering

These are cart choices, not edits to the saved CAD or confirmed physical qualification.

1. **Q1: DMP3010LK3-13 instead of DMP3007LK3-13.** The exact schematic part is out of stock at DigiKey with no delivery estimate. The selected stock alternative has the same TO252/DPAK gate/drain/source arrangement and fits the existing pad geometry (outer lead centers 4.572 mm versus saved 4.56 mm). Drain/tab = PCB pad 2; gate = pad 1; source = pad 3. Both are P-channel, -30 V. Selected device has 8 mΩ maximum at -10 V and 10.2 mΩ at -4.5 V, versus 7/10 mΩ for the original. At 3 A, the selected -4.5 V figure gives 0.0918 W at the datasheet test temperature; hot resistance will be higher. Its ±20 V gate rating remains above the existing nominal 12 V zener clamp and assumed protected 3S operating range. **Manufacturer marks this older part not recommended for new design (NRND)** and recommends the original DMP3007LK3. It also does not claim the original's built-in gate ESD protection. Treat it as an available first-prototype alternative; retain DMP3007 for the intended long-term BOM when obtainable. Dynamic hot-plug/SOA, actual temperatures and load operation remain bench checks.
2. **R4/R5: YAGEO RT0805BRD0747K5L / RT0805BRD0710K2L.** Panasonic exact R4 listing is non-stock/reel-only and the exact R5 was not found in small quantities. Selected alternatives preserve **47.5 kΩ / 10.2 kΩ, ±0.1%, EIA0805, 0.125 W**, giving the same nominal **3.39412 V** rail. TCR is **±25 ppm/°C**, versus the saved Panasonic ±10 ppm/°C choice. Conservatively adding opposing resistor TCR at 65°C away from 25°C yields **3.32879-3.45996 V** using the existing ±1.5% reference and ±0.1% resistor static corners. This calculation excludes feedback leakage, aging, distribution drop and transients; it is not a measured rail or a new voltage signoff.
3. **Power mating plugs: Phoenix 1792249 rather than unavailable 1757019.** Phoenix explicitly lists 1792249 as a mate for the saved 1757242 header. Same two positions, 5.08 mm interface, tin contacts and 12 A IEC rating. It uses a **90-degree wire exit** and catalog body height about **26 mm**; reserve its envelope in the enclosure design. This is a cable-side choice; PCB headers remain the exact saved part.

Generic previously unassigned capacitors are consolidated to 50 V X7R ±10% EIA0805 types. The critical 22 µF 1210 and 10 µF 2220/1206 MLCCs retain their exact schematic MPNs. The three electrolytic types retain the specified diameters, lead pitches, voltage, low-impedance series and 105°C ratings.

## Mating connectors and mounting baseline

- Phoenix: 10 complete 2-pin screw-terminal plugs for nine installed headers across three boards.
- JST XH: 25 each of 6/4/2-position housings; **150 loose BXH contacts**, covering **96 required contacts** on the main-board cable ends. Housings and contacts are separate parts; prepare compatible **22-26 AWG** wire and an appropriate open-barrel crimp tool. Daughterboard cable-end requirements are not frozen.
- Motor/SWD/UART headers: Harwin M20-106 cable housings (10 six-position, five five-position, five three-position) plus **100 gold M20-1180042 contacts**, covering **60 required contacts**. Manufacturer specifies 0.64 mm square mating pins, 2.54 mm pitch and 3 A/contact, matching the saved Würth header interface. Wire range **22-30 AWG**; use appropriate crimping. These connectors are not keyed: follow the actual pin order. Motor black is a driven motor terminal, not encoder ground.
- Mounting: **16 M3 nylon female/female 10 mm standoffs**, **40 M3×6 mm screws**, **50 M3 insulating washers**. Three boards need 12 standoffs and at least 24 screws. This is a basic mounting baseline; final chassis thickness, screw engagement, connector cable bend room and enclosure height remain CAD checks.
- Cable wire, crimp tooling, solder/paste, cleaning products and a programmer are not part of this component cart; arrange the assembly supplies in the lab before building.

## Scope and accepted prototype limitations

Main boards only, plus authorized mating plugs/mounting hardware. Motors, pump, wheels/hubs, battery/BMS/main power-switch selection and deferred ToF/cliff daughterboard components remain outside this cart. The main PCB's ToF/cliff connector interfaces are included. The user's accepted U5 local copper, driver footprint/paste, C20 bypass detour and silkscreen compromises remain unchanged. The Nucleo/L298N motor test did not qualify the DRV8876 or this assembled PCB. No circuit restoration, CAD edit, order/payment, Git commit/push or external message occurred.

## Saved quantities and exact purchasing parts

| References / purpose | Manufacturer part | DigiKey SKU | Needed for 3 boards | Cart qty | Extended USD |
|---|---|---|---:|---:|---:|
| U1 | LMR51430XFDDCR | 296-LMR51430XFDDCRCT-ND | 3 | 5 | $10.40 |
| U2 | STM32G071RBT6 | 497-18341-ND | 3 | 5 | $21.80 |
| U3 | MMC5983MA | 1267-MMC5983MACT-ND | 3 | 5 | $14.81 |
| U4 | BMI270 | 828-1091-1-ND | 3 | 5 | $18.94 |
| U5 U6 U7 | DRV8876PWPR | 296-53515-1-ND | 9 | 12 | $18.29 |
| U8 | TPS22919DCKR | 296-TPS22919DCKRCT-ND | 3 | 10 | $1.70 |
| C7 C8 C14 C16 C46 | CGA6P1X7R1C226M250AC | 445-5723-1-ND | 15 | 20 | $16.04 |
| C4 C45 | C5750X7R1H106K230KB | 445-3492-1-ND | 6 | 10 | $13.71 |
| C15 C42 | GRM219R71E105KA88D | 490-5899-1-ND | 6 | 20 | $3.04 |
| C10 | CL31B106KLHNFNE | 1276-3102-1-ND | 3 | 5 | $4.80 |
| C2 | EEU-FM1V471 | P12415-ND | 3 | 5 | $5.35 |
| C21 C27 | EEU-FR1V221BJ | 10-EEU-FR1V221BJCT-ND | 6 | 10 | $4.52 |
| C32 | EEU-FR1H101 | P14454-ND | 3 | 5 | $3.55 |
| F1 | 0297003.WXNV | F987-ND | 3 | 10 | $3.19 |
| D1 | BZT52C12-TP | BZT52C12-TPMSCT-ND | 3 | 25 | $2.08 |
| D2 | SMBJ15A | SMBJ15ALFCT-ND | 3 | 10 | $3.01 |
| D3 | APT2012LSECK/J3-PRV | 754-1935-1-ND | 3 | 10 | $3.22 |
| L1 | SRP7050WA-6R8M | 118-SRP7050WA-6R8MCT-ND | 3 | 5 | $5.25 |
| SW1 | KSC223G LFG | 108-KSC223GLFGCT-ND | 3 | 5 | $5.25 |
| J1 J2 J7 | 1757242 | 277-1106-ND | 9 | 12 | $5.47 |
| J3 | 61300511121 | 732-5318-ND | 3 | 5 | $1.25 |
| J4 | 61300311121 | 732-5316-ND | 3 | 5 | $0.65 |
| J5 J6 | 61300611121 | 732-5319-ND | 6 | 10 | $2.83 |
| J8 J9 J12 | B6B-XH-A | 455-B6B-XH-A-ND | 9 | 12 | $2.39 |
| J13 J14 | B4B-XH-A | 455-B4B-XH-A-ND | 6 | 10 | $1.44 |
| J15 J16 J17 | B2B-XH-A | 455-B2B-XH-A-ND | 9 | 12 | $1.04 |
| F1 | 3568 | 36-3568-ND | 3 | 5 | $6.55 |
| Q1 | DMP3010LK3-13 | DMP3010LK3-13DICT-ND | 3 | 5 | $7.25 |
| R4 | RT0805BRD0747K5L | YAG1906CT-ND | 3 | 10 | $0.83 |
| R5 | RT0805BRD0710K2L | YAG4819CT-ND | 3 | 10 | $0.83 |
| R2 R6 R51 R53 R54 | RC0805FR-07100KL | 311-100KCRCT-ND | 15 | 50 | $1.10 |
| R7 | RC0805FR-0713K3L | 311-13.3KCRCT-ND | 3 | 25 | $0.68 |
| R52 | RC0805FR-07100RL | 311-100CRCT-ND | 3 | 25 | $0.64 |
| R1 R3 R8 R49 R12 R13 R14 R15 R16 R17 R19 R20 R21 R22 R23 R24 R26 R28 R29 R30 R31 R34 R35 | RC0805FR-0710KL | 311-10.0KCRCT-ND | 69 | 100 | $1.71 |
| R10 R11 R38 R39 R40 R41 | RC0805FR-074K7L | 311-4.70KCRCT-ND | 18 | 50 | $1.04 |
| R18 R25 | RC0805FR-071K5L | 311-1.50KCRCT-ND | 6 | 25 | $0.64 |
| R9 R32 R27 R33 | RC0805FR-072K2L | 311-2.20KCRCT-ND | 12 | 50 | $1.04 |
| R50 R42 R43 R44 R45 R46 R47 R48 R36 R37 | RC0805FR-071KL | 311-1.00KCRCT-ND | 30 | 100 | $1.71 |
| C1 C5 C6 C9 C11 C12 C13 C41 C17 C18 C19 C20 C22 C24 C25 C26 C28 C30 C31 C33 C35 C36 | CC0805KRX7R9BB104 | 311-1140-1-ND | 66 | 100 | $5.95 |
| C3 C37 C38 C39 C43 C44 | CC0805KRX7R9BB103 | 311-1136-1-ND | 18 | 50 | $2.68 |
| C23 C29 C34 | C0805C223K5RACTU | 399-C0805C223K5RACTUCT-ND | 9 | 50 | $2.54 |
| Mating plug | 1792249 | 277-1040-ND | 9 | 10 | $17.24 |
| Mating housing | XHP-6 | 455-2218-ND | 9 | 25 | $1.96 |
| Mating housing | XHP-4 | 455-2267-ND | 6 | 25 | $1.53 |
| Mating housing | XHP-2 | 455-2266-ND | 9 | 25 | $1.39 |
| Mating contact | BXH-001T-P0.6 | BXH-001T-P0.6-ND | 96 | 150 | $6.35 |
| Mating housing | M20-1060600 | 952-2231-ND | 6 | 10 | $2.38 |
| Mating housing | M20-1060500 | 952-2230-ND | 3 | 5 | $1.20 |
| Mating housing | M20-1060300 | 952-2228-ND | 3 | 5 | $0.75 |
| Mating contact | M20-1180042 | 952-2158-ND | 60 | 100 | $11.39 |
| Mounting | 25510 | 36-25510-ND | 12 | 16 | $9.28 |
| Mounting | 29311 | 36-29311-ND | 24 | 40 | $12.75 |
| Mounting | MFW030A | RPC1552-ND | 24 | 50 | $3.01 |

## Primary selection references

- Manufacturer Q1 drawings/specifications: [selected DMP3010LK3](https://www.diodes.com/assets/Datasheets/products_inactive_data/DMP3010LK3.pdf), [original DMP3007LK3](https://www.diodes.com/assets/Datasheets/DMP3007LK3.pdf).
- [YAGEO R4](https://www.digikey.com/en/products/detail/yageo/RT0805BRD0747K5L/5139354), [YAGEO R5](https://www.digikey.com/en/products/detail/yageo/RT0805BRD0710K2L/1075547); [Panasonic original R4 specification](https://industrial.panasonic.com/ww/products/pt/high-precision-chip-resistors/models/ERA6ARB4752V).
- [Phoenix header compatibility list](https://www.phoenixcontact.com/en-us/products/pcb-header-mstba-25-2-g-508-1757242), [selected stock plug](https://www.digikey.com/en/products/detail/phoenix-contact/1792249/260408).
- [Harwin M20-1060600](https://www.harwin.com/products/M20-1060600), [Harwin M20-1180042](https://www.harwin.com/products/M20-1180042), [JST contact catalog/datasheet links](https://www.digikey.com/en/products/detail/jst-sales-america-inc/BXH-001T-P0-6/7423881).
- [Keystone manufacturer fuse-holder catalog](https://www.keyelco.com/pdfs/Keystone-NPB2010.pdf), [3568 product](https://www.digikey.com/en/products/detail/keystone-electronics/3568/2137306). Saved holder hole pattern is 9.92 × 3.40 mm, four 1.78 mm drills, meeting the drawing's 1.60 mm minimum.
- Exact DigiKey product URLs for every purchased line are preserved in `selected_bom.json` and `cart_verified.json`.

Files: DigiKey supplier CSV (`DigiKey_cart_export.csv`); reusable bulk-entry text (`digikey_bulk_add.txt`); full selected manifest (`selected_bom.json`); source hashes (`source_hashes.json`); saved PCB geometry audit (`saved_pcb_check.json`); cart screenshot (`DigiKey_cart_review.jpg`).
