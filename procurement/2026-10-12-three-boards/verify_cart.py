"""Verify supplier export and live cart against the saved main-board BOM."""
import csv, hashlib, json, shutil
from collections import Counter
from decimal import Decimal
from pathlib import Path

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
OLD = OUT.parent / '2026-10-11-main-board'
SOURCE = Path('C:/Users/jassu/Downloads/2026-10-12T002826.csv')
cart = json.loads((OUT/'cart_verified.json').read_text())
plan = json.loads((OUT/'quantity_plan.json').read_text())
bom = json.loads((OLD/'selected_bom.json').read_text())
supplier = list(csv.DictReader(SOURCE.open(encoding='utf-8-sig', newline='')))
by_sku = {r['Part Number']: r for r in supplier}
live = {r['sku']: r for r in cart['rows']}
assert len(bom) == len(supplier) == len(by_sku) == len(live) == len(plan) == 53
assert set(by_sku) == set(plan) == set(live)
for path, digest in json.loads((OLD/'source_hashes.json').read_text()).items():
    assert hashlib.sha256((ROOT/path).read_bytes()).hexdigest() == digest, path
money = lambda v: Decimal(v.replace('$','').replace(',','').strip())
rows = []
for old in bom:
    sku = old['sku']; s = by_sku[sku]; l = live[sku]
    buy = int(s['Quantity']); need = old['required_3_boards']
    assert buy == plan[sku] == l['quantity'] and buy >= need, sku
    assert s['Manufacturer Part Number'] == old['mpn'], sku
    assert int(s['Available']) >= buy and int(s['Backorder']) == 0, sku
    assert l['availability'] == 'Immediate', sku
    assert money(s['Extended Price USD']) == money(l['extended_price']), sku
    assert money(s['Unit Price']) == money(l['unit_price']), sku
    r = dict(old)
    r.update(buy=buy, spares=buy-need, unit_price_usd=float(money(s['Unit Price'])),
             extended_usd=float(money(s['Extended Price USD'])), availability=l['availability'],
             packaging=l.get('packaging') or 'Bulk/strip')
    rows.append(r)
counts = Counter(ref for r in rows if r['category']=='PCB' for ref in r['refs'])
parts = json.loads((OLD/'schematic_parts.json').read_text())
expected = {p['ref'] for p in parts if 'exclude_from_bom' not in p['properties'] and 'dnp' not in p['properties']
            and not p['footprint'].startswith(('TestPoint:TestPoint_Pad_', 'MountingHole:'))}
assert len(expected) == 129 and set(counts) == expected and all(v==1 for v in counts.values())
assert sum(r['per_board'] for r in rows) == 130
subtotal = sum(money(s['Extended Price USD']) for s in supplier)
assert subtotal == Decimal(str(cart['subtotal'])) == Decimal('206.95')
assert sum(Decimal(str(cart[k])) for k in ('subtotal','shipping_estimate','tariff_estimate')) == Decimal(str(cart['total_estimate']))
shutil.copyfile(SOURCE, OUT/'DigiKey_cart_export.csv')
(OUT/'selected_bom.json').write_text(json.dumps(rows, indent=2), encoding='utf-8')
(OUT/'digikey_bulk_add.txt').write_text('\n'.join(f"{r['buy']}, {r['sku']}, {live[r['sku']]['customer_reference']}" for r in rows)+'\n')
summary = dict(web_id=cart['web_id'], share_url=cart['share_url'], lines=53,
               required_boards=3, populated_references_per_board=129,
               pieces_per_board_with_holder=130, all_three_board_requirements_covered=True,
               all_12_saved_source_hashes_unchanged=True, backorder_lines=0,
               subtotal=cart['subtotal'], tariff_estimate=cart['tariff_estimate'],
               shipping_estimate=cart['shipping_estimate'], total_estimate=cart['total_estimate'])
(OUT/'audit_summary.json').write_text(json.dumps(summary, indent=2))
report = f'''# Mopbot three-board cart with modest extras

Verified 12 October 2026. User requested enough components for at least **three complete main boards**, with extras mainly for inexpensive components, mating plugs and mounting hardware. This supersedes the one-board scope and both earlier cart-copy links.

[Open the final cart copy]({cart['share_url']}). Web ID377765794; name `{cart['name']}`;53 purchasing lines. Cart copy carries products/quantities/references; shipping can be recalculated separately.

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
'''
for r in rows:
    use = ' '.join(r['refs']) if r['refs'] else live[r['sku']]['customer_reference']
    report += f"| {use} | [{r['mpn']}]({r['product_url']}) | {r['sku']} | {r['required_3_boards']} | {r['buy']} | {r['spares']} | {r['extended_usd']:.2f} |\n"
(OUT/'Mopbot_Three_Board_Cart_Review.md').write_text(report, encoding='utf-8')
print(json.dumps(summary, indent=2))
