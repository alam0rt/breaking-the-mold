"""Queue fresh concept passes and upscales for a second review round."""
from factory import *
from PIL import Image
from pathlib import Path
import time

# New scans and compositions, selected from the indexed concept library.
scans=[
 ('IMG_6287',[40,50,1050,650],'Tower bridge','A long broken stone bridge connecting two crooked watchtowers on separate cliffs. Tall pointed crown, open arches, a few hanging roots. Storm blue and rusty orange.'),
 ('IMG_6294',[30,40,870,720],'Clay arch','A low broad carved clay doorway and narrow causeway, lumpy surface, hollow entrance with dark interior.'),
 ('IMG_6308',[20,20,600,960],'Spire village','Tall delicate tapering structures made from bent clay stems and little platforms at different heights.'),
 ('IMG_6311',[80,30,1430,840],'Orbital bridge','A strange elevated bridge built from connected round clay pods and narrow supports, side view over a dark alien valley.'),
 ('IMG_6347',[20,40,1450,930],'Moon coast','Wide layered alien coastline with a small distant citadel and cratered moonlight, quiet hazy blue night.'),
 ('IMG_6354',[20,20,1450,920],'Floating arches','A chain of floating perforated clay islands and thin bridges, deep indigo star haze and warm edge light.'),
]
for i,(scan,crop,title,subject) in enumerate(scans):
 pointer=OUT/f'next-{scan}.txt'
 if pointer.exists():continue
 # reuse known workflow with explicit game reference
 cfg=dict(mode='backdrop',scan=scan,crop=crop,seed=1400+i,hd=False,grade=.38,
  prompt='Photograph an imperfect handmade stop motion clay miniature set. Preserve the composition and distinctive silhouettes in image 1. Rubbed matte clay, thumb dents, irregular edges, subtle film grain, low dramatic moonlit shadows. '+subject+' Full bleed landscape, no text or pencil marks.')
 folder=OUT/(time.strftime('%Y%m%d-%H%M%S')+'-'+uuid.uuid4().hex[:5]);folder.mkdir()
 a=Image.open(FILES[scan]).convert('RGB').crop(crop)
 b=Image.open(HERE/'backdrop.png').convert('RGB')
 g=graph('backdrop')
 for k in ('22','23','24'):del g[k]
 for n,im in [('1',ImageOps.pad(a,(1280,1024),color='white')),('2',b)]:
  im.save(folder/f'{n}.png');g[n]['inputs']['image']=upload(im)
 g['8']['inputs']['text']=cfg['prompt'];g['14']['inputs']['noise_seed']=cfg['seed']
 (folder/'recipe.json').write_text(json.dumps(cfg,indent=2));(folder/'prompt.json').write_text(json.dumps(g,indent=2))
 pid=api('prompt',{'prompt':g})['prompt_id'];(folder/'id').write_text(pid)
 pointer.write_text(folder.name)
 print('concept',title,pid,flush=True)

# Diverse native game sprites. Both restoration settings, direct HAT and disc restore.
sprites=OUT/'disc/assets/sprites'
wanted=['092B8480','024E981C','0B2084D0','FB260440','88A16190','C8F90114','4260C8B5','D89C319A','004A981C','93043811']
for key in wanted:
 p=next(iter(sprites.glob(key+' */00.png')),None)
 if not p:continue
 for restore in (False,True):
  with Image.open(p) as im:
   matched=False
   for recipe in OUT.glob('*/recipe.json'):
    try:cfg=json.loads(recipe.read_text())
    except:continue
    if cfg.get('mode')=='upscale' and cfg.get('restore')==restore and (recipe.parent/'10x.png').exists():
     old=Image.open(recipe.parent/'game.png')
     if old.size==im.size and old.convert('RGBA').tobytes()==im.convert('RGBA').tobytes():matched=True;break
   if not matched:
    print('upscale',key,p.parent.name,restore,upscale(im,10,restore,p.parent.name),flush=True)

# Collect the six new concept jobs and convert them into game-sized backdrops.
for pointer in sorted(OUT.glob('next-IMG_*.txt')):
    folder=OUT/pointer.read_text()
    pid=(folder/'id').read_text()
    while not (history:=api('history/'+pid).get(pid)):
        time.sleep(2)
    if history['status']['status_str']!='success':
        print('failed',pointer.name,history['status'],flush=True)
        continue
    image=history['outputs']['21']['images'][0]
    from factory import URL,parse,request,export
    with request.urlopen(URL+'/view?'+parse.urlencode({k:image[k] for k in ('filename','subfolder','type')}),timeout=120) as r:
        (folder/'master.png').write_bytes(r.read())
    export(folder,json.loads((folder/'recipe.json').read_text()))
    print('concept ready',pointer.name,flush=True)
