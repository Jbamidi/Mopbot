"""Reconcile a downloaded DigiKey cart with the previously audited saved CAD."""
import csv, hashlib, json, shutil
from collections import Counter
from decimal import Decimal
from pathlib import Path

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
OLD = OUT.parent / '2026-10-11-main-board'
SOURCE_CSV = Path('C:/Users/jassu/Downloads/2026-10-11T235623.csv')
cart = json.loads((OUT/'cart_verified.json').read_text())
plan = json.loads((OUT/'quantity_plan.json').read_text())
old_bom = json.loads((OLD/'selected_bom.json').read_text())
supplier = list(csv.DictReader(SOURCE_CSV.open(encoding='utf-8-sig', newline='')))
assert len(supplier) == len(cart['rows']) == len(old_bom) == len(plan) == 53
by_sku = {r['Part Number']: r for r in supplier}
live = {r['sku']: r for r in cart['rows']}
assert len(by_sku) == len(live) == 53 and set(by_sku) == set(plan)
for path, digest in json.loads((OLD/'source_hashes.json').read_text()).items():
    assert hashlib.sha256((ROOT/path).read_bytes()).hexdigest() == digest, path

accessory_needs = {
    '277-1040-ND': 3, '455-2218-ND': 3, '455-2267-ND': 2,
    '455-2266-ND': 3, 'BXH-001T-P0.6-ND': 32,
    '952-2231-ND': 2, '952-2230-ND': 1, '952-2228-ND': 1,
    '952-2158-ND': 20, '36-25510-ND': 4, '36-29311-ND': 8,
    'RPC1552-ND': 8,
}
rows = []
for old in old_bom:
    sku = old['sku']; s = by_sku[sku]; l = live[sku]
    buy = int(s['Quantity'])
    need = old['per_board'] if old['per_board'] else accessory_needs[sku]
    assert buy == plan[sku] == l['quantity'] and buy >= need, sku
    assert s['Manufacturer Part Number'] == old['mpn'], (sku, s['Manufacturer Part Number'])
    assert int(s['Backorder']) == 0 and int(s['Available']) >= buy, sku
    assert l['availability'] == 'Immediate', sku
    assert Decimal(s['Extended Price USD'].replace('$','').replace(',','')) == Decimal(l['extended_price'].replace('$','').replace(',','')), sku
    r = dict(old)
    r.pop('required_3_boards', None)
    r.update(required_one_board=need, buy=buy, spares=buy-need,
             unit_price_usd=float(s['Unit Price']), extended_usd=float(s['Extended Price USD'].replace('$','').replace(',','')),
             availability=l['availability'], packaging=l.get('packaging') or 'Bulk/strip')
    rows.append(r)

counts = Counter(ref for r in rows if r['category'] == 'PCB' for ref in r['refs'])
parts = json.loads((OLD/'schematic_parts.json').read_text())
expected = {p['ref'] for p in parts if 'exclude_from_bom' not in p['properties'] and 'dnp' not in p['properties']
            and not p['footprint'].startswith(('TestPoint:TestPoint_Pad_', 'MountingHole:'))}
assert set(counts) == expected and len(expected) == 129 and all(n == 1 for n in counts.values())
assert sum(r['per_board'] for r in rows) == 130
subtotal = sum(Decimal(s['Extended Price USD'].replace('$','').replace(',','')) for s in supplier)
assert subtotal == Decimal(str(cart['subtotal'])) == Decimal('115.72')
assert Decimal(str(cart['subtotal'])) + Decimal(str(cart['tariff_estimate'])) + Decimal(str(cart['shipping_estimate'])) == Decimal(str(cart['total_estimate']))
assert max(r['buy'] for r in rows if any(ref.startswith('R') for ref in r['refs']) and r['category']=='PCB') == 30
shutil.copyfile(SOURCE_CSV, OUT/'DigiKey_cart_export.csv')
(OUT/'selected_bom.json').write_text(json.dumps(rows, indent=2), encoding='utf-8')
(OUT/'digikey_bulk_add.txt').write_text('\n'.join(f"{r['buy']}, {r['sku']}, {live[r['sku']]['customer_reference']}" for r in rows)+'\n')
summary = dict(web_id=cart['web_id'], share_url=cart['share_url'], lines=53,
               populated_references=129, board_pieces_with_fuse_holder=130,
               all_one_board_requirements_covered=True, backorder_lines=0,
               all_12_saved_source_hashes_unchanged=True,
               subtotal=float(subtotal), total_estimate=cart['total_estimate'],
               savings_from_original_three_board_cart=192.01)
(OUT/'audit_summary.json').write_text(json.dumps(summary, indent=2))

text = f'''# Mopbot one-board DigiKey cart review

Verified 11 October 2026. User clarified that the goal is **one complete working main board with modest spares**, rather than three populated boards. Actual cart Web ID {cart['web_id']}, name `{cart['name']}`.

[Open the revised cart copy]({cart['share_url']}). This supersedes the old three-board share links. Cart-copy links preserve parts, quantities and references; shipping estimates/settings may be recalculated separately.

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
'''
for r in rows:
    use = ' '.join(r['refs']) if r['refs'] else live[r['sku']]['customer_reference']
    text += f"| {use} | [{r['mpn']}]({r['product_url']}) | {r['sku']} | {r['required_one_board']} | {r['buy']} | {r['spares']} | {r['extended_usd']:.2f} |\n"
(OUT/'Mopbot_One_Board_Cart_Review.md').write_text(text, encoding='utf-8')
print(json.dumps(summary, indent=2))
