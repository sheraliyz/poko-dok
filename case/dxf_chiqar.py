"""OpenSCAD detallaridan lazer uchun DXF chiqaradi: har rang uchun bitta fayl, detallar kerakli sonda joylashtirilgan.
  python3 dxf_chiqar.py [chiqish papkasi] [-D 't=2.8' ...]      kerak: openscad, pip install ezdxf shapely numpy
Birlik mm, hammasi CUT qatlamida: yopiq polilinialar va haqiqiy aylanalar.
Har detal tashqi (koʻrinadigan) yuzidan chizilgan: bir tomoni xira listda xira tomon yuqoriga qarab kesiladi."""
import sys, os, re, subprocess, json
import numpy as np, ezdxf
from shapely.geometry import Polygon, box
from shapely.affinity import translate, rotate, scale
SHU = os.path.dirname(os.path.abspath(__file__)); SCAD = os.environ.get("OPENSCAD", "openscad")
defs = [x for i, x in enumerate(sys.argv) if i and sys.argv[i-1] == "-D"]; arg = [x for i, x in enumerate(sys.argv[1:], 1) if x != "-D" and sys.argv[i-1] != "-D"]
CHIQ = arg[0] if arg else SHU + "/dxf"; os.makedirs(CHIQ, exist_ok=True); ORA, CHET = 4, 6      # detallar orasi va list cheti, mm
RANG = [("1-qora", [("qopqoq", 1), ("old_devor", 1), ("orqa_devor", 1), ("chap_devor", 1), ("ong_devor", 1), ("supa", 1), ("sahna", 1), ("ulagich_plastina", 1), ("koprik", 2), ("oled_planka", 1), ("quloq", 2), ("shayba", 4)]),
        ("2-neon-yashil", [("asos", 1), ("hoshiya", 1), ("panjara", 1), ("yozuv_orqa", 1)])]
# Listning eni: joylashtirish shu enlardan eng kam yuza chiqadiganini tanlaydi
ENLAR = [200, 280, 300, 360, 400, 450, 480, 500, 545, 580, 600, 700, 800]
def shakl(q):
    f = f"{CHIQ}/.{q}.svg"; r = subprocess.run([SCAD, "-o", f, "-D", f'qism="d2:{q}"', *sum((["-D", d] for d in defs), []), SHU + "/keng.scad"], capture_output=True, text=True)
    if not os.path.exists(f): sys.exit(r.stderr[-800:])
    d = re.search(r'<path d="([^"]+)"', open(f).read(), re.S).group(1); os.remove(f); H = []
    for h in d.split("M")[1:]:
        n = np.array([[float(x) for x in w.split(",")] for w in re.findall(r"-?[\d.eE+-]+,-?[\d.eE+-]+", h)]); n[:, 1] *= -1; H.append(n)
    P = sorted((Polygon(n) for n in H), key=lambda p: -p.area); assert all(P[0].contains(p) for p in P[1:]), q
    p = Polygon(P[0].exterior.coords, [x.exterior.coords for x in P[1:]]); assert p.is_valid, q; return scale(p, -1, 1, origin=(0, 0)) if q == "orqa_devor" else p      # modelda orqa devor ichkaridan chizilgan
def aylana(k):          # halqa aylanami: (markaz, radius) yoki None
    n = np.array(k.coords)[:-1]
    if len(n) < 20: return None
    c = (n.max(0) + n.min(0))/2; r = np.hypot(*(n - c).T); return (c, r.mean()) if np.ptp(r) < .012 else None
def joyla(E):           # E: [(nom, shakl)] -> [(nom, joylashgan shakl)], eni, boʻyi.  Katta detallar oldin; kichigi katta teshikka ham kiradi
    eng = None
    for W in ENLAR:
        J, ok = [], True
        for nom, p in sorted(E, key=lambda e: -max(e[1].bounds[2]-e[1].bounds[0], e[1].bounds[3]-e[1].bounds[1])*1e4 - e[1].area):
            T = None
            for b in (0, 90):
                q = rotate(p, b, origin=(0, 0)); q = translate(q, -q.bounds[0], -q.bounds[1]); w, h = q.bounds[2:]
                if w + 2*CHET > W: continue
                X = {CHET} | {j.bounds[2] + ORA for _, j in J} | {j.bounds[0] for _, j in J}; Y = {CHET} | {j.bounds[3] + ORA for _, j in J} | {j.bounds[1] for _, j in J}
                for _, j in J:      # katta teshiklar ichi
                    for k in j.interiors:
                        k = Polygon(k)
                        if k.area > 9000: cx, cy = k.centroid.coords[0]; X |= {cx - w/2}; Y |= {cy - h/2, cy + ORA/2, cy - h - ORA/2}
                for y in sorted(Y):
                    if T and y + h >= T[0]: break
                    for x in sorted(X):
                        if x + w + CHET > W: break
                        s = translate(q, x, y); g = box(*s.bounds).buffer(ORA - .01, join_style=2)
                        if all(not g.intersects(j) or not s.buffer(ORA - .02).intersects(j) for _, j in J): T = (y + h, x, s); break
            if not T: ok = False; break
            J.append((nom, T[2]))
        if ok:
            H = max(j.bounds[3] for _, j in J) + CHET; W1 = max(j.bounds[2] for _, j in J) + CHET
            if not eng or W1*H < eng[1]*eng[2] - 1: eng = (J, W1, H)
    return eng
if __name__ == "__main__":
    K = {q: shakl(q) for _, E in RANG for q, _ in E}; HIS = {}
    for nom, E in RANG:
        J, W, H = joyla([(q, K[q]) for q, n in E for _ in range(n)]); doc = ezdxf.new("R2000", setup=False); doc.units = ezdxf.units.MM; doc.header["$INSUNITS"] = 4; doc.header["$MEASUREMENT"] = 1
        doc.layers.add("CUT", color=1); m = doc.modelspace(); L = N = 0
        for q, p in J:
            for k in (p.exterior, *p.interiors):
                a = aylana(k); L += k.length; N += 1
                if a: m.add_circle(tuple(a[0]), a[1], dxfattribs={"layer": "CUT"})
                else: m.add_lwpolyline([(round(x, 3), round(y, 3)) for x, y in list(k.coords)[:-1]], close=True, dxfattribs={"layer": "CUT"})
        f = f"{CHIQ}/{nom}.dxf"; doc.saveas(f); S = sum(p.area for _, p in J)
        HIS[nom] = dict(detal=len(J), list=[round(W), round(H)], yuza_sm2=round(S/100), kesish_m=round(L/1000, 1), kontur=N, gramm=round(S*2.7*1.19/1000), joy=[(q, [[(round(x, 2), round(y, 2)) for x, y in k.coords] for k in (p.exterior, *p.interiors)]) for q, p in J])
        print(f"{nom:12} {len(J):2} ta detal  list {W:.0f} × {H:.0f} mm  kesish {L/1000:.1f} m  {HIS[nom]['gramm']} g")
    json.dump(HIS, open(CHIQ + "/.hisob.json", "w")); print("Jami:", sum(h["detal"] for h in HIS.values()), "ta detal,", round(sum(h["kesish_m"] for h in HIS.values()), 1), "m kesish,", sum(h["gramm"] for h in HIS.values()), "g,", round(sum(h["list"][0]*h["list"][1] for h in HIS.values())/1e6, 3), "m² list")
