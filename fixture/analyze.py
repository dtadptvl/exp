"""Report observed GUI effects separately from dispatch success. BGRA pixels are raw captures."""
import csv
import sys
from pathlib import Path
from collections import defaultdict
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import median_filter
from scipy.spatial import cKDTree
import numpy as np

root=Path(sys.argv[1])
def read(f):
    with f.open(encoding="utf-8-sig",newline="") as h:return list(csv.DictReader(h))
def sampled_path(pts):
    return np.concatenate([np.linspace(a,b,max(2,int(np.linalg.norm(b-a))+1)) for a,b in zip(pts,pts[1:])])
def write(path,data):
    if not data:return
    with path.open("w",encoding="utf-8",newline="") as f:
        w=csv.DictWriter(f,list(data[0]));w.writeheader();w.writerows(data)
rows=[]
previews=root/"images";previews.mkdir(exist_ok=True)
font=ImageFont.truetype("C:/Windows/Fonts/segoeui.ttf",13)
for d in sorted((root/"runs").iterdir()):
    if not (d/"meta.csv").exists() or not (d/"exit.txt").exists():continue
    with (d/"meta.csv").open(encoding="utf-8-sig",newline="") as f:
        rd=csv.reader(f);head=next(rd);data=next(rd)
    if head[-3:]==["ctrl","left","right"]:head[-3:]=["final_ctrl","final_left","final_right"]
    meta=dict(zip(head,data))
    w,h,l,t=map(int,(meta["width"],meta["height"],meta["left"],meta["top"]))
    frames=read(d/"frames.csv")
    raw=np.frombuffer((d/"frames.bgra").read_bytes(),np.uint8)
    if len(raw)!=len(frames)*w*h*4:print("Mismatched capture count:",d.name);continue
    images=raw.reshape(-1,h,w,4)[:,:,:,2::-1].astype(np.int16)
    before=images[0];B0=before[:,:,2]
    union=np.zeros((h,w),dtype=bool)
    for fr in images[1:]:
        R,G,B=fr.transpose(2,0,1)
        D=B-B0
        # Local blue novelty. Reject smooth camera tint as well as neutral pixels.
        union|=(D>=7)&(B-R>=13)&(B-G>=8)&(D-median_filter(D,size=5)>=5)
    y,x=np.nonzero(union);cloud=np.column_stack((x+l,y+t))
    paths=defaultdict(list)
    for p in read(d/"plan.csv"):paths[int(p["stroke"])].append([float(p["x"]),float(p["y"])])
    per=[]; endpoints=[]; worst=0.
    for pts in paths.values():
        pts=np.array(pts)
        near=lambda q: cKDTree(cloud).query(q)[0] if len(cloud) else np.full(len(q),999.)
        coverage=near(sampled_path(pts))
        per.append(np.mean(coverage<=3.)*100)
        endpoints.extend(near(pts[[0,-1]]))
        worst=max(worst,float(max(coverage)))
    init=np.array([int(meta["orig_x"]),int(meta["orig_y"])])
    pointer=np.array([[int(p["cursor_x"]),int(p["cursor_y"])] for p in frames])
    mode,transport,trial,client=(d/"mode.txt").read_text().splitlines()
    messages=read(d/"messages.csv")
    clock=lambda k:int(meta[k])
    row=dict(trial=d.name,mode=mode,transport=transport,input=trial,exit=int((d/"exit.txt").read_text()),
             ms=round((clock("end")-clock("begin"))*1000/clock("hz"),3),scheduled_ms=meta["scheduled_ms"],
             strokes=meta["strokes"],events=meta["events"],capture_frames=len(frames),min_stroke_path3=round(min(per),2) if per else "",
             mean_stroke_path3=round(np.mean(per),2) if per else "",endpoints3=round(100*np.mean(np.asarray(endpoints)<=3),2) if per else "",
             max_offpath_px=round(worst,2) if per else "",new_blue_pixels=len(cloud),
             max_os_pointer_excursion_px=round(float(np.max(np.linalg.norm(pointer-init,axis=1))),2),
             sample_ctrl_high=sum(int(f["ctrl"]) for f in frames),sample_lmb_high=sum(int(f["left"]) for f in frames),
             sample_rmb_high=sum(int(f["right"]) for f in frames),final_ctrl=meta["final_ctrl"],final_left=meta["final_left"],final_right=meta["final_right"],
             failed_messages=sum(f["ok"]!="1" for f in messages),client=client)
    rows.append(row)
    # Source pixel crops kept distinct from the computed union.
    panel=Image.new("RGB",(w*4,h+22),"#161b22");draw=ImageDraw.Draw(panel)
    for i,(label,f) in enumerate((("Before",images[0]),("During",images[len(images)//2]),("After",images[-1]))):
        panel.paste(Image.fromarray(np.uint8(f)),(w*i,22));draw.text((w*i+3,2),label,font=font,fill="white")
    main=np.uint8(np.clip(before*.50,0,255));main[union]=[68,155,245]
    panel.paste(Image.fromarray(main),(w*3,22))
    draw.text((w*3+3,2),"Blue novelty / plan",font=font,fill="white")
    for st in paths.values():
        draw.line([(w*3+x-l,y-t+22) for x,y in st],fill="#ffd08f",width=1)
    panel.save(previews/(d.name+".png"),optimize=True)
write(root/"TRIALS.csv",rows)
print(len(rows),"verified frame sets; optical metrics are proxies, not a client event trace")
