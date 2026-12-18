"""Construit un comparatif autonome à partir des deux galeries EGL, sans modifier les PNG."""
from base64 import b64encode
from pathlib import Path
from struct import unpack
import argparse

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("avant", type=Path)
parser.add_argument("apres", type=Path)
parser.add_argument("sortie", type=Path)
parser.add_argument("--rives", action="store_true", help="Comparer les ombres et le feuillage du lac")
args = parser.parse_args()
views = [("06-poursuite", "Poursuite"), ("04-depart", "Décollage"),
         ("07-fpv", "FPV"), ("09-approche", "Approche")]

if args.rives:
    views = [("22-chalet", "Ponton"), ("06-poursuite", "Poursuite"),
             ("27-valdor", "Vallée"), ("09-approche", "Approche")]

intro = """<!doctype html>
<html lang="fr"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>IKAROS  /  Val d’Or</title>
<style>
*{box-sizing:border-box}
body{background:#071418;color:#f9f7ee;font:15px system-ui;margin:0;min-height:100vh;display:grid;place-items:center}
main{width:min(96vw, max(730px, calc((100vh - 146px)*1.6)), 1920px);padding:16px 0}
header,footer,nav,h1{display:flex;align-items:center;gap:12px}
header,footer{justify-content:space-between;flex-wrap:wrap}
h1{font-size:clamp(18px,2.1vw,27px);letter-spacing:.17em;margin:0}
svg{width:37px;color:#ffae55}
small,footer,button,b{font:12px ui-monospace,monospace;letter-spacing:.04em}
small{display:block;color:#9eb9be;margin:5px 0 0 51px}
nav{gap:4px;flex-wrap:wrap}
button{color:#d7e5df;background:transparent;border:1px solid #2f494e;padding:10px 12px;cursor:pointer}
button:hover,button[aria-pressed=true]{color:#10262e;background:#f8cc85;border-color:#f8cc85}
figure{position:relative;margin:16px 0;aspect-ratio:8/5;width:100%;isolation:isolate;overflow:hidden;--cut:43%}
img,section,input{position:absolute;inset:0;width:100%;height:100%;margin:0}
section[hidden]{display:none}
img{user-select:none;pointer-events:none}
img:first-child{clip-path:inset(0 calc(100% - var(--cut)) 0 0);z-index:1}
b{position:absolute;bottom:2.4%;background:#08191def;padding:7px 10px;z-index:2;pointer-events:none}
#left{left:2%} #right{right:2%;color:#78ffdb}
#cursor{position:absolute;z-index:3;top:0;bottom:0;left:var(--cut);width:2px;background:#fff;pointer-events:none;box-shadow:0 0 8px #071418}
#cursor:after{content:"‹  ›";position:absolute;top:50%;background:#ffbc69;color:#12242b;display:grid;place-items:center;border-radius:100%;width:44px;height:44px;transform:translate(-50%,-50%);font:700 21px system-ui}
input{opacity:0;cursor:ew-resize;z-index:4;touch-action:pan-y}
figure:focus-within{outline:2px solid #f8cc85}
footer{color:#a7bfbd}strong{color:#f5dbb6}
@media (max-width:760px){header{justify-content:center}footer{font-size:11px}button{padding:9px 7px}b{font-size:10px;padding:4px}small{display:none}}
</style></head>
<body><main><header><div><h1><svg viewBox="0 0 42 32" fill="none" stroke="currentColor" stroke-width="1.7" aria-hidden="true"><path d="M1 2l20 18L41 2M8 13l13 11 13-11M21 20v10"/></svg>IKAROS</h1>
<small>VAL D’OR &nbsp; / &nbsp; 05 H 47</small></div><nav aria-label="Vue du parcours">"""
closing = """<b id="left">AVANT</b><b id="right">APRÈS</b><div id="cursor"></div>
<input type="range" min="0" max="100" step="0.5" value="43" aria-label="Proportion de l’ancienne vue"></figure>
<footer><span><strong>Glisse le curseur</strong> ou utilise les flèches ← →</span>
<span>Profil élevé &nbsp; / &nbsp; @SIZE@ &nbsp; / &nbsp; Rendu du jeu hors écran</span></footer></main>
<script>
const slider=document.querySelector('input'),frame=document.querySelector('figure');
const views=[...document.querySelectorAll('section')],buttons=[...document.querySelectorAll('button')];
function select(i){
    views.forEach((v,k)=>{v.hidden=k!==i;buttons[k].setAttribute('aria-pressed',String(i===k))});
}
function update(){
    frame.style.setProperty('--cut',slider.value+'%');
    document.querySelector('#left').hidden=slider.value<17;
    document.querySelector('#right').hidden=slider.value>83;
}
buttons.forEach((b,i)=>b.addEventListener('click',()=>select(i)));
slider.addEventListener('input',update);select(0);update();
</script></body></html>"""

images = []
dimensions = set()
for stem, label in views:
    tags = []
    for location, name in [(args.avant, "Avant"), (args.apres, "Après")]:
        png = (location / (stem + ".png")).read_bytes()
        dimensions.add(unpack(">II", png[16:24]))
        tags.append(f'<img alt="{label} · {name}" src="data:image/png;base64,{b64encode(png).decode()}">')
    hidden = " hidden" if images else ""
    images.append(f'<section{hidden}>' + "".join(tags) + "</section>")
if len(dimensions) != 1:
    raise SystemExit("Les résolutions doivent être identiques.")
w, h = dimensions.pop()
buttons = "".join(f"<button>{label}</button>" for _, label in views)
args.sortie.parent.mkdir(parents=True, exist_ok=True)
args.sortie.write_text(intro + buttons + "</nav></header><figure>" + "".join(images)
                       + closing.replace("@SIZE@", f"{w} × {h}"), encoding="utf-8")
