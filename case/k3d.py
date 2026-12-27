"""Keng korpus: 3D toʻqnashuv va yigʻish yoʻli tekshiruvi.   k3d.py ['x=y' ...]"""
import sys, os, subprocess, itertools, time, hashlib, glob
from concurrent.futures import ThreadPoolExecutor, ProcessPoolExecutor
import numpy as np
import tempfile; SHU = os.path.dirname(os.path.abspath(__file__)); SCAD = os.environ.get("OPENSCAD", "openscad"); VAQT = os.path.join(tempfile.gettempdir(), "poko_kesh"); os.makedirs(VAQT, exist_ok=True); K = SHU; DEF = sys.argv[1:]; t0 = time.time()
h0 = hashlib.md5(b"".join(open(f, "rb").read() for f in sorted(glob.glob(K + "/*.scad"))) + repr(DEF).encode()).hexdigest()[:12]; KESH = VAQT; os.makedirs(KESH, exist_ok=True)
D = "asos hoshiya panjara yozuv_orqa qopqoq old_devor orqa_devor chap_devor ong_devor supa sahna ulagich_plastina koprik oled_planka quloq shayba".split()
MK = "ventilyator parrak vint_fan shpilka gayka oyoq ustuncha vint vint_old pcb kond telefon ekran radiator modullar orqa_modul ulagich old oldplata vilka".split()
nm = lambda q: "maket:" + q[2:] if q.startswith("m:") else "joy:" + q
def render(q):
    f = f"{KESH}/{h0}_{nm(q).replace(':', '_')}.off"
    if not os.path.exists(f):
        r = subprocess.run([SCAD, "-o", f, "-D", f'qism="{nm(q)}"', *sum((["-D", d] for d in DEF), []), K + "/keng.scad"], capture_output=True, text=True)
        e = [l for l in r.stderr.splitlines() if "ERROR" in l or "WARNING" in l]
        if e and "is empty" not in e[0]: print("  !", q, e[0][:170])
    return f if os.path.exists(f) else None
def yukla(q):
    import trimesh, manifold3d as m3
    f = render(q)
    if not f or os.path.getsize(f) < 40: return []
    m = trimesh.load(f, process=False, force="mesh"); return m3.Manifold(m3.Mesh(np.asarray(m.vertices, np.float32), np.asarray(m.faces, np.uint32))).decompose() if len(m.faces) else []
# bir-biriga ataylab kiradigan juftlar: rezba, vilka ulagichda
VAR = [{"m:vilka", x} for x in ("m:modullar", "m:telefon", "m:ekran", "m:ulagich", "m:orqa_modul")] + [{"m:vint", "m:ustuncha"}, {"m:vint", "m:ulagich"}, {"m:ventilyator", "m:parrak"}, {"m:shpilka", "m:gayka"}, {"m:ustuncha", "m:pcb"}]
KASS = ["supa", "sahna", "koprik", "m:telefon", "m:ekran", "m:radiator", "m:modullar"]; ORQA = ["orqa_devor", "ulagich_plastina", "m:ulagich", "m:orqa_modul"]; CHAP = ["chap_devor", "panjara", "m:ventilyator", "m:parrak", "m:vint_fan"]
OLD = ["old_devor", "yozuv_orqa", "oled_planka", "shayba", "quloq", "m:old", "m:oldplata", "m:vint_old"]; POL = ["asos", "m:shpilka", "m:ustuncha", "m:pcb", "m:kond"]
YOL = [("PCB ustunchalarga tepadan", ["m:pcb"], ["asos", "m:shpilka"], "z"), ("kasseta (supa, sahna, S22, hub) tepadan", KASS, POL, "z"), ("orqa devor yigʻmasi orqadan", ORQA, POL + KASS, "orqa"), ("chap devor va ventilyator tepadan", CHAP, POL + KASS + ORQA, "z"),
       ("old panel yigʻmasi tepadan", OLD, POL + KASS + ORQA + CHAP, "z"), ("oʻng devor tepadan", ["ong_devor"], POL + KASS + ORQA + CHAP + OLD, "z"), ("yashil hoshiya tepadan", ["hoshiya"], POL + KASS + ORQA + CHAP + OLD + ["ong_devor"], "z30"), ("qopqoq tepadan", ["qopqoq"], POL + KASS + ORQA + CHAP + OLD + ["ong_devor", "hoshiya"], "z30"),
       ("orqa devorni keyin ochish (hoshiya olingan)", ORQA, POL + KASS + CHAP + OLD + ["ong_devor"], "orqa")]
def kes(x, X, Y, f):
    r = {}
    for m in X:
        mm = f(m); b = mm.bounding_box()
        for y, L in Y.items():
            for n in L:
                c = n.bounding_box()
                if any(b[i+3] < c[i] or b[i] > c[i+3] for i in range(3)): continue
                v = (mm ^ n).volume()
                if v > .25: r[(x, y)] = max(r.get((x, y), 0), v)
    return r
def yol(z):
    nom, S, Q, tur = z; s = {q: yukla(q) for q in S}; k = {q: yukla(q) for q in Q}; N = {}
    H = [(lambda d: lambda m: m.translate((0, d, 0)))(float(d)) for d in np.arange(0, 60, 1.0)] if tur == "orqa" else [(lambda d: lambda m: m.translate((0, 0, d)))(float(d)) for d in np.arange(0, 30 if tur == "z30" else 165, 1.5)]
    for f in H:
        for x, X in s.items():
            for q, v in kes(x, X, k, f).items():
                if set(q) not in VAR: N[q] = max(N.get(q, 0), v)
    return nom, N
if __name__ == "__main__":
    H = D + ["m:" + k for k in MK]
    with ThreadPoolExecutor(3) as ex: list(ex.map(render, H))
    M = {q: yukla(q) for q in H}; n = 0; print("Toʻqnashuvlar:")
    for x, y in itertools.combinations(H, 2):
        if {x, y} in VAR: continue
        for q, v in kes(x, M[x], {y: M[y]}, lambda m: m).items():
            n += 1; b = [(a ^ c).bounding_box() for a in M[x] for c in M[y] if (a ^ c).volume() > .25][0]; print(f"  {x} × {y}: {v:.1f} mm³  x {b[0]:.1f}..{b[3]:.1f}  y {b[1]:.1f}..{b[4]:.1f}  z {b[2]:.1f}..{b[5]:.1f}")
    if not n: print("  yoʻq")
    print("Yigʻish yoʻli:")
    with ProcessPoolExecutor(4) as ex:
        for nom, N in ex.map(yol, YOL):
            print(f"  {'✗' if N else '✓'} {nom}"); n += len(N)
            for (x, y), v in sorted(N.items(), key=lambda e: -e[1])[:6]: print(f"       {x} × {y}: {v:.1f} mm³")
    print("NATIJA:", "HAMMASI JOYIDA" if not n else f"{n} ta muammo", f"({time.time()-t0:.0f} s)")
