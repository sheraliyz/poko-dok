"""Keng korpus: 2D detallarni chiqarib tekshirish (bir boʻlaklik, yupqa joy, kesish uzunligi)"""
import subprocess, re, os, sys
import numpy as np
from concurrent.futures import ThreadPoolExecutor
from shapely.geometry import Polygon, LineString
import tempfile; SHU = os.path.dirname(os.path.abspath(__file__)); SCAD = os.environ.get("OPENSCAD", "openscad"); VAQT = os.path.join(tempfile.gettempdir(), "poko_kesh"); os.makedirs(VAQT, exist_ok=True); K = SHU
D = dict(asos=1, hoshiya=1, panjara=1, yozuv_orqa=1, qopqoq=1, old_devor=1, orqa_devor=1, chap_devor=1, ong_devor=1, supa=1, sahna=1, ulagich_plastina=1, koprik=2, oled_planka=1, quloq=2, shayba=2)
def shakl(q):
    f = f"{VAQT}/{q}.svg"; r = subprocess.run([SCAD, "-o", f, "-D", f'qism="d2:{q}"', *sum((["-D", d] for d in sys.argv[1:]), []), K + "/keng.scad"], capture_output=True, text=True)
    e = [l for l in r.stderr.splitlines() if "ERROR" in l or "WARNING" in l]
    if e: print("!", q, e[0][:200])
    s = open(f).read(); H = []
    for h in re.search(r'<path d="([^"]+)"', s, re.S).group(1).split("M")[1:]:
        n = np.array([[float(x) for x in w.split(",")] for w in re.findall(r"-?[\d.eE+-]+,-?[\d.eE+-]+", h)]); n[:, 1] *= -1; H.append(n)
    P = sorted((Polygon(n) for n in H), key=lambda x: -x.area); tash = [x for x in P if not any(y.contains(x) for y in P if y is not x)]
    return q, [Polygon(x.exterior.coords, [y.exterior.coords for y in P if y is not x and x.contains(y)]) for x in tash]
if __name__ == "__main__":
    with ThreadPoolExecutor(3) as ex: R = dict(ex.map(shakl, D))
    S = L = 0
    for q, k in D.items():
        B = R[q]; b = B[0]; c = [LineString(r.coords) for r in (b.exterior, *b.interiors)]; l = sum(x.length for x in c)/1000
        w = min([(c[i].distance(c[j]), j) for i in range(len(c)) for j in range(i+1, len(c))] or [(99, 0)]); boy = next((2*d for d in np.arange(.4, 2.6, .1) if b.buffer(-d).geom_type != "Polygon"), 9)
        x0, y0, x1, y1 = b.bounds; S += b.area*k; L += l*k; o = b.interiors[w[1]-1].centroid if w[1] else b.centroid
        print(f"{q:17}×{k} boʻlak {len(B)}  {x1-x0:6.1f}×{y1-y0:6.1f}  {l:5.2f} m  teshik {len(b.interiors):3}  yupqa {min(w[0], boy):.2f} @({o.x:.0f},{o.y:.0f}){'' if len(B)==1 and b.is_valid and min(w[0], boy) >= 1.45 else '  XATO'}")
    print(f"Jami {sum(D.values())} detal, {S/1e6:.3f} m², kesish {L:.1f} m, {S*2.7*1.19/1e6:.2f} kg")
