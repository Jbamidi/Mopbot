from pathlib import Path
import requests,re,json,zipfile
ROOT=Path(__file__).resolve().parents[1]
out=ROOT/'references';out.mkdir(parents=True,exist_ok=True)
manifest=[]
for part in ['4866','2676','1997','1425','953','2490','4201','4036']:
    url=f'https://www.pololu.com/product/{part}/resources'
    html=requests.get(url,timeout=45).text
    (out/f'{part}.html').write_text(html,encoding='utf-8')
    links=re.findall(r'href="([^"]+)"',html)
    chosen=[u for u in links if re.search(r'\.(?:step|stp|zip|pdf)(?:\?|$)',u,re.I) and ('/file/' in u or 'pololu-files' in u)]
    for u in dict.fromkeys(chosen):
        if part=='4866' and ('thumper' in u.lower() or 'datasheet' in u.lower()):continue
        if u.startswith('/'):u='https://www.pololu.com'+u
        try:
            r=requests.get(u,timeout=60);r.raise_for_status()
            name=u.split('/')[-1].split('?')[0]
            if '.' not in name:name=f'{part}_{len(manifest)}.bin'
            p=out/name;p.write_bytes(r.content)
            manifest.append({'part':part,'url':u,'file':str(p.relative_to(ROOT))})
            if p.suffix.lower()=='.zip':
                with zipfile.ZipFile(p) as z:z.extractall(out/f'{part}_models')
            print(part,name,len(r.content),flush=True)
        except Exception as e:print('FAILED',u,str(e),flush=True)
(out/'sources.json').write_text(json.dumps(manifest,indent=2))
