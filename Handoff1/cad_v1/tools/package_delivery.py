from pathlib import Path
import zipfile,hashlib,re,json
R=Path(__file__).resolve().parents[1];O=R/'output';Z=R.parent/'Mopping_Robot_CAD_V1.zip'
include=[R/'START_HERE.md',R/'GEOMETRY_SOURCES.md',R/'build_model.py',R/'parameters.json']
include+=list((R/'tools').glob('*.py'))+list((R/'tools').glob('*.FCMacro'))
include+=[O/'Mopping_Robot_V1.FCStd',O/'Mopping_Robot_V1_Assembly.step']+list(O.glob('*.json'))
for folder in ['stl','step','meshes','renders','mechanical','prusa']:include+=list((O/folder).rglob('*'))
include+=list((O/'validation').glob('*.json'))+list((O/'validation'/'slicing').glob('*.log'))
include.extend([R/'embedded_profile_check.log',R/'native_style.log'])
for rel in re.findall(r"vendor\('([^']+)'\)",(R/'build_model.py').read_text(encoding='utf-8')):include.append(R/'references'/rel)
include+=[R/'references'/n for n in ['sources.json','25d-metal-gearmotor-dimension-diagram.pdf','2676-bracket-dimensions.pdf','1997-4mm-m3-hub-dimensions.pdf','pololu-wheel-dimensions.pdf','pololu-ball-caster-with-0-500in-ball.pdf','vl53l0x-vl53l1x-vl53l3cx-vl53l4cd-carrier-dimension-diagram.pdf','qtr-qtrx-dimensions.pdf','drv887x-single-brushed-dc-motor-driver-carrier-dimensions.pdf']]
include=sorted(set(p for p in include if p.is_file()))
assert (R/'native_style.log').read_text().startswith('SUCCESS')
hashes={p.relative_to(R).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in include}
with zipfile.ZipFile(Z,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=7) as z:
 for p in include:z.write(p,'Mopping_Robot_CAD_V1/'+p.relative_to(R).as_posix())
 z.writestr('Mopping_Robot_CAD_V1/SHA256SUMS.json',json.dumps(hashes,indent=2))
with zipfile.ZipFile(Z) as z:
 assert z.testzip() is None
 assert len([n for n in z.namelist() if '/output/stl/' in n and n.endswith('.stl')])==45
 assert len([n for n in z.namelist() if n.endswith('.3mf')])==45
summary={'zip':str(Z),'files':len(include)+1,'size_MB':round(Z.stat().st_size/1e6,2),'sha256':hashlib.sha256(Z.read_bytes()).hexdigest()}
(R/'delivery_package.json').write_text(json.dumps(summary,indent=2));print(json.dumps(summary,indent=2))
