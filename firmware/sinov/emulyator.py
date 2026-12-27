#!/usr/bin/env python3
"""Haqiqiy proshivkani ESP32-S3 emulyatorida boshidan oxirigacha sinaydi (faqat standart kutubxona).

   emulyator.py QEMU_SKRIPT PORT NOM APP_BIN
   QEMU_SKRIPT PORT NOM  buyrugʻi emulyatorni ishga tushiradi, UART NOM.sock da boʻladi.
"""
import base64, hashlib, http.client, json, os, socket, struct, subprocess, sys, threading, time

SKRIPT, PORT, NOM, APP = os.path.abspath(sys.argv[1]), int(sys.argv[2]), sys.argv[3], sys.argv[4]
JOY = os.path.dirname(SKRIPT)
if "SIM" in os.environ: os.environ["SIM"] = os.path.abspath(os.environ["SIM"])   # qemu.sh boshqa papkadan ishga tushadi
xato = jami = 0
ISHLAYAPTI = None


def tek(shart, nima):
    global xato, jami
    jami += 1
    if not shart:
        xato += 1
        print("XATO:", nima, flush=True)
    return shart


class Emulyator:
    def __init__(self):
        self.p = subprocess.Popen([SKRIPT, str(PORT), NOM], stdout=subprocess.DEVNULL, stderr=open(f"{JOY}/{NOM}.err", "a"), cwd=JOY)
        global ISHLAYAPTI; ISHLAYAPTI = self
        self.uart, self.qulf = b"", threading.Lock()
        for _ in range(100):
            try:
                self.s = socket.socket(socket.AF_UNIX); self.s.connect(f"{JOY}/{NOM}.sock"); break
            except OSError:
                time.sleep(0.05)
        threading.Thread(target=self.oqi, daemon=True).start()

    def oqi(self):
        while True:
            try: b = self.s.recv(65536)
            except OSError: return
            if not b: return
            with self.qulf: self.uart += b

    def yoz(self, m): self.s.sendall((json.dumps(m) + "\n").encode())
    def belgi(self):
        with self.qulf: return len(self.uart)
    def matn(self, boshi=0):
        with self.qulf: return self.uart[boshi:].decode(errors="replace")
    def hid(self, boshi=0): return [q[4:].strip() for q in self.matn(boshi).splitlines() if q.startswith("HID ")]
    def kut(self, nima, sek=10, boshi=0):
        t = time.time()
        while time.time() - t < sek:
            if nima in self.matn(boshi): return True
            time.sleep(0.02)
        return False
    def tayyor(self, sek=25):
        t = time.time()
        while time.time() - t < sek:
            try: return api("GET", "/api/info")[1]
            except OSError: time.sleep(0.15)
        raise SystemExit("emulyator javob bermadi:\n" + self.matn()[-1500:])
    def ochir(self): self.p.terminate(); self.p.wait(); self.s.close()


def api(usul, yol, tana=None, bosh=None, vaqt=8):
    c = http.client.HTTPConnection("127.0.0.1", PORT, timeout=vaqt)
    try:
        c.request(usul, yol, body=json.dumps(tana) if isinstance(tana, dict) else tana, headers=bosh or {})
        r = c.getresponse(); b = r.read()
        try: j = json.loads(b)
        except ValueError: j = {"_": b, "_loc": r.getheader("Location")}
        return r.status, j
    finally:
        c.close()


class WS:
    def __init__(self, origin=None, host=None):
        self.s = socket.create_connection(("127.0.0.1", PORT), timeout=6); self.b = b""
        k = base64.b64encode(os.urandom(16)).decode()
        self.s.sendall((f"GET /ws HTTP/1.1\r\nHost: {host or f'127.0.0.1:{PORT}'}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                        f"Sec-WebSocket-Key: {k}\r\nSec-WebSocket-Version: 13\r\n" + (f"Origin: {origin}\r\n" if origin else "") + "\r\n").encode())
        while b"\r\n\r\n" not in self.b:
            d = self.s.recv(4096)
            if not d: raise ConnectionError("rad etildi")
            self.b += d
        bosh, self.b = self.b.split(b"\r\n\r\n", 1)
        if b" 101 " not in bosh.split(b"\r\n")[0]: raise ConnectionError(bosh[:80])
        kutilgan = base64.b64encode(hashlib.sha1((k + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").encode()).digest())
        if kutilgan not in bosh: raise ConnectionError("Accept xato")

    def kadr(self, tana, op=1):
        n, nq = len(tana), os.urandom(4)
        u = bytes([0x80 | op]) + (bytes([0x80 | n]) if n < 126 else bytes([0xFE]) + struct.pack(">H", n) if n < 65536 else bytes([0xFF]) + struct.pack(">Q", n))
        self.s.sendall(u + nq + bytes(c ^ nq[i & 3] for i, c in enumerate(tana)))
    def yoz(self, m): self.kadr(json.dumps(m, ensure_ascii=False).encode())
    def _n(self, n):
        while len(self.b) < n:
            d = self.s.recv(65536)
            if not d: raise ConnectionError("yopildi")
            self.b += d
        r, self.b = self.b[:n], self.b[n:]; return r
    def ol(self, vaqt=6):
        self.s.settimeout(vaqt)
        a, n = self._n(2); n &= 127
        if n == 126: n = struct.unpack(">H", self._n(2))[0]
        elif n == 127: n = struct.unpack(">Q", self._n(8))[0]
        t = self._n(n)
        if a & 15 == 8: raise ConnectionError("yopildi")
        return json.loads(t) if a & 15 == 1 else self.ol(vaqt)
    def kut(self, shart, vaqt=10):
        t = time.time()
        while time.time() - t < vaqt:
            m = self.ol(vaqt)
            if shart(m): return m
        raise TimeoutError
    def sora(self, m, vaqt=15):
        self.i = getattr(self, "i", 0) + 1; self.yoz({**m, "id": self.i})
        return self.kut(lambda r: r.get("id") == self.i, vaqt)
    def yop(self): self.s.close()


def kirgan(kalit):
    w = WS(); w.yoz({"t": "hello", "key": kalit}); r = w.kut(lambda m: m["t"] == "hello"); tek(r["ok"], "kalit bilan kirish"); return w, r


def rad(f):
    try: f(); return False
    except (ConnectionError, OSError, TimeoutError): return True


def main():
    boshi = time.time()
    e = Emulyator(); i = e.tayyor()
    tek(i["pin"] is False and i["setup"] is True, "yangi qurilma sozlanmagan holatda boshlanadi")

    # --- Birinchi sozlash
    s, j = api("GET", "/api/scan"); tek(s == 200 and [x["ssid"] for x in j["list"]][2] == 'Qoʻshni "kafe"', "tarmoqlar roʻyxati")
    for tana, sabab in (({"ssid": "Uy WiFi", "pass": "togri-parol"}, "PIN"), ({"ssid": "Uy WiFi", "pass": "qisqa", "pin": "4821"}, "8 tadan"), ({"pin": "4821"}, "tanlang"), ({"ssid": "Uy WiFi", "pass": "togri-parol", "pin": "48a1"}, "PIN")):
        s, j = api("POST", "/api/wifi", tana); tek(s == 400 and sabab in j.get("err", ""), f"notoʻgʻri sozlama rad etiladi: {tana} -> {s} {j}")
    s, _ = api("POST", "/api/wifi", "buzuq json"); tek(s == 400, "buzuq JSON rad etiladi")
    def ulan(parol, pin):
        s, _ = api("POST", "/api/wifi", {"ssid": "Uy WiFi", "pass": parol, "pin": pin}); tek(s == 200, "ulanish boshlandi")
        for _ in range(60):
            i = api("GET", "/api/info")[1]
            if i["phase"] in ("failed", "online"): return i
            time.sleep(0.1)
    i = ulan("xato-parol", "4821"); tek(i["phase"] == "failed" and "parol" in i["err"] and i["pin"] is False, "xato parol sababi aytiladi, PIN saqlanmaydi")
    i = ulan("togri-parol", "4821"); tek(i["phase"] == "online" and i["ip"] and i["pin"] is True, "ulanadi va PIN saqlanadi")

    # --- Himoya
    tek(api("GET", "/api/scan")[0] == 401 and api("POST", "/api/wifi", {"ssid": "x", "pass": "", "pin": "1111"})[0] == 401, "sozlangach kalitsiz oʻzgartirib boʻlmaydi")
    tek(api("POST", "/api/reset")[0] == 401 and api("POST", "/api/update", b"x" * 200000)[0] == 401, "kalitsiz tiklash va yangilash yoʻq")
    tek(rad(lambda: WS(origin="http://yomon.uz")), "begona saytdan WebSocket rad etiladi")
    tek(rad(lambda: WS(origin="http://yomon.uz", host="yomon.uz")), "begona nom bilan (DNS rebinding) rad etiladi")
    s, j = api("GET", "/", bosh={"Host": "captive.apple.com"}); tek(s == 302 and j["_loc"] == "http://192.168.4.1/", "iPhone portali sozlash sahifasiga yoʻnaladi")
    w = WS(origin=f"http://127.0.0.1:{PORT}"); w.yoz({"t": "key", "k": "A", "id": 1}); tek("PIN" in w.ol()["err"], "PIN siz buyruq bajarilmaydi")
    w.yoz({"t": "hello", "key": "0" * 32}); tek(w.ol()["ok"] is False, "xato kalit")
    w.yoz({"t": "pin", "pin": "0000"}); r = w.ol(); tek(r["ok"] is False and r["left"] == 4, "xato PIN sanaladi")
    w.yoz({"t": "pin", "pin": "4821"}); r = w.ol(); kalit = r.get("key", ""); tek(len(kalit) == 32, "toʻgʻri PIN kalit beradi")
    w.yoz({"t": "hello", "key": kalit}); r = w.ol(); tek(r["ok"] and r["cfg"]["actions"][0]["id"] == "youtube" and r["ver"], "kirish")
    tek(w.kut(lambda m: m["t"] == "st")["usb"] == 1, "holat keladi")
    xotira0 = r["heap"]

    # --- Buyruqlar S22 ga aynan kerakli tugmalar boʻlib boradi
    b = e.belgi(); r = w.sora({"t": "run", "a": "youtube"}, 20); tek(r["t"] == "done", "YouTube ssenariysi tugadi"); time.sleep(0.15); H = e.hid(b)
    kerak = ["K 08 05", "K 00 00", "K 01 0F", "K 00 00"] + sum(([f"K 00 {k:02X}", "K 00 00"] for k in [0x1C, 0x12, 0x18, 0x17, 0x18, 0x05, 0x08, 0x37, 0x06, 0x12, 0x10, 0x28]), [])
    tek(H == kerak, f"META+B, CTRL+L, youtube.com, ENTER\n   {H}")
    b = e.belgi(); w.sora({"t": "ck", "b": 1, "n": 2}); w.sora({"t": "tap", "x": 0.5, "y": 0.25}); w.sora({"t": "med", "k": "VOL_UP"}); w.sora({"t": "sys", "k": "WAKE"}); time.sleep(0.15)
    tek(e.hid(b) == ["P 1 0 0 0 0", "P 0 0 0 0 0"] * 2 + ["T 1 16384 8192", "T 0 16384 8192", "M 0E9", "M 000", "S 3", "S 0"], f"bosish, sensor, ovoz, uygʻotish {e.hid(b)}")
    r = w.sora({"t": "txt", "s": "Salom oʻzbek ж", "enter": True}); tek(r["t"] == "done" and r["skip"] == 1, "yozilmagan harf soni aytiladi")
    tek("err" in w.sora({"t": "key", "k": "YOQ"}) and "err" in w.sora({"t": "run", "a": "yoq"}) and "err" in w.sora({"t": "bema"}), "xato buyruqlarga sabab aytiladi")

    # --- Sichqoncha: soniyasiga 120 ta xabar, hech bir siljish yoʻqolmaydi. Ikkinchi telefon ham ulangan.
    w2, _ = kirgan(kalit); b = e.belgi(); X = Y = 0; t0 = time.time()
    for n in range(600):
        x, y = (n * 7) % 23 - 9, (n * 5) % 31 - 15; X += x; Y += y; (w if n % 3 else w2).yoz({"t": "mv", "x": x, "y": y})
        k = t0 + n / 120 - time.time()
        if k > 0: time.sleep(k)
    t1 = time.time(); w.sora({"t": "key", "k": "F12"}); kech = time.time() - t1; time.sleep(0.4)
    P = [list(map(int, q.split()[1:])) for q in e.hid(b) if q[0] == "P"]
    tek((sum(p[1] for p in P), sum(p[2] for p in P)) == (X, Y), f"siljishlar yigʻindisi {sum(p[1] for p in P), sum(p[2] for p in P)} != {X, Y}")
    tek(kech < 0.6, f"oqimdan keyin javob {kech:.2f} s")
    # Sudrab turganda telefon yoʻqolsa, tugma qoʻyib yuboriladi
    w2.yoz({"t": "bt", "b": 1, "d": 1}); time.sleep(0.3); b = e.belgi(); w2.yop(); time.sleep(0.8); tek("P 0 0 0 0 0" in e.hid(b), "telefon uzilsa sudrash tugaydi")

    # --- Sim orqali (kompyuter, MCP)
    b = e.belgi(); e.yoz({"t": "txt", "s": "ab", "id": 77}); tek(e.kut('{"t":"done","id":77}', 5, b), "UART orqali buyruq bajariladi"); tek("K 00 04" in e.hid(b), "UART dan kelgan matn yoziladi")
    e.s.sendall(b"oddiy yozuv\n{buzuq\n" + b"{" * 20000 + b"\n"); e.yoz({"t": "get"}); tek(e.kut('"t":"hello"', 5, b), "UART dagi axlat xalaqit bermaydi")

    # --- Sozlama saqlanadi va oʻchirib yoqilganda qoladi
    cfg = {"name": "Zal", "speed": 2, "natural": False, "actions": [{"id": "youtube", "name": "YouTube", "show": True, "steps": ["key META+ENTER", "wait 100", "tap 12.5 93"]}]}
    tek(w.sora({"t": "cfg", "cfg": cfg})["t"] == "ok", "sozlama saqlanadi")
    r = w.sora({"t": "cfg", "cfg": {**cfg, "actions": [{"id": "a", "name": "A", "steps": ["key YOQ"]}]}}); tek("«YOQ»" in r["err"], "xato qadam sababi aytiladi")
    tek(w.sora({"t": "pinset", "old": "4821", "new": "77777"})["t"] == "ok", "PIN almashdi"); w.yop()
    w = WS(); w.yoz({"t": "hello", "key": kalit}); tek(w.ol()["ok"] is False, "eski kalit bekor boʻldi"); w.yoz({"t": "pin", "pin": "77777"}); kalit = w.ol()["key"]; w.yop()

    # --- Buzuq soʻrovlar qurilmani yiqitmaydi
    b = e.belgi()
    for tana in (b"\x00\xff\xfe", b"{" * 3000, b'{"t":' + b"[" * 3000, b'{"t":"txt","s":"' + b"a" * 11000 + b'"}', json.dumps({"t": "try", "steps": ["wait 1"] * 500}).encode()):
        w, _ = kirgan(kalit); w.kadr(tana)
        try: w.ol(3)
        except (ConnectionError, OSError): pass
        w.yop()
    w, _ = kirgan(kalit); tek(rad(lambda: (w.kadr(b"a" * 60000), [w.ol(3) for _ in range(9)])), "haddan katta xabar ulanishni yopadi"); w.yop()
    for xom in (b"GET / HTTP/1.1\r\n" + b"X: " + b"a" * 9000 + b"\r\n\r\n", b"\x16\x03\x01\x02\x00\x01\x00", b"GET " + b"/a" * 2000 + b" HTTP/1.1\r\n\r\n", b"POST /api/wifi HTTP/1.1\r\nHost: 1.1.1.1\r\nContent-Length: 99999999\r\n\r\n"):
        c = socket.create_connection(("127.0.0.1", PORT), timeout=3); c.sendall(xom)
        try: c.recv(500)
        except OSError: pass
        c.close()
    ochiq = []  # PIN siz ulanib olganlar joyni band qila olmaydi
    for _ in range(15):
        try: ochiq.append(WS())
        except ConnectionError: pass
    tek(len(ochiq) <= 8, f"WebSocket soni cheklangan: {len(ochiq)}"); ochiq.pop().yop(); time.sleep(0.3)
    w, r = kirgan(kalit); tek(w.sora({"t": "key", "k": "A"})["t"] == "done", "koʻp ulanishdan keyin ham ishlaydi"); [c.yop() for c in ochiq]
    time.sleep(3); w.yoz({"t": "get"}); r = w.kut(lambda m: m["t"] == "hello"); tek(xotira0 - r["heap"] < 12000, f"xotira oqmaydi: {xotira0} -> {r['heap']}")
    tek("ESP-ROM" not in e.matn(b) and "Guru" not in e.matn(b), "bu orada qayta yuklanmadi")

    # --- Yangilash
    h = {"X-Key": kalit}; app = open(APP, "rb").read()
    s, j = api("POST", "/api/update", b"\xe9" + os.urandom(150000), h, 20); tek(s == 400 and "yangilash" in j["err"], f"begona fayl rad etiladi {s} {j}")
    buzuq = bytearray(app); buzuq[len(app) // 2] ^= 0xFF
    try: s, j = api("POST", "/api/update", bytes(buzuq), h, 60); tek(s == 400 and "buzilgan" in j["err"], f"buzilgan fayl rad etiladi {s} {j}")
    except OSError as x: tek(False, f"buzilgan faylga javob kelmadi: {x}")
    b = e.belgi(); s, j = api("POST", "/api/update", app, h, 60); tek(s == 200, f"yangilash qabul qilindi {s} {j}")
    tek(e.kut('"t":"boot"', 20, b), "yangi versiya yuklandi"); time.sleep(0.5); e.tayyor(); w, r = kirgan(kalit)
    tek(r["cfg"]["name"] == "Zal" and r["cfg"]["natural"] is False and len(r["cfg"]["actions"]) == 1, "sozlamalar yangilashdan keyin ham joyida")
    b = e.belgi(); w.sora({"t": "run", "a": "youtube"}); time.sleep(0.15); tek(e.hid(b) == ["K 08 28", "K 00 00", "T 1 4096 30473", "T 0 4096 30473"], f"oʻzgartirilgan YouTube tugmasi {e.hid(b)}"); w.yop(); e.ochir()

    stek = {}
    for q in e.matn().splitlines():
        if q.startswith("STEK "): n, k = q[5:].rsplit(" ", 1); stek[n] = min(stek.get(n, 1 << 30), int(k))
    tek(all(k > 700 for n, k in stek.items() if n in ("engine", "httpd", "serial", "watch")), "stek zaxirasi yetarli"); print("stekdan qolgan eng kam joy:", {n: k for n, k in stek.items() if not n.startswith("IDLE")})

    # --- Butunlay oʻchirib yoqish (tasdiqlanmagan yangilanish eskisiga qaytadi, sozlama yoʻqolmaydi)
    e = Emulyator(); i = e.tayyor(); tek(i["pin"] is True and i["name"] == "Zal", "oʻchirib yoqilganda sozlama qoladi")
    w, _ = kirgan(kalit); w.yop(); b = e.belgi(); s, _ = api("POST", "/api/reset", None, {"X-Key": kalit}); tek(s == 200 and e.kut('"t":"boot"', 15, b), "Wi-Fi ni almashtirish qayta yuklaydi")
    time.sleep(0.5); i = e.tayyor(); tek(i["pin"] is False and i["setup"] is True and i["name"] == "Zal", "Wi-Fi va PIN oʻchdi, tugmalar qoldi"); e.ochir()
    print(f"{jami} tekshiruv, {xato} xato, {time.time() - boshi:.0f} s, boʻsh xotira {r['heap'] // 1024} KB")
    return 1 if xato else 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception as x:
        print(f"TOʻXTADI: {x!r}\n--- UART:\n" + (ISHLAYAPTI.matn()[-1800:] if ISHLAYAPTI else ""))
        raise
