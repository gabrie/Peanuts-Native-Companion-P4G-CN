#!/usr/bin/env python3
"""Persona 4 Golden companion adaptation: official 1.0.0 (default canvas
1440x1080, canvas_alt 1240x1080 narrow) -> default canvas 1280x960 (4:3
Lite+), canvas_alt 1240x1080 when:narrow (Thor 8:7 auto) unchanged.
Default rect/wrap_width scaled 8/9; official rect_alt/wrap_width_alt kept
byte-identical, and widgets lacking an alt get rect_alt/wrap_width_alt =
official default values so Thor layout is exactly official. Shared vertical
pixel fields (repeat_dy, row_h, line_gap, gap, bar_w, slice) scaled 8/9 so
repeated rows fit the 960-high canvas; the runtime alt swap only swaps
rect/wrap_width, so on Thor those shared fields run at 8/9 (rows tighter,
no overflow) - known limitation, unverified on Thor. text_scale unchanged
(official uses the same at both canvases, fit_text auto-fits). English UI
unchanged, native module byte-identical. No touch-write toggle exists in
the official package (item use / equipment / Persona change act on tap),
so none is added; back up the save first."""
import json, zipfile, os, hashlib
SRC="/opt/peanuts-work/p4g-src/official/010062B01525C000-Persona4Golden-1.0.0.dsmod.zip"
OUT="/opt/peanuts-work/p4g-src/dist/010062B01525C000-Persona4Golden-1.0.1.dsmod.zip"
S=1280/1440
assert S==960/1080
def sc(v): return int(round(v*S))
zin=zipfile.ZipFile(SRC)
m=json.loads(zin.read("dualscreen/manifest.json"))
assert (m["canvas_w"],m["canvas_h"])==(1440,1080)
assert m["canvas_alt"]=={"w":1240,"h":1080,"when":"narrow"}
assert m["title_id"]=="010062B01525C000"
stats={"rect":0,"rect_alt_added":0,"wrap":0,"wrap_alt_added":0,"repeat_dy":0,"row_h":0,"line_gap":0,"gap":0,"bar_w":0,"slice":0}
def walk(o):
    if isinstance(o,dict):
        if isinstance(o.get("rect"),list) and len(o["rect"])==4:
            x,y,w,h=o["rect"]
            if "rect_alt" not in o:
                o["rect_alt"]=[x,y,w,h]; stats["rect_alt_added"]+=1
            o["rect"]=[sc(x),sc(y),sc(w) if w else 0,sc(h) if h else 0]
            stats["rect"]+=1
        if isinstance(o.get("wrap_width"),(int,float)):
            if "wrap_width_alt" not in o:
                o["wrap_width_alt"]=o["wrap_width"]; stats["wrap_alt_added"]+=1
            o["wrap_width"]=sc(o["wrap_width"]); stats["wrap"]+=1
        for f in ("repeat_dy","row_h","line_gap","gap","bar_w"):
            if isinstance(o.get(f),(int,float)):
                o[f]=sc(o[f]); stats[f]+=1
        if isinstance(o.get("slice"),list):
            o["slice"]=[sc(v) for v in o["slice"]]; stats["slice"]+=1
        for v in o.values(): walk(v)
    elif isinstance(o,list):
        for v in o: walk(v)
walk(m)
m["canvas_w"]=1280; m["canvas_h"]=960; m["min_runtime"]=25
# verify extents
def widgets(o):
    if isinstance(o,dict):
        if "rect" in o: yield o
        for v in o.values(): yield from widgets(v)
    elif isinstance(o,list):
        for v in o: yield from widgets(v)
ws=list(widgets(m))
assert max(w["rect"][0]+w["rect"][2] for w in ws)<=1280
assert max(w["rect"][1]+w["rect"][3] for w in ws)<=960
assert max(w["rect_alt"][0]+w["rect_alt"][2] for w in ws)<=1240
assert max(w["rect_alt"][1]+w["rect_alt"][3] for w in ws)<=1080
manifest=json.dumps(m,ensure_ascii=False,separators=(",",":")).encode()
p=json.loads(zin.read("package.json")); p["version"]="1.0.1"; p["min_runtime"]=25
package=(json.dumps(p,indent=1)+"\n").encode()
os.makedirs(os.path.dirname(OUT),exist_ok=True)
with zipfile.ZipFile(OUT,"w",zipfile.ZIP_DEFLATED) as zout:
    for info in zin.infolist():
        data=zin.read(info.filename)
        if info.filename=="dualscreen/manifest.json": data=manifest
        elif info.filename=="package.json": data=package
        zi=zipfile.ZipInfo(info.filename,date_time=(1980,1,1,0,0,0))
        zi.compress_type=zipfile.ZIP_DEFLATED; zi.external_attr=info.external_attr
        zout.writestr(zi,data)
print(stats)
print("out",OUT,os.path.getsize(OUT),hashlib.sha256(open(OUT,"rb").read()).hexdigest())
