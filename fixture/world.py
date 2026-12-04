"""Make a bounded evidence crop with time alignment; do not export full desktop frames."""
import csv
from pathlib import Path
import sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont

root=Path(sys.argv[1])
dst=root/"images"
def read(p):
    with p.open(encoding="utf-8-sig") as h:return list(csv.DictReader(h))
def data(name):
    d=root/"runs"/name
    m=read(d/"meta.csv")[0]
    w,h=map(int,(d/"world-size.txt").read_text().strip().split(","))
    W,H=map(int,(m["width"],m["height"]))
    hz=int(m["hz"]);zero=int(m["begin"])
    world=np.frombuffer((d/"world.bgra").read_bytes(),np.uint8).reshape(-1,h,w,4)[:,:,:,2::-1]
    mini=np.frombuffer((d/"frames.bgra").read_bytes(),np.uint8).reshape(-1,H,W,4)[:,:,:,2::-1]
    assert len(world)==len(read(d/"world.csv")) and len(mini)==len(read(d/"frames.csv"))
    return world,mini,[(int(x["end"])-zero)/hz for x in read(d/"world.csv")],[(int(x["end"])-zero)/hz for x in read(d/"frames.csv")]
def render(name,c,pfx):
    wr,mi,wt,mt=data(name)
    def at(seq,t,fs):
        return Image.fromarray(fs[min(range(len(seq)),key=lambda j:abs(seq[j]-t))])
    font=ImageFont.truetype("C:/Windows/Fonts/segoeui.ttf",12)
    def one(s):
        fr=at(wt,s,wr);m=at(mt,s,mi)
        panel=Image.new("RGB",(546,250),"#131a26");D=ImageDraw.Draw(panel)
        # These fixed crops exclude chat, session name, app notices and desktop UI.
        panel.paste(fr.crop((168,33,480,228)).resize((312,195)),(4,23))
        panel.paste(fr.crop((272,311,357,350)),(4,212))
        panel.paste(m,(323,23))
        D.text((4,3),f"{c}  {s:05.2f} s after draw starts",font=font,fill="white")
        return panel
    frames=[one(t) for t in np.linspace(0,min(11.75,max(wt)),75)]
    frames[0].save(dst/f"{pfx}.gif",save_all=True,append_images=frames[1:],duration=157,loop=0,optimize=True)
    sheet=Image.new("RGB",(546,1000),"#131a26")
    for i,q in enumerate((0,3.0,7.0,11.5)):sheet.paste(one(q),(0,250*i))
    sheet.save(dst/f"{pfx}-frames.png",optimize=True)
    with Image.open(dst/f"{pfx}.gif") as im:assert im.n_frames>=70
    with Image.open(dst/f"{pfx}-frames.png") as im:im.verify()

render("active-bord-idle-long","Idle control: targeted drawing","idle-gameplay")
render("active-bord-physical-armed","Physical-input trial","physical-gameplay")
print("Read and verified gameplay GIFs and dated frame panels.")
