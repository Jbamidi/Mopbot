import pcbnew, json, hashlib
from pathlib import Path
root=Path(__file__).resolve().parents[2]
out=Path(__file__).resolve().parent
source=root/'PCB/main_stm_board/main_stm_board.kicad_pcb'
board=pcbnew.LoadBoard(str(source))
sch={p['ref']:p for p in json.loads((out/'schematic_parts.json').read_text(encoding='utf-8'))}
fps={f.GetReference():f for f in board.GetFootprints()}
assert set(sch)==set(fps), (set(sch)-set(fps), set(fps)-set(sch))
details=[]
for ref,f in fps.items():
    fp=str(f.GetFPID().GetLibNickname())+':'+str(f.GetFPID().GetLibItemName())
    assert fp==sch[ref]['footprint'],(ref,fp,sch[ref]['footprint'])
    details.append(dict(ref=ref,footprint=fp,x=pcbnew.ToMM(f.GetPosition().x),y=pcbnew.ToMM(f.GetPosition().y),
      pads=[dict(number=p.GetNumber(),net=p.GetNetname(),x=pcbnew.ToMM(p.GetPosition().x),y=pcbnew.ToMM(p.GetPosition().y),
                 w=pcbnew.ToMM(p.GetSize().x),h=pcbnew.ToMM(p.GetSize().y),drill_x=pcbnew.ToMM(p.GetDrillSize().x),drill_y=pcbnew.ToMM(p.GetDrillSize().y)) for p in f.Pads()]))
result=dict(board_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),footprints=len(fps),
            all_footprint_identifiers_match=True,details=details)
(out/'saved_pcb_check.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps({k:v for k,v in result.items() if k!='details'}))
print(json.dumps([d for d in details if d['ref'] in ('Q1','F1','H1','C2','C21','C32')]))
