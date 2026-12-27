"""index.html ichiga pult.js ni joylab, gzip qiladi: siq.py index.html natija.gz"""
import gzip, os, re, sys
manba, natija = sys.argv[1:3]
joy = os.path.dirname(os.path.abspath(manba))
s = open(manba, encoding="utf-8").read()
s = re.sub(r'<script src="([\w.-]+)"></script>', lambda m: "<script>\n" + open(os.path.join(joy, m[1]), encoding="utf-8").read() + "</script>", s)
open(natija, "wb").write(gzip.compress(s.encode(), 9, mtime=0))
