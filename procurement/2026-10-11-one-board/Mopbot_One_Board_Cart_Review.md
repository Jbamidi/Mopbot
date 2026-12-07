# Mopbot one-board DigiKey cart review

Verified 11 October 2026. User clarified that the goal is **one complete working main board with modest spares**, rather than three populated boards. Actual cart Web ID 377765794, name `Mopbot main - 1 board plus spares`.

[Open the revised cart copy](https://www.digikey.com/short/c49vf838). This supersedes the old three-board share links. Cart-copy links preserve parts, quantities and references; shipping estimates/settings may be recalculated separately.

## Confirmed quantities and cost

All 53 live purchasing lines match the final downloaded DigiKey CSV. Every line has sufficient available stock and zero backorders; all show Immediate. All 129 populated electrical references are covered once, plus the separate fuse holder. All ten schematic sheets and the PCB/project hashes still match the earlier saved-source audit. C40 remains DNP; bare test-point pads require no separate parts.

Parts subtotal **$115.72**; tariff estimate **$18.48**; USPS Ground Advantage estimate **$4.99**; total **$139.19 before sales tax**. Original saved three-board-plus-spares estimate was $331.20: reduction **$192.01**. At the start of this revision the live cart had already been partially reduced to $305.80; the additional reduction from that observed state is $166.61. Prices, tariffs and delivery estimates can change. No order was placed.

## Spare policy

- Two each of buck regulator, MCU, magnetometer, IMU, Q1, inductor and reset switch: one fitted and one spare. Five DRV8876: three fitted and two spares. Three TPS22919: one fitted and two spares.
- Resistors: 30 of 10 kΩ for 23 fitted; 15 of 1 kΩ for 10 fitted; 5–10 of other values. No 100-piece resistor line. Small ten-piece packs are used where their total cost is lower than five.
- Capacitors: 30 of 100 nF for 22 fitted, ten of 10 nF for six fitted, five of 22 nF for three fitted. Keep the exact critical larger capacitor MPNs: ten 22 µF 1210 (five fitted, price break), three 10 µF 2220 (two fitted), and two or three of each electrolytic group.
- Mating plugs/housings cover every main-board interface with a few extras. Forty JST contacts for 32 installed positions; thirty Harwin contacts for 20. Five M3 standoffs, ten screws and ten nylon washers cover four mounting points plus modest spares. Daughterboard-side harness contacts are outside this main-board baseline.

## Proposed selections and remaining checks

The earlier Q1 and R4/R5 procurement substitutions remain proposals, with no new acceptance or CAD edit inferred from this quantity correction. Q1 is DMP3010LK3-13 in place of unavailable DMP3007LK3-13: same checked TO252 pin/pad arrangement, slightly higher on-resistance, lower gate-voltage rating, and manufacturer NRND status. R4/R5 use same-value 0.1% Yageo 0805 parts with 25 ppm/°C rather than the saved Panasonic 10 ppm/°C. See the detailed prior review in `../2026-10-11-main-board/Mopbot_Three_Board_Cart_Review.md` for manufacturer sources and calculations.

Phoenix 1792249 mating plugs remain the previously checked compatible right-angle alternative. Account for their approximately 26 mm body envelope in enclosure CAD. JST and Harwin housings require suitable wire and crimp tools; consumables, wire and tooling are not included. Hardware lengths remain a proposed enclosure baseline. Battery/BMS/maintained main switch selection and deferred daughterboards remain separate work. This cart supports one assembled board and rework spares; successful assembly/operation still needs bench testing. No new DRV8876 physical qualification or measured results occurred, and accepted U5/C20/silkscreen compromises remain unchanged.

## Complete purchasing list

| References / use | Manufacturer part | DigiKey SKU | One-board need | Buy | Spares | Extended USD |
|---|---|---|---:|---:|---:|---:|
| U1 | [LMR51430XFDDCR](https://www.digikey.com/en/products/detail/texas-instruments/LMR51430XFDDCR/17878356) | 296-LMR51430XFDDCRCT-ND | 1 | 2 | 1 | 4.16 |
| U2 | [STM32G071RBT6](https://www.digikey.com/en/products/detail/stmicroelectronics/STM32G071RBT6/9749146) | 497-18341-ND | 1 | 2 | 1 | 8.72 |
| U3 | [MMC5983MA](https://www.digikey.com/en/products/detail/memsic-inc/MMC5983MA/10452795) | 1267-MMC5983MACT-ND | 1 | 2 | 1 | 6.64 |
| U4 | [BMI270](https://www.digikey.com/en/products/detail/bosch-sensortec/BMI270/9974486) | 828-1091-1-ND | 1 | 2 | 1 | 8.46 |
| U5 U6 U7 | [DRV8876PWPR](https://www.digikey.com/en/products/detail/texas-instruments/DRV8876PWPR/10270191) | 296-53515-1-ND | 3 | 5 | 2 | 10.35 |
| U8 | [TPS22919DCKR](https://www.digikey.com/en/products/detail/texas-instruments/TPS22919DCKR/10434801) | 296-TPS22919DCKRCT-ND | 1 | 3 | 2 | 0.75 |
| C7 C8 C14 C16 C46 | [CGA6P1X7R1C226M250AC](https://www.digikey.com/en/products/detail/tdk/CGA6P1X7R1C226M250AC/2443201) | 445-5723-1-ND | 5 | 10 | 5 | 8.02 |
| C4 C45 | [C5750X7R1H106K230KB](https://www.digikey.com/en/products/detail/tdk/C5750X7R1H106K230KB/1834528) | 445-3492-1-ND | 2 | 3 | 1 | 6.15 |
| C15 C42 | [GRM219R71E105KA88D](https://www.digikey.com/en/products/detail/murata-electronics/GRM219R71E105KA88D/2546469) | 490-5899-1-ND | 2 | 5 | 3 | 1.30 |
| C10 | [CL31B106KLHNFNE](https://www.digikey.com/en/products/detail/samsung-electro-mechanics/CL31B106KLHNFNE/3888760) | 1276-3102-1-ND | 1 | 2 | 1 | 1.92 |
| C2 | [EEU-FM1V471](https://www.digikey.com/en/products/detail/panasonic-industry/EEU-FM1V471/613776) | P12415-ND | 1 | 2 | 1 | 2.14 |
| C21 C27 | [EEU-FR1V221BJ](https://www.digikey.com/en/products/detail/panasonic-industry/EEU-FR1V221BJ/14113901) | 10-EEU-FR1V221BJCT-ND | 2 | 3 | 1 | 2.16 |
| C32 | [EEU-FR1H101](https://www.digikey.com/en/products/detail/panasonic-industry/EEU-FR1H101/2433588) | P14454-ND | 1 | 2 | 1 | 1.42 |
| F1 | [0297003.WXNV](https://www.digikey.com/en/products/detail/littelfuse-inc/0297003-WXNV/146575) | F987-ND | 1 | 5 | 4 | 1.73 |
| D1 | [BZT52C12-TP](https://www.digikey.com/en/products/detail/mcc-micro-commercial-components/BZT52C12-TP/806054) | BZT52C12-TPMSCT-ND | 1 | 5 | 4 | 0.70 |
| D2 | [SMBJ15A](https://www.digikey.com/en/products/detail/littelfuse-inc/SMBJ15A/285980) | SMBJ15ALFCT-ND | 1 | 3 | 2 | 1.47 |
| D3 | [APT2012LSECK/J3-PRV](https://www.digikey.com/en/products/detail/kingbright/APT2012LSECK-J3-PRV/5177436) | 754-1935-1-ND | 1 | 3 | 2 | 1.41 |
| L1 | [SRP7050WA-6R8M](https://www.digikey.com/en/products/detail/bourns-inc/SRP7050WA-6R8M/18670189) | 118-SRP7050WA-6R8MCT-ND | 1 | 2 | 1 | 2.10 |
| SW1 | [KSC223G LFG](https://www.digikey.com/en/products/detail/c-k/KSC223G-LFG/1003823) | 108-KSC223GLFGCT-ND | 1 | 2 | 1 | 2.10 |
| J1 J2 J7 | [1757242](https://www.digikey.com/en/products/detail/phoenix-contact/1757242/260474) | 277-1106-ND | 3 | 4 | 1 | 2.24 |
| J3 | [61300511121](https://www.digikey.com/en/products/detail/w%C3%BCrth-elektronik/61300511121/4846831) | 732-5318-ND | 1 | 2 | 1 | 0.50 |
| J4 | [61300311121](https://www.digikey.com/en/products/detail/w%C3%BCrth-elektronik/61300311121/4846825) | 732-5316-ND | 1 | 2 | 1 | 0.26 |
| J5 J6 | [61300611121](https://www.digikey.com/en/products/detail/w%C3%BCrth-elektronik/61300611121/4846833) | 732-5319-ND | 2 | 3 | 1 | 0.99 |
| J8 J9 J12 | [B6B-XH-A](https://www.digikey.com/en/products/detail/jst-sales-america-inc/B6B-XH-A/1000381) | 455-B6B-XH-A-ND | 3 | 4 | 1 | 0.92 |
| J13 J14 | [B4B-XH-A](https://www.digikey.com/en/products/detail/jst-sales-america-inc/B4B-XH-A/1651047) | 455-B4B-XH-A-ND | 2 | 3 | 1 | 0.51 |
| J15 J16 J17 | [B2B-XH-A](https://www.digikey.com/en/products/detail/jst-sales-america-inc/B2B-XH-A/1651045) | 455-B2B-XH-A-ND | 3 | 4 | 1 | 0.40 |
| F1 | [3568](https://www.digikey.com/en/products/detail/keystone-electronics/3568/2137306) | 36-3568-ND | 1 | 2 | 1 | 2.62 |
| Q1 | [DMP3010LK3-13](https://www.digikey.com/en/products/detail/diodes-incorporated/DMP3010LK3-13/3076559) | DMP3010LK3-13DICT-ND | 1 | 2 | 1 | 2.90 |
| R4 | [RT0805BRD0747K5L](https://www.digikey.com/en/products/detail/yageo/RT0805BRD0747K5L/1075916) | YAG1906CT-ND | 1 | 5 | 4 | 0.50 |
| R5 | [RT0805BRD0710K2L](https://www.digikey.com/en/products/detail/yageo/RT0805BRD0710K2L/1075547) | YAG4819CT-ND | 1 | 5 | 4 | 0.50 |
| R2 R6 R51 R53 R54 | [RC0805FR-07100KL](https://www.digikey.com/en/products/detail/yageo/RC0805FR-07100KL/727544) | 311-100KCRCT-ND | 5 | 10 | 5 | 0.36 |
| R7 | [RC0805FR-0713K3L](https://www.digikey.com/en/products/detail/yageo/RC0805FR-0713K3L/727586) | 311-13.3KCRCT-ND | 1 | 10 | 9 | 0.36 |
| R52 | [RC0805FR-07100RL](https://www.digikey.com/en/products/detail/yageo/RC0805FR-07100RL/727543) | 311-100CRCT-ND | 1 | 10 | 9 | 0.34 |
| R1 R3 R8 R49 R12 R13 R14 R15 R16 R17 R19 R20 R21 R22 R23 R24 R26 R28 R29 R30 R31 R34 R35 | [RC0805FR-0710KL](https://www.digikey.com/en/products/detail/yageo/RC0805FR-0710KL/727535) | 311-10.0KCRCT-ND | 23 | 30 | 7 | 0.77 |
| R10 R11 R38 R39 R40 R41 | [RC0805FR-074K7L](https://www.digikey.com/en/products/detail/yageo/RC0805FR-074K7L/727929) | 311-4.70KCRCT-ND | 6 | 10 | 4 | 0.34 |
| R18 R25 | [RC0805FR-071K5L](https://www.digikey.com/en/products/detail/yageo/RC0805FR-071K5L/727496) | 311-1.50KCRCT-ND | 2 | 10 | 8 | 0.34 |
| R9 R32 R27 R33 | [RC0805FR-072K2L](https://www.digikey.com/en/products/detail/yageo/RC0805FR-072K2L/727676) | 311-2.20KCRCT-ND | 4 | 10 | 6 | 0.34 |
| R50 R42 R43 R44 R45 R46 R47 R48 R36 R37 | [RC0805FR-071KL](https://www.digikey.com/en/products/detail/yageo/RC0805FR-071KL/727444) | 311-1.00KCRCT-ND | 10 | 15 | 5 | 0.51 |
| C1 C5 C6 C9 C11 C12 C13 C41 C17 C18 C19 C20 C22 C24 C25 C26 C28 C30 C31 C33 C35 C36 | [CC0805KRX7R9BB104](https://www.digikey.com/en/products/detail/yageo/CC0805KRX7R9BB104/302874) | 311-1140-1-ND | 22 | 30 | 8 | 2.94 |
| C3 C37 C38 C39 C43 C44 | [CC0805KRX7R9BB103](https://www.digikey.com/en/products/detail/yageo/CC0805KRX7R9BB103/302870) | 311-1136-1-ND | 6 | 10 | 4 | 0.78 |
| C23 C29 C34 | [C0805C223K5RACTU](https://www.digikey.com/en/products/detail/kemet/C0805C223K5RACTU/411162) | 399-C0805C223K5RACTUCT-ND | 3 | 5 | 2 | 0.65 |
| J1 J2 J7 mating plugs | [1792249](https://www.digikey.com/en/products/detail/phoenix-contact/1792249/260408) | 277-1040-ND | 3 | 4 | 1 | 8.40 |
| XH6 mating housings | [XHP-6](https://www.digikey.com/en/products/detail/jst-sales-america-inc/XHP-6/1651016) | 455-2218-ND | 3 | 4 | 1 | 0.40 |
| XH4 mating housings | [XHP-4](https://www.digikey.com/en/products/detail/jst-sales-america-inc/XHP-4/683353) | 455-2267-ND | 2 | 3 | 1 | 0.30 |
| XH2 mating housings | [XHP-2](https://www.digikey.com/en/products/detail/jst-sales-america-inc/XHP-2/555485) | 455-2266-ND | 3 | 4 | 1 | 0.40 |
| XH loose contacts | [BXH-001T-P0.6](https://www.digikey.com/en/products/detail/jst-sales-america-inc/BXH-001T-P0-6/7423881) | BXH-001T-P0.6-ND | 32 | 40 | 8 | 1.87 |
| J5 J6 mating housings | [M20-1060600](https://www.digikey.com/en/products/detail/harwin-inc/M20-1060600/3728195) | 952-2231-ND | 2 | 3 | 1 | 0.84 |
| J3 mating housings | [M20-1060500](https://www.digikey.com/en/products/detail/harwin-inc/M20-1060500/3728194) | 952-2230-ND | 1 | 2 | 1 | 0.48 |
| J4 mating housings | [M20-1060300](https://www.digikey.com/en/products/detail/harwin-inc/M20-1060300/3728192) | 952-2228-ND | 1 | 2 | 1 | 0.30 |
| 2.54mm gold contacts | [M20-1180042](https://www.digikey.com/en/products/detail/harwin-inc/M20-1180042/3728124) | 952-2158-ND | 20 | 30 | 10 | 3.77 |
| M3 nylon standoffs | [25510](https://www.digikey.com/en/products/detail/keystone-electronics/25510/1532188) | 36-25510-ND | 4 | 5 | 1 | 2.90 |
| M3x6 screws | [29311](https://www.digikey.com/en/products/detail/keystone-electronics/29311/1532208) | 36-29311-ND | 8 | 10 | 2 | 3.57 |
| M3 nylon washers | [MFW030A](https://www.digikey.com/en/products/detail/essentra-components/MFW030A/4105389) | RPC1552-ND | 8 | 10 | 2 | 0.72 |
