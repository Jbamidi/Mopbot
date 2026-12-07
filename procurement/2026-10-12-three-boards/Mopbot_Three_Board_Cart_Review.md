# Mopbot three-board cart with modest extras

Verified 12 October 2026. User requested enough components for at least **three complete main boards**, with extras mainly for inexpensive components, mating plugs and mounting hardware. This supersedes the one-board scope and both earlier cart-copy links.

[Open the final cart copy](https://www.digikey.com/short/bmq2h7m5). Web ID377765794; name `Mopbot main - 3 boards plus extras`;53 purchasing lines. Cart copy carries products/quantities/references; shipping can be recalculated separately.

## Confirmed cost and coverage

Parts **$206.95**, tariffs estimate **$33.63**, USPS Ground Advantage estimate **$4.99**, total **$245.57 before sales tax**. Every live SKU/MPN/quantity/unit price/line total matches the final supplier CSV. All53 lines show Immediate; all supplier rows have sufficient available quantity and zero backorders. Prices and fees can change. No purchase occurred.

All12 main CAD source hashes still match the saved-source audit: ten schematic sheets, PCB and project. Every one of the129 populated electrical references is covered once, plus the separate F1 holder, giving130 board pieces per board. C40 remains DNP; bare test-point pads require no parts. Every quantity meets its three-board requirement, including accessories. Deferred daughterboards, external motors/pump, battery/BMS/main switch, wire, crimp tooling and assembly consumables remain outside this cart. Daughterboard-side cable ends are not included in the main-side contact baseline.

## Quantity policy

Costlier ICs/sensors/Q1/inductor/reset switch are three each. Ten DRV8876 cover nine fitted plus one spare; five TPS22919 cover three fitted plus two. Resistors:80 of10kΩ for69 required;50 of1kΩ for30;25 each of100kΩ/4.7kΩ/2.2kΩ; ten of13.3kΩ/100Ω/1.5kΩ; five of each precision feedback value.100nF capacitors100 for66 fitted;10nF25 for18;22nF15 for9. Exact critical larger capacitor MPNs are retained; eighteen22µF1210 for15 and six10µF2220 for6. Ten C21/C27 electrolytics were selected because$4.52 total is lower than seven at$5.04.

Mating plugs cover all main-board interfaces.120 JST contacts cover96 main-side pins;75 Harwin contacts cover60. Mounting:14 nylon M3 standoffs for12 required,30 M3×6 screws and30 washers for24 each. Final mechanical engagement and cable clearances still need enclosure CAD verification.

## Proposed choices and qualification limits

Earlier stock-driven Q1 DMP3010LK3-13 and Yageo R4/R5 alternatives remain proposals, not user-accepted CAD changes. Q1 has checked package/pin compatibility but slightly higher resistance, lower gate-voltage rating and NRND status. R4/R5 retain value/tolerance/package with25ppm/°C rather than saved Panasonic10ppm/°C. Phoenix1792249 mating plugs retain their earlier manufacturer-listed compatibility and right-angle envelope. See `../2026-10-11-main-board/Mopbot_Three_Board_Cart_Review.md` for original manufacturer evidence/calculations. No new physical measurement or DRV8876 qualification occurred. Existing U5/C20/silkscreen prototype compromises are unchanged. No CAD/Git/message/order action occurred.

## Full purchasing list

| References / use | Manufacturer part | DigiKey SKU | Three-board need | Buy | Extras | Extended USD |
|---|---|---|---:|---:|---:|---:|
| U1 | [LMR51430XFDDCR](https://www.digikey.com/en/products/detail/texas-instruments/LMR51430XFDDCR/17878356) | 296-LMR51430XFDDCRCT-ND | 3 | 3 | 0 | 6.24 |
| U2 | [STM32G071RBT6](https://www.digikey.com/en/products/detail/stmicroelectronics/STM32G071RBT6/9749146) | 497-18341-ND | 3 | 3 | 0 | 13.08 |
| U3 | [MMC5983MA](https://www.digikey.com/en/products/detail/memsic-inc/MMC5983MA/10452795) | 1267-MMC5983MACT-ND | 3 | 3 | 0 | 9.96 |
| U4 | [BMI270](https://www.digikey.com/en/products/detail/bosch-sensortec/BMI270/9974486) | 828-1091-1-ND | 3 | 3 | 0 | 12.69 |
| U5 U6 U7 | [DRV8876PWPR](https://www.digikey.com/en/products/detail/texas-instruments/DRV8876PWPR/10270191) | 296-53515-1-ND | 9 | 10 | 1 | 15.24 |
| U8 | [TPS22919DCKR](https://www.digikey.com/en/products/detail/texas-instruments/TPS22919DCKR/10434801) | 296-TPS22919DCKRCT-ND | 3 | 5 | 2 | 1.25 |
| C7 C8 C14 C16 C46 | [CGA6P1X7R1C226M250AC](https://www.digikey.com/en/products/detail/tdk/CGA6P1X7R1C226M250AC/2443201) | 445-5723-1-ND | 15 | 18 | 3 | 14.44 |
| C4 C45 | [C5750X7R1H106K230KB](https://www.digikey.com/en/products/detail/tdk/C5750X7R1H106K230KB/1834528) | 445-3492-1-ND | 6 | 6 | 0 | 12.30 |
| C15 C42 | [GRM219R71E105KA88D](https://www.digikey.com/en/products/detail/murata-electronics/GRM219R71E105KA88D/2546469) | 490-5899-1-ND | 6 | 10 | 4 | 1.52 |
| C10 | [CL31B106KLHNFNE](https://www.digikey.com/en/products/detail/samsung-electro-mechanics/CL31B106KLHNFNE/3888760) | 1276-3102-1-ND | 3 | 3 | 0 | 2.88 |
| C2 | [EEU-FM1V471](https://www.digikey.com/en/products/detail/panasonic-industry/EEU-FM1V471/613776) | P12415-ND | 3 | 3 | 0 | 3.21 |
| C21 C27 | [EEU-FR1V221BJ](https://www.digikey.com/en/products/detail/panasonic-industry/EEU-FR1V221BJ/14113901) | 10-EEU-FR1V221BJCT-ND | 6 | 10 | 4 | 4.52 |
| C32 | [EEU-FR1H101](https://www.digikey.com/en/products/detail/panasonic-industry/EEU-FR1H101/2433588) | P14454-ND | 3 | 3 | 0 | 2.13 |
| F1 | [0297003.WXNV](https://www.digikey.com/en/products/detail/littelfuse-inc/0297003-WXNV/146575) | F987-ND | 3 | 5 | 2 | 1.73 |
| D1 | [BZT52C12-TP](https://www.digikey.com/en/products/detail/mcc-micro-commercial-components/BZT52C12-TP/806054) | BZT52C12-TPMSCT-ND | 3 | 5 | 2 | 0.70 |
| D2 | [SMBJ15A](https://www.digikey.com/en/products/detail/littelfuse-inc/SMBJ15A/285980) | SMBJ15ALFCT-ND | 3 | 5 | 2 | 2.45 |
| D3 | [APT2012LSECK/J3-PRV](https://www.digikey.com/en/products/detail/kingbright/APT2012LSECK-J3-PRV/5177436) | 754-1935-1-ND | 3 | 5 | 2 | 2.35 |
| L1 | [SRP7050WA-6R8M](https://www.digikey.com/en/products/detail/bourns-inc/SRP7050WA-6R8M/18670189) | 118-SRP7050WA-6R8MCT-ND | 3 | 3 | 0 | 3.15 |
| SW1 | [KSC223G LFG](https://www.digikey.com/en/products/detail/c-k/KSC223G-LFG/1003823) | 108-KSC223GLFGCT-ND | 3 | 3 | 0 | 3.15 |
| J1 J2 J7 | [1757242](https://www.digikey.com/en/products/detail/phoenix-contact/1757242/260474) | 277-1106-ND | 9 | 10 | 1 | 4.56 |
| J3 | [61300511121](https://www.digikey.com/en/products/detail/w%C3%BCrth-elektronik/61300511121/4846831) | 732-5318-ND | 3 | 4 | 1 | 1.00 |
| J4 | [61300311121](https://www.digikey.com/en/products/detail/w%C3%BCrth-elektronik/61300311121/4846825) | 732-5316-ND | 3 | 4 | 1 | 0.52 |
| J5 J6 | [61300611121](https://www.digikey.com/en/products/detail/w%C3%BCrth-elektronik/61300611121/4846833) | 732-5319-ND | 6 | 8 | 2 | 2.64 |
| J8 J9 J12 | [B6B-XH-A](https://www.digikey.com/en/products/detail/jst-sales-america-inc/B6B-XH-A/1000381) | 455-B6B-XH-A-ND | 9 | 10 | 1 | 1.99 |
| J13 J14 | [B4B-XH-A](https://www.digikey.com/en/products/detail/jst-sales-america-inc/B4B-XH-A/1651047) | 455-B4B-XH-A-ND | 6 | 10 | 4 | 1.44 |
| J15 J16 J17 | [B2B-XH-A](https://www.digikey.com/en/products/detail/jst-sales-america-inc/B2B-XH-A/1651045) | 455-B2B-XH-A-ND | 9 | 10 | 1 | 0.87 |
| F1 | [3568](https://www.digikey.com/en/products/detail/keystone-electronics/3568/2137306) | 36-3568-ND | 3 | 3 | 0 | 3.93 |
| Q1 | [DMP3010LK3-13](https://www.digikey.com/en/products/detail/diodes-incorporated/DMP3010LK3-13/3076559) | DMP3010LK3-13DICT-ND | 3 | 3 | 0 | 4.35 |
| R4 | [RT0805BRD0747K5L](https://www.digikey.com/en/products/detail/yageo/RT0805BRD0747K5L/1075916) | YAG1906CT-ND | 3 | 5 | 2 | 0.50 |
| R5 | [RT0805BRD0710K2L](https://www.digikey.com/en/products/detail/yageo/RT0805BRD0710K2L/1075547) | YAG4819CT-ND | 3 | 5 | 2 | 0.50 |
| R2 R6 R51 R53 R54 | [RC0805FR-07100KL](https://www.digikey.com/en/products/detail/yageo/RC0805FR-07100KL/727544) | 311-100KCRCT-ND | 15 | 25 | 10 | 0.68 |
| R7 | [RC0805FR-0713K3L](https://www.digikey.com/en/products/detail/yageo/RC0805FR-0713K3L/727586) | 311-13.3KCRCT-ND | 3 | 10 | 7 | 0.36 |
| R52 | [RC0805FR-07100RL](https://www.digikey.com/en/products/detail/yageo/RC0805FR-07100RL/727543) | 311-100CRCT-ND | 3 | 10 | 7 | 0.34 |
| R1 R3 R8 R49 R12 R13 R14 R15 R16 R17 R19 R20 R21 R22 R23 R24 R26 R28 R29 R30 R31 R34 R35 | [RC0805FR-0710KL](https://www.digikey.com/en/products/detail/yageo/RC0805FR-0710KL/727535) | 311-10.0KCRCT-ND | 69 | 80 | 11 | 1.66 |
| R10 R11 R38 R39 R40 R41 | [RC0805FR-074K7L](https://www.digikey.com/en/products/detail/yageo/RC0805FR-074K7L/727929) | 311-4.70KCRCT-ND | 18 | 25 | 7 | 0.64 |
| R18 R25 | [RC0805FR-071K5L](https://www.digikey.com/en/products/detail/yageo/RC0805FR-071K5L/727496) | 311-1.50KCRCT-ND | 6 | 10 | 4 | 0.34 |
| R9 R32 R27 R33 | [RC0805FR-072K2L](https://www.digikey.com/en/products/detail/yageo/RC0805FR-072K2L/727676) | 311-2.20KCRCT-ND | 12 | 25 | 13 | 0.64 |
| R50 R42 R43 R44 R45 R46 R47 R48 R36 R37 | [RC0805FR-071KL](https://www.digikey.com/en/products/detail/yageo/RC0805FR-071KL/727444) | 311-1.00KCRCT-ND | 30 | 50 | 20 | 1.04 |
| C1 C5 C6 C9 C11 C12 C13 C41 C17 C18 C19 C20 C22 C24 C25 C26 C28 C30 C31 C33 C35 C36 | [CC0805KRX7R9BB104](https://www.digikey.com/en/products/detail/yageo/CC0805KRX7R9BB104/302874) | 311-1140-1-ND | 66 | 100 | 34 | 5.95 |
| C3 C37 C38 C39 C43 C44 | [CC0805KRX7R9BB103](https://www.digikey.com/en/products/detail/yageo/CC0805KRX7R9BB103/302870) | 311-1136-1-ND | 18 | 25 | 7 | 1.95 |
| C23 C29 C34 | [C0805C223K5RACTU](https://www.digikey.com/en/products/detail/kemet/C0805C223K5RACTU/411162) | 399-C0805C223K5RACTUCT-ND | 9 | 15 | 6 | 1.11 |
| J1 J2 J7 mating plugs | [1792249](https://www.digikey.com/en/products/detail/phoenix-contact/1792249/260408) | 277-1040-ND | 9 | 10 | 1 | 17.24 |
| XH6 mating housings | [XHP-6](https://www.digikey.com/en/products/detail/jst-sales-america-inc/XHP-6/1651016) | 455-2218-ND | 9 | 10 | 1 | 0.84 |
| XH4 mating housings | [XHP-4](https://www.digikey.com/en/products/detail/jst-sales-america-inc/XHP-4/683353) | 455-2267-ND | 6 | 10 | 4 | 0.65 |
| XH2 mating housings | [XHP-2](https://www.digikey.com/en/products/detail/jst-sales-america-inc/XHP-2/555485) | 455-2266-ND | 9 | 10 | 1 | 0.59 |
| XH loose contacts | [BXH-001T-P0.6](https://www.digikey.com/en/products/detail/jst-sales-america-inc/BXH-001T-P0-6/7423881) | BXH-001T-P0.6-ND | 96 | 120 | 24 | 5.08 |
| J5 J6 mating housings | [M20-1060600](https://www.digikey.com/en/products/detail/harwin-inc/M20-1060600/3728195) | 952-2231-ND | 6 | 10 | 4 | 2.38 |
| J3 mating housings | [M20-1060500](https://www.digikey.com/en/products/detail/harwin-inc/M20-1060500/3728194) | 952-2230-ND | 3 | 4 | 1 | 0.96 |
| J4 mating housings | [M20-1060300](https://www.digikey.com/en/products/detail/harwin-inc/M20-1060300/3728192) | 952-2228-ND | 3 | 4 | 1 | 0.60 |
| 2.54mm gold contacts | [M20-1180042](https://www.digikey.com/en/products/detail/harwin-inc/M20-1180042/3728124) | 952-2158-ND | 60 | 75 | 15 | 8.97 |
| M3 nylon standoffs | [25510](https://www.digikey.com/en/products/detail/keystone-electronics/25510/1532188) | 36-25510-ND | 12 | 14 | 2 | 8.12 |
| M3x6 screws | [29311](https://www.digikey.com/en/products/detail/keystone-electronics/29311/1532208) | 36-29311-ND | 24 | 30 | 6 | 9.56 |
| M3 nylon washers | [MFW030A](https://www.digikey.com/en/products/detail/essentra-components/MFW030A/4105389) | RPC1552-ND | 24 | 30 | 6 | 1.96 |
