"""Chizma t = 2.7 mm da, list esa boshqa qalinlikda boʻlsa detallar sigʻadimi?   k3d_qalin.py 2.6,2.8,2.9 ['bosh_t=0.4' ...]
Har plita oʻz uyasining oʻrtasida turadi, ustidagi narsalar qalinlik farqiga suriladi."""
import sys, itertools
TH = [float(x) for x in sys.argv[1].split(",")]; YOLSIZ = "yolsiz" in sys.argv; sys.argv = ["k3d.py", *[x for x in sys.argv[2:] if x != "yolsiz"]]
import os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import k3d, trimesh, numpy as np, manifold3d as m3
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
t, H, xw, yw = 2.7, 150, 126.5, 84.5; xi, yi = xw - t, yw - t; th = t
XOM = {}
def xom(q):
    if q not in XOM: m = trimesh.load(k3d.render(q), process=False, force="mesh"); XOM[q] = (np.asarray(m.vertices, float), np.asarray(m.faces, np.uint32))
    return XOM[q]
def surish(q, v):
    d = th - t; v = v.copy()
    def pl(o, a, b): v[:, o] = b + (v[:, o] - a)*th/t
    if q == "asos": pl(2, -t, -th)
    elif q == "hoshiya": pl(2, H, H)
    elif q == "qopqoq": pl(2, H + t, H + th)
    elif q == "supa": pl(2, 25, 25)
    elif q == "old_devor": pl(1, -yw, -yw - d/2)
    elif q in ("yozuv_orqa", "shayba"): pl(1, -yi, -yi + d/2)
    elif q == "oled_planka": a = v[:, 1].min(); pl(1, a, a + d/2)
    elif q == "orqa_devor": pl(1, yi, yi - d/2)
    elif q == "ulagich_plastina": pl(1, yw, yw + d/2)
    elif q == "chap_devor": pl(0, -xw, -xw - d/2)
    elif q == "panjara": pl(0, -xi, -xi + d/2)
    elif q == "ong_devor": pl(0, xi, xi - d/2)
    elif q == "sahna": pl(1, -8, -8 - d/2); v[:, 2] += d
    elif q == "koprik": a = v[:, 1].min(); pl(1, a, a - 1.5*d); v[:, 2] += d
    elif q == "quloq":
        c = np.where(v[:, 0] > 62, 87., 37.); v[:, 0] = c + (v[:, 0] - c)*th/t; v[:, 1] += d/2
    elif q in ("m:ventilyator", "m:parrak"): v[:, 0] += 1.5*d
    elif q in ("m:telefon", "m:ekran", "m:radiator"): v += [0, -d/2, d]
    elif q == "m:modullar": v += [0, d/2, d]
    elif q == "m:orqa_modul": v[:, 1] -= d/2
    elif q == "m:ulagich": v[:, 1] += d/2
    elif q in ("m:old", "m:oldplata"): v[:, 1] += d/2
    elif q == "m:oyoq": v[:, 2] -= d
    elif q == "m:shpilka": v[(v[:, 2] <= -t + .01) & (v[:, 2] > -t - 1.5), 2] -= d      # asos ostidagi shaybalar list bilan pastga tushadi
    return v
def yukla(q):
    v, f = xom(q); return m3.Manifold(m3.Mesh(np.asarray(surish(q, v), np.float32), f)).decompose() if len(f) else []
k3d.yukla = yukla; TASH = {"m:gayka", "m:vint", "m:vint_old", "m:vint_fan", "m:vilka"}        # vintlar va gaykalar list bilan birga suriladi
P = [q for q in k3d.D + ["m:" + k for k in k3d.MK] if q not in TASH]; YOL = [(n, [q for q in S if q not in TASH], [q for q in Q if q not in TASH], k) for n, S, Q, k in k3d.YOL]
if __name__ == "__main__":
    with ThreadPoolExecutor(3) as ex: list(ex.map(k3d.render, P))
    for q in P: xom(q)
    print("Parametrlar:", *(sys.argv[1:] or ["params.scad dagidek"]))
    for th in TH:
        M = {q: yukla(q) for q in P}; N = []
        for x, y in itertools.combinations(P, 2):
            if {x, y} in k3d.VAR: continue
            for q, v in k3d.kes(x, M[x], {y: M[y]}, lambda m: m).items(): N.append(f"{x}×{y} {v:.1f} mm³")
        R = []
        if not YOLSIZ and not N:
            with ProcessPoolExecutor(3) as ex: R = [f"{n}: " + ", ".join(f"{a}×{b}" for a, b in X) for n, X in ex.map(k3d.yol, YOL) if X]
        print(f"  list {th:.2f} mm: " + ("✗ " + "; ".join(N[:5]) + (f" … jami {len(N)}" if len(N) > 5 else "") if N else "tegmaydi" + ("" if YOLSIZ else ", yigʻish " + ("✗ " + " | ".join(R) if R else "✓ 9 qadam"))), flush=True)
