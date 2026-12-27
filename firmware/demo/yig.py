"""Pultning oʻzidan namuna sahifa yigʻadi: proshivkaning web/ papkasi + tv.css + tv.js -> index.html"""
import json, os, re
N = os.path.dirname(os.path.abspath(__file__)); W = next(p for p in (N + "/../web/", N + "/../proshivka/web/") if os.path.isfile(p + "pult.js"))
o = lambda p: open(p, encoding="utf-8").read()
s = o(W + "index.html")
s = s.replace("<title>Poko Dok</title>", '<title>Poko Dok pulti</title>\n<meta name="claude:search" content="Poko Dok uchun telefon pultining ishlaydigan namunasi. Tepada taqlid qilingan televizor, pastda qora va neon yashil sensorli pult: YouTube tugmasi, qidiruv, sichqoncha, ovoz va pauza. TV remote control demo, trackpad remote, DeX remote.">')
s = re.sub(r'<link rel="(manifest|apple-touch-icon|icon)"[^>]*>\n', "", s)
s = s.replace("</style>", o(N + "/tv.css") + "</style>", 1)
tv = '''<section id="tvjoy"><div id="tv" role="img" aria-label="Namuna televizor"><div id="ekran"></div><svg id="kursor" viewBox="0 0 24 24"><path d="M5 2l14 11.500-6.400.8L16 21l-3 1.300-3.300-6.900L5 20z"/></svg><div id="ovoz"><i style="height:40%"></i></div></div><small>Namuna: televizor va S22 taqlid qilingan</small></section>
'''
s = s.replace('<main id="pult"', tv + '<main id="pult"', 1)
js = o(N + "/tv.js").replace("CFG_JSON", json.dumps(json.load(open(N + "/cfg.json")), ensure_ascii=False))
s = s.replace('<script src="pult.js"></script>', "<script>\n" + js + "</script>\n<script>\n" + o(W + "pult.js") + "</script>")
open(N + "/index.html", "w", encoding="utf-8").write(s); print(len(s) // 1024, "KB")
