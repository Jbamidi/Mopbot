"""Read-only audit of the user-provided DigiKey workbook."""
import json, hashlib
from collections import Counter
from decimal import Decimal
from pathlib import Path
import openpyxl

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
FILE = Path('C:/Users/jassu/Downloads/2026-10-12T111017.xlsx')
baseline = json.loads((OUT/'selected_bom.json').read_text())
wb = openpyxl.load_workbook(FILE, read_only=True, data_only=True)
data = list(wb.worksheets[0].values)
headers = list(data[1])
rows = [(i,dict(zip(headers,row))) for i,row in enumerate(data[2:],start=3)
        if len(row)>2 and row[2] and row[0] is not None]
wb.close()
actual = {}
for excel_row,r in rows:
    sku = r['Part Number']
    actual.setdefault(sku,[]).append((excel_row,r))
expected = {r['sku']:r for r in baseline}
missing = sorted(set(expected)-set(actual))
extra = sorted(set(actual)-set(expected))
duplicates = [sku for sku,v in actual.items() if len(v)>1]
checks=[]
for sku,b in expected.items():
    if sku not in actual: continue
    row,r = actual[sku][0]
    qty = int(r['Quantity']); required = b['required_3_boards']
    checks.append(dict(excel_row=row,sku=sku,mpn=r['Manufacturer Part Number'],
                       refs=b['refs'],category=b['category'],required_3_boards=required,
                       quantity=qty,spares=qty-required,shortfall=max(0,required-qty),
                       mpn_matches=(str(r['Manufacturer Part Number'])==str(b['mpn'])),
                       matches_verified_cart_quantity=(qty==b['buy']),
                       available=r['Available'],backorder=r['Backorder']))
source = json.loads((OUT.parent/'2026-10-11-main-board/source_hashes.json').read_text())
changed = [p for p,h in source.items() if hashlib.sha256((ROOT/p).read_bytes()).hexdigest()!=h]
covered = Counter(ref for b in baseline if b['category']=='PCB' for ref in b['refs'])
parts = json.loads((OUT.parent/'2026-10-11-main-board/schematic_parts.json').read_text())
populated = {p['ref'] for p in parts if 'exclude_from_bom' not in p['properties'] and 'dnp' not in p['properties']
             and not p['footprint'].startswith(('TestPoint:TestPoint_Pad_','MountingHole:'))}
assert set(covered)==populated and len(populated)==129 and all(v==1 for v in covered.values())
summary = dict(source_file=str(FILE),source_sha256=hashlib.sha256(FILE.read_bytes()).hexdigest(),
               purchasing_lines=len(rows),missing_skus=missing,unexpected_skus=extra,duplicate_skus=duplicates,
               shortage_lines=[c for c in checks if c['shortfall']],
               wrong_mpn_lines=[c for c in checks if not c['mpn_matches']],
               changed_quantity_lines=[c for c in checks if not c['matches_verified_cart_quantity']],
               insufficient_available_lines=[c for c in checks if int(c['available'])<c['quantity']],
               backorder_lines=[c for c in checks if int(c['backorder'])>0],
               changed_saved_cad_files=changed,populated_electrical_references_per_board=len(populated),
               pieces_per_board_with_separate_holder=130,
               parts_subtotal_usd=float(sum(Decimal(str(r['Extended Price USD'])) for _,r in rows)),
               checks=checks)
(OUT/'uploaded_xlsx_audit.json').write_text(json.dumps(summary,indent=2),encoding='utf-8')
compact={k:v for k,v in summary.items() if k!='checks'}
print(json.dumps(compact,indent=2))
print('KEY QUANTITIES')
for c in checks:
    if c['category']!='PCB' or any(ref.startswith('U') for ref in c['refs']):
        print(c['excel_row'],c['sku'],c['required_3_boards'],c['quantity'])
