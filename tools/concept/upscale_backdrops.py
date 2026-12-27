"""Upscale unique screen-sized original game backdrop layers to 4x."""
from factory import OUT,upscale,Image
from pathlib import Path
import json,hashlib
gallery=OUT.parents[1].parent/'evil-engine-new/build/asset-gallery'
data=json.JSONDecoder().raw_decode((gallery/'index.js').read_text().split('assets=',1)[1])[0]
layers=[x for x in data if x['k']=='Layers' and (x['w'],x['h'])==(320,256)]
unique={}
for x in layers:
 p=gallery/x['p']
 if p.is_file():unique.setdefault(hashlib.sha256(p.read_bytes()).hexdigest(),(x,p))
done={}
for run in OUT.glob('*/recipe.json'):
 try:c=json.loads(run.read_text())
 except:continue
 if c.get('mode')=='upscale' and c.get('label','').startswith('Backdrop '):
  done[c['label']]=run.parent
for x,p in unique.values():
 label='Backdrop '+x['n']
 if label in done and (done[label]/'4x.png').exists():continue
 with Image.open(p) as im:
  dest=upscale(im,4,False,label)
  print(label,dest,flush=True)
