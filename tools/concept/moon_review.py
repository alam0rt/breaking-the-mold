"""Build the Moonrise review page from local renders and engine captures."""

from moon import MOON
from factory import FILES
from PIL import Image, ImageDraw, ImageFont, ImageOps
from pathlib import Path

groups = {
    "Walk-through chambers": ["gate", "watch", "needle-gate", "shards"],
    "Skies": ["eclipse", "umbra", "nocturne"],
    "Carved lookouts": ["tower", "spire", "satellite"],
    "Terrain": ["causeway", "vault", "citadel"],
    "Parallax and platforms": ["reef", "needles", "step", "islet"],
    "Scene study": ["panorama"],
}


def build():
    page = [
        """<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Moonrise · Clayworks</title>
<style>body{margin:3vw auto;background:#101420;color:#e8e3d8;font:16px system-ui;max-width:1280px;padding:1em}h1,h2{font:normal 40px Georgia}h2{font-size:27px}a{color:#d2bb8c}section{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,320px),1fr));gap:18px}article{padding:12px;background:#202636;border-radius:8px}img{width:100%;height:256px;object-fit:contain;background:#171c28}article img{image-rendering:pixelated}small{color:#abb6ca}label{display:block;margin:8px 0}select,input{background:#151926;color:#eee;border:1px solid #6d7789;padding:6px}button{cursor:pointer;padding:8px;background:#dbba83;color:#171c28;border:0}#proof{height:auto;max-height:480px}footer{margin-top:32px}</style>
<small>CLAYWORKS &nbsp; / &nbsp; IMG_6332</small><h1>Moonrise</h1>
<a href="sketch.jpg">Original sketch</a> · <a href="sheet.png">Contact sheet</a>
<p>Click a piece for the large render. Rate each take and save your notes locally.</p>"""
    ]
    if (MOON / "play.gif").exists():
        page.append(
            '<img id="proof" src="play.gif"><p><a href="proof.png">Passing behind the pillars</a> · <a href="layer-0.png">Sky</a> · <a href="layer-1.png">Quarter speed</a> · <a href="layer-2.png">Half speed</a> · <a href="layer-4.png">Terrain</a> · <a href="layer-5.png">Foreground posts</a></p>'
        )
    (MOON / "sketch.jpg").write_bytes(FILES["IMG_6332"].read_bytes())
    sheet = Image.new("RGB", (1440, 6 * 310 + 68), "#101420")
    draw = ImageDraw.Draw(sheet)
    draw.text(
        (22, 14),
        "MOONRISE    /    IMG_6332",
        fill="#e1b27c",
        font=ImageFont.load_default(size=26),
    )
    page.append(
        '<p>Original layout · <a href="first.gif">First playtest</a> · <a href="eclipse/proof.png">Eclipse</a> · <a href="nocturne/proof.png">Nocturne</a> · <a href="umbra/proof.png">Umbra</a></p>'
    )
    for j, name in enumerate([n for group in groups.values() for n in group]):
        path = MOON / name / "game.png"
        if not path.exists():
            continue
        im = ImageOps.contain(
            Image.open(path).convert("RGBA"), (454, 252), Image.Resampling.NEAREST
        )
        x, y = 480 * (j % 3), 66 + 310 * (j // 3)
        draw.rounded_rectangle((x + 9, y, x + 470, y + 295), 8, fill="#262d40")
        sheet.paste(
            im, (x + (480 - im.width) // 2, y + 35 + (252 - im.height) // 2), im
        )
        draw.text(
            (x + 22, y + 9),
            name.title(),
            fill="#efdeca",
            font=ImageFont.load_default(size=19),
        )
    sheet.save(MOON / "sheet.png")
    for group, names in groups.items():
        page.append(f"<h2>{group}</h2><section>")
        for name in names:
            d = MOON / name
            if not (d / "game.png").exists():
                page.append(f"<article>{name.title()} · pending</article>")
                continue
            detail = "cutout" if (d / "cutout.png").exists() else "master"
            page.append(
                f"""<article id="{name}"><a href="{name}/{detail}.png"><img src="{name}/game.png"></a>
   <p>{name.title()} · <a href="{name}/game.png" download>PNG</a> · <a href="{name}/recipe.json">Recipe</a></p>
   <select><option>Undecided</option><option>Keep</option><option>Adjust</option><option>Reject</option></select> <input placeholder="Notes"></article>"""
            )
        page.append("</section>")
    page.append("""<footer><button>Save notes</button></footer>
 <script>
 const all=[...document.querySelectorAll('article[id]')]
 const read=c=>[c.id,c.querySelector('select').value,c.querySelector('input').value]
 for(const c of all){
 const key='moonrise-'+c.id
 const old=JSON.parse(localStorage.getItem(key)||'null')
 if(old){c.querySelector('select').value=old[1];c.querySelector('input').value=old[2]}
 c.oninput=()=>localStorage.setItem(key,JSON.stringify(read(c)))
 }
 document.querySelector('button').onclick=()=>{const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([all.map(c=>read(c).join(' · ')).join('\\n')]));a.download='moonrise.txt';a.click()}
 </script>""")
    (MOON / "index.html").write_text("\n".join(page))


if __name__ == "__main__":
    build()
