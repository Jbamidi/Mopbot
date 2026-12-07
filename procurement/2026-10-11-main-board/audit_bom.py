"""Read-only CAD procurement reconciliation; writes procurement artifacts only."""
import json, re, hashlib, csv
from pathlib import Path
from collections import Counter
ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent
parts = json.loads((OUT/'schematic_parts.json').read_text(encoding='utf-8'))
rows = []
def add(sku, mpn, refs, buy, note='', category='PCB'):
    refs = refs.split() if isinstance(refs, str) else refs
    rows.append(dict(sku=sku, mpn=mpn, refs=refs, per_board=len(refs) if category=='PCB' else 0,
                     required_3_boards=len(refs)*3 if category=='PCB' else 0, buy=buy,
                     category=category, note=note))
fixed = [
 ('296-LMR51430XFDDCRCT-ND','LMR51430XFDDCR','U1',5),
 ('497-18341-ND','STM32G071RBT6','U2',5),
 ('1267-MMC5983MACT-ND','MMC5983MA','U3',5),
 ('828-1091-1-ND','BMI270','U4',5),
 ('296-53515-1-ND','DRV8876PWPR','U5 U6 U7',12),
 ('296-TPS22919DCKRCT-ND','TPS22919DCKR','U8',10),
 ('445-5723-1-ND','CGA6P1X7R1C226M250AC','C7 C8 C14 C16 C46',20),
 ('445-3492-1-ND','C5750X7R1H106K230KB','C4 C45',10),
 ('490-5899-1-ND','GRM219R71E105KA88D','C15 C42',20),
 ('1276-3102-1-ND','CL31B106KLHNFNE','C10',5),
 ('P12415-ND','EEU-FM1V471','C2',5),
 ('10-EEU-FR1V221BJCT-ND','EEU-FR1V221BJ','C21 C27',10),
 ('P14454-ND','EEU-FR1H101','C32',5),
 ('F987-ND','0297003.WXNV','F1',10),
 ('BZT52C12-TPMSCT-ND','BZT52C12-TP','D1',25),
 ('SMBJ15ALFCT-ND','SMBJ15A','D2',10),
 ('754-1935-1-ND','APT2012LSECK/J3-PRV','D3',10),
 ('118-SRP7050WA-6R8MCT-ND','SRP7050WA-6R8M','L1',5),
 ('108-KSC223GLFGCT-ND','KSC223G LFG','SW1',5),
 ('277-1106-ND','1757242','J1 J2 J7',12),
 ('732-5318-ND','61300511121','J3',5),
 ('732-5316-ND','61300311121','J4',5),
 ('732-5319-ND','61300611121','J5 J6',10),
 ('455-B6B-XH-A-ND','B6B-XH-A','J8 J9 J12',12),
 ('455-B4B-XH-A-ND','B4B-XH-A','J13 J14',10),
 ('455-B2B-XH-A-ND','B2B-XH-A','J15 J16 J17',12),
]
for args in fixed: add(*args)
add('36-3568-ND','3568','F1',5,'Separate fuse holder; F1 fuse is a separate line.','Fuse holder')
rows[-1].update(per_board=1, required_3_boards=3)
add('DMP3010LK3-13DICT-ND','DMP3010LK3-13','Q1',5,'Proposed purchasing alternative for unavailable DMP3007LK3-13. Same TO252 G/D/S arrangement; NRND, suitable only as a prototype stock choice. No CAD change.')
add('YAG1906CT-ND','RT0805BRD0747K5L','R4',10,'Purchasing alternative to ERA6ARB4752V: same 47.5 kΩ, 0.1%, 0805; TCR 25 ppm/°C instead of 10. No CAD change.')
add('YAG4819CT-ND','RT0805BRD0710K2L','R5',10,'Purchasing alternative to ERA6ARB1022V: same 10.2 kΩ, 0.1%, 0805; TCR 25 ppm/°C instead of 10. No CAD change.')
rmap = {
 '100k':('311-100KCRCT-ND','RC0805FR-07100KL',50),
 '13.3k':('311-13.3KCRCT-ND','RC0805FR-0713K3L',25),
 '100':('311-100CRCT-ND','RC0805FR-07100RL',25),
 '10k':('311-10.0KCRCT-ND','RC0805FR-0710KL',100),
 '4.7k':('311-4.70KCRCT-ND','RC0805FR-074K7L',50),
 '1.5k':('311-1.50KCRCT-ND','RC0805FR-071K5L',25),
 '2.2k':('311-2.20KCRCT-ND','RC0805FR-072K2L',50),
 '1k':('311-1.00KCRCT-ND','RC0805FR-071KL',100),
}
for value,(sku,mpn,buy) in rmap.items():
    refs=[p['ref'] for p in parts if p['ref'].startswith('R') and p['ref'] not in ('R4','R5')
          and re.match(r'\d+(?:\.\d+)?[kKmM]?',p['value'].replace(' ','')).group(0).lower()==value]
    assert refs, value
    add(sku,mpn,refs,buy,'1%, 0.125 W, EIA0805 thick film; selected for previously generic schematic value.')
for prefix,sku,mpn,buy in [
    ('100nF','311-1140-1-ND','CC0805KRX7R9BB104',100),
    ('10nF','311-1136-1-ND','CC0805KRX7R9BB103',50),
    ('22nF','399-C0805C223K5RACTUCT-ND','C0805C223K5RACTU',50)]:
    refs=[p['ref'] for p in parts if p['ref'].startswith('C') and re.sub(r'\s','',p['value']).startswith(prefix)]
    add(sku,mpn,refs,buy,'50 V X7R ±10%, EIA0805; meets or exceeds generic voltage/tolerance requirements.')
counts=Counter(ref for r in rows if r['category']=='PCB' for ref in r['refs'])
expected={p['ref'] for p in parts if 'exclude_from_bom' not in p['properties'] and 'dnp' not in p['properties']
          and not p['footprint'].startswith(('TestPoint:TestPoint_Pad_', 'MountingHole:'))}
assert set(counts)==expected, dict(missing=sorted(expected-set(counts)),extra=sorted(set(counts)-expected))
assert all(n==1 for n in counts.values()), counts
assert all(r['buy'] >= r['required_3_boards'] for r in rows)
for sku,mpn,buy,required,note,cat in [
 ('277-1040-ND','1792249',10,9,'Manufacturer-listed mate for 1757242. 90-degree wire exit; reserve its approximately 26 mm catalog body envelope in enclosure CAD.','Mating plug'),
 ('455-2218-ND','XHP-6',25,9,'J8/J9/J12 cable-side housings; contacts sold separately.','Mating housing'),
 ('455-2267-ND','XHP-4',25,6,'J13/J14 cable-side housings; contacts sold separately.','Mating housing'),
 ('455-2266-ND','XHP-2',25,9,'J15/J16/J17 cable-side housings; contacts sold separately.','Mating housing'),
 ('BXH-001T-P0.6-ND','BXH-001T-P0.6',150,96,'Loose bulk XH contact, 22-26 AWG; requires appropriate open-barrel crimping and wire.','Mating contact'),
 ('952-2231-ND','M20-1060600',10,6,'J5/J6 cable-side housings, 0.64 mm square pin-compatible, 2.54 mm pitch, 3 A/contact. Not keyed; verify motor wire order.','Mating housing'),
 ('952-2230-ND','M20-1060500',5,3,'J3 SWD cable-side housing.','Mating housing'),
 ('952-2228-ND','M20-1060300',5,3,'J4 UART cable-side housing.','Mating housing'),
 ('952-2158-ND','M20-1180042',100,60,'Gold contacts for all Harwin M20-106 housings, 22-30 AWG, 3 A/contact; requires proper crimping.','Mating contact'),
 ('36-25510-ND','25510',16,12,'M3 female/female nylon standoffs, 10 mm length, 5 mm hex; four per PCB. Enclosure baseline only.','Mounting'),
 ('36-29311-ND','29311',40,24,'M3 x 6 mm slotted pan-head steel screws; two per standoff. Verify final chassis thickness/thread engagement before installation.','Mounting'),
 ('RPC1552-ND','MFW030A',50,24,'M3 nylon washers, 3.2 mm ID, 7.01 mm OD, 0.51 mm thickness.','Mounting'),
]:
    add(sku,mpn,[],buy,note,cat)
    rows[-1]['required_3_boards']=required
actual=json.loads((OUT/'cart_verified.json').read_text(encoding='utf-8'))
by_sku={r['sku']:r for r in actual['rows']}
assert len(by_sku)==len(rows)==53
assert set(by_sku)=={r['sku'] for r in rows}
norm=lambda s: re.sub(r'\s','',s).upper()
for row in rows:
    live=by_sku[row['sku']]
    assert live['quantity']==row['buy'],(row['sku'],live['quantity'],row['buy'])
    live_mpn=live['details'].splitlines()[1]
    assert norm(live_mpn)==norm(row['mpn']),(row['sku'],live_mpn,row['mpn'])
    assert live['availability']=='Immediate',live
    row.update(product_url=live['url'],availability=live['availability'],packaging=live.get('packaging','Bulk/strip'),
        unit_price_usd=float(live['unit_price']),extended_usd=float(live['extended_price'].replace('$','').replace(',','')))
assert all(r['buy']>=r['required_3_boards'] for r in rows)
export=list(csv.DictReader((OUT/'DigiKey_cart_export.csv').open(encoding='utf-8-sig',newline='')))
assert len(export)==53
for line in export:
    ref=by_sku[line['Part Number']]
    assert int(line['Quantity'])==ref['quantity']
    assert int(line['Backorder'])==0 and int(line['Available'])>=ref['quantity'],line
    assert norm(line['Manufacturer Part Number'])==norm(ref['details'].splitlines()[1])
(OUT/'digikey_bulk_add.txt').write_text('\n'.join(f"{r['buy']}, {r['sku']}, {' '.join(r['refs']) or r['category']}" for r in rows)+'\n',encoding='utf-8')
source_paths=sorted((ROOT/'PCB/main_stm_board').glob('*.kicad_sch'))+[ROOT/'PCB/main_stm_board/main_stm_board.kicad_pcb',ROOT/'PCB/main_stm_board/main_stm_board.kicad_pro']
hashes={str(p.relative_to(ROOT)).replace('\\','/'):hashlib.sha256(p.read_bytes()).hexdigest() for p in source_paths}
(OUT/'source_hashes.json').write_text(json.dumps(hashes,indent=2),encoding='utf-8')
(OUT/'selected_bom.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
summary=dict(cart_web_id=actual['cart_web_id'],share_url=actual['share_url'],verified_cart_lines=len(rows),populated_electrical_refs=len(expected),
  pcb_components_including_holder_per_board=len(expected)+1,reference_coverage_complete=True,cart_quantities_match=True,
  components_subtotal_usd=round(sum(r['extended_usd'] for r in rows),2),estimated_tariff_usd=44.27,
  estimated_shipping_usd=8.49,estimated_total_before_sales_tax_usd=331.20,
  pcb_hash=hashes['PCB/main_stm_board/main_stm_board.kicad_pcb'])
(OUT/'audit_summary.json').write_text(json.dumps(summary,indent=2),encoding='utf-8')
intro='''# Mopbot main PCB - three-board DigiKey cart review

Created and verified: 11 October 2026 (America/Chicago).

## Confirmed cart and source facts

- [Open the DigiKey cart copy](https://www.digikey.com/short/vd7v3tmn). Original saved cart Web ID: **377765794**. Name: **Mopbot main - 3 boards plus spares**. Opening the share link creates a separate copy; it does not place an order.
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
'''
table='\n'.join('| '+(' '.join(r['refs']) or r['category'])+' | '+r['mpn']+' | '+r['sku']+f" | {r['required_3_boards']} | {r['buy']} | ${r['extended_usd']:.2f} |" for r in rows)
sources='''

## Primary selection references

- Manufacturer Q1 drawings/specifications: [selected DMP3010LK3](https://www.diodes.com/assets/Datasheets/products_inactive_data/DMP3010LK3.pdf), [original DMP3007LK3](https://www.diodes.com/assets/Datasheets/DMP3007LK3.pdf).
- [YAGEO R4](https://www.digikey.com/en/products/detail/yageo/RT0805BRD0747K5L/5139354), [YAGEO R5](https://www.digikey.com/en/products/detail/yageo/RT0805BRD0710K2L/1075547); [Panasonic original R4 specification](https://industrial.panasonic.com/ww/products/pt/high-precision-chip-resistors/models/ERA6ARB4752V).
- [Phoenix header compatibility list](https://www.phoenixcontact.com/en-us/products/pcb-header-mstba-25-2-g-508-1757242), [selected stock plug](https://www.digikey.com/en/products/detail/phoenix-contact/1792249/260408).
- [Harwin M20-1060600](https://www.harwin.com/products/M20-1060600), [Harwin M20-1180042](https://www.harwin.com/products/M20-1180042), [JST contact catalog/datasheet links](https://www.digikey.com/en/products/detail/jst-sales-america-inc/BXH-001T-P0-6/7423881).
- [Keystone manufacturer fuse-holder catalog](https://www.keyelco.com/pdfs/Keystone-NPB2010.pdf), [3568 product](https://www.digikey.com/en/products/detail/keystone-electronics/3568/2137306). Saved holder hole pattern is 9.92 × 3.40 mm, four 1.78 mm drills, meeting the drawing's 1.60 mm minimum.
- Exact DigiKey product URLs for every purchased line are preserved in `selected_bom.json` and `cart_verified.json`.

Files: DigiKey supplier CSV (`DigiKey_cart_export.csv`); reusable bulk-entry text (`digikey_bulk_add.txt`); full selected manifest (`selected_bom.json`); source hashes (`source_hashes.json`); saved PCB geometry audit (`saved_pcb_check.json`); cart screenshot (`DigiKey_cart_review.jpg`).
'''
(OUT/'Mopbot_Three_Board_Cart_Review.md').write_text(intro.replace('https://www.digikey.com/short/vd7v3tmn',actual['share_url'])+table+sources,encoding='utf-8')
print(json.dumps(summary,indent=2))
