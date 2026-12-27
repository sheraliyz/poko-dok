#!/usr/bin/env python3
"""Pult sahifasini Safari dvigatelida (WebKit, iPhone oʻlchami) bosib, emulyatordagi proshivka S22 ga nima yuborganini solishtiradi.
   pult.py http://127.0.0.1:PORT/ UART_PORT [rasm papkasi]"""
import asyncio, json, re, socket, sys, threading, time
from playwright.async_api import async_playwright

URL, UART = sys.argv[1], int(sys.argv[2]); xato = jami = 0; uart = [b""]
s = socket.create_connection(("127.0.0.1", UART))
def oqi():
    while True:
        b = s.recv(65536)
        if not b: return
        uart[0] += b
threading.Thread(target=oqi, daemon=True).start()
def hid(b): return [q[4:].strip() for q in uart[0][b:].decode(errors="replace").splitlines() if q.startswith("HID ")]
def tek(shart, nima):
    global xato, jami
    jami += 1
    if not shart: xato += 1; print("XATO:", nima, flush=True)

# Barmoq harakatlari: brauzer ichida haqiqiy PointerEvent lar yaratiladi
BARMOQ = """async ([sel, yollar, qadam, kutish]) => {
  const e = document.querySelector(sel), r = e.getBoundingClientRect(), uyqu = t => new Promise(k => setTimeout(k, t));
  const yub = (tur, id, [x, y]) => e.dispatchEvent(new PointerEvent(tur, {pointerId: id, pointerType: 'touch', isPrimary: id === 1, bubbles: true, cancelable: true, clientX: r.left + x, clientY: r.top + y, buttons: tur === 'pointerup' ? 0 : 1}));
  yollar.forEach((y, i) => yub('pointerdown', i + 1, y[0])); if (kutish) await uyqu(kutish);
  for (let k = 1; k <= qadam; ++k) { await uyqu(16); yollar.forEach((y, i) => yub('pointermove', i + 1, [0, 1].map(a => y[0][a] + (y[1][a] - y[0][a]) * k / qadam))); }
  yollar.forEach((y, i) => yub('pointerup', i + 1, y[1] || y[0]));
}"""

async def main():
    async with async_playwright() as p:
        br = await p.webkit.launch()
        c = await br.new_context(viewport={"width": 375, "height": 720}, device_scale_factor=2, is_mobile=True, has_touch=True)
        c.set_default_timeout(6000); t = await c.new_page(); js = []
        t.on("pageerror", lambda e: js.append(str(e)))
        async def rasm(n):
            if len(sys.argv) > 3: await t.screenshot(path=f"{sys.argv[3]}/{n}.png")
        async def barmoq(sel, yollar, qadam=0, kutish=0): await t.evaluate(BARMOQ, [sel, yollar, qadam, kutish])
        async def natija(ish, kut=0.35):
            b = len(uart[0]); await ish; await asyncio.sleep(kut); return hid(b)
        async def tinch():
            for _ in range(200):
                if not await t.evaluate("holat.busy || document.querySelector('[aria-busy=true]') !== null"): return
                await asyncio.sleep(0.05)

        # Sozlash va kirish
        await t.goto(URL); await t.wait_for_selector(".royxat button")
        await t.locator(".royxat button").nth(0).tap(); await t.locator(".pin").fill("4821"); await t.get_by_text("Ulash", exact=True).tap(); tek("parolini yozing" in await t.locator(".xato").inner_text(), "boʻsh parol darrov aytiladi")
        await t.get_by_label("Wi-Fi paroli").fill("xato-parol"); await t.get_by_text("Ulash", exact=True).tap()
        await t.wait_for_function("document.querySelector('.xato').textContent.includes('parol')", timeout=15000); await rasm("s1")
        await t.get_by_text("Roʻyxatda yoʻq tarmoq").tap(); await t.get_by_label("Wi-Fi nomi").fill("Yashirin"); await t.get_by_label("Wi-Fi paroli").fill("togri-parol"); await rasm("s0"); await t.get_by_text("Ulash", exact=True).tap(); await t.wait_for_selector(".manzil", timeout=15000)
        tek("«Yashirin»" in await t.locator(".varaq").last.inner_text(), "nomi yashirin tarmoqqa ulandi"); await rasm("s0b")
        await t.goto(URL); await t.wait_for_selector(".pin"); await t.locator(".pin").fill("4821"); await t.locator(".katta").tap(); await t.wait_for_selector("body.yoniq", timeout=9000)
        tek(await t.evaluate("document.activeElement.tagName") != "INPUT" and not await t.evaluate("document.querySelector('#pult').inert"), "PIN dan keyin pult ochiladi")

        # Sensorli maydon
        H = await natija(barmoq("#maydon", [[[60, 80], [60, 80]]])); tek(H == ["P 1 0 0 0 0", "P 0 0 0 0 0"], f"tegish = chap tugma {H}")
        await asyncio.sleep(0.4)
        H = await natija(barmoq("#maydon", [[[60, 60], [180, 130]]], 25)); X = sum(int(q.split()[2]) for q in H); Y = sum(int(q.split()[3]) for q in H)
        tek(all(q.startswith("P 0") for q in H) and 90 < X < 420 and 50 < Y < 250 and abs(X / Y - 120 / 70) < 0.25, f"surish: koʻrsatkich yurdi {X, Y}, tugma bosilmadi"); tek(await t.evaluate("document.querySelector('#ishora').classList.contains('ket')"), "yordam yozuvi ketdi")
        H = await natija(barmoq("#maydon", [[[60, 80]], [[120, 90]]])); tek(H == ["P 2 0 0 0 0", "P 0 0 0 0 0"], f"ikki barmoq bilan tegish = oʻng tugma {H}")
        await asyncio.sleep(0.4); H = await natija(barmoq("#maydon", [[[60, 80]]], 0, 700)); tek(H == ["P 2 0 0 0 0", "P 0 0 0 0 0"], f"uzoq bosish = oʻng tugma, bir marta {H}")
        await asyncio.sleep(0.4)
        H = await natija(barmoq("#maydon", [[[60, 80], [62, 82]]], 2)); tek(H == ["P 1 0 0 0 0", "P 0 0 0 0 0"], f"titroq tegish koʻrsatkichni siljitmaydi {H}"); await asyncio.sleep(0.4)
        async def sudra(): await barmoq("#maydon", [[[60, 80]]]); await asyncio.sleep(0.08); await barmoq("#maydon", [[[60, 80], [140, 80]]], 12)
        H = await natija(sudra(), 0.5); tek(H[:2] == ["P 1 0 0 0 0", "P 0 0 0 0 0"] and H[2] == "P 1 0 0 0 0" and H[-1] == "P 0 0 0 0 0" and sum(int(q.split()[2]) for q in H if q.startswith("P 1")) > 50, f"tegib, yana bosib surish = sudrash {H[:4]} … {H[-1]}")
        H = await natija(barmoq("#maydon", [[[60, 60], [60, 170]], [[120, 60], [120, 170]]], 14)); g = sum(int(q.split()[4]) for q in H); tek(4 <= g <= 6 and all(q.split()[1:4] == ["0", "0", "0"] for q in H), f"ikki barmoq bilan aylantirish {g}")
        H = await natija(barmoq("#tasma", [[[26, 200], [26, 40]]], 16), 2.2); g = sum(int(q.split()[4]) for q in H); tek(-60 < g <= -10, f"tirqishlar aylantiradi va inersiya bor {g}")

        # Tugmalar
        async def bos(sel): await t.locator(sel).tap()
        for sel, kerak in (('[data-t="run:back"]', ["M 224", "M 000"]), ('[data-t="run:home"]', ["K 08 28", "K 00 00"]), ('[data-t="run:apps"]', ["K 08 2B", "K 00 00"]), ('[data-t="run:full"]', ["K 00 09", "K 00 00"]), ("#k-ijro", ["M 0CD", "M 000"]), ('[data-t="run:fwd10"]', ["K 00 0F", "K 00 00"]), ('[data-t="med:VOL_UP"]', ["M 0E9", "M 000"])):
            H = await natija(bos(sel)); tek(H == kerak, f"{sel} {H}")
        async def bosib():
            await t.evaluate("document.querySelector('[data-t=\"med:VOL_DOWN\"]').dispatchEvent(new PointerEvent('pointerdown',{bubbles:true}))"); await asyncio.sleep(1.2); await t.evaluate("document.querySelector('[data-t=\"med:VOL_DOWN\"]').dispatchEvent(new PointerEvent('pointerup',{bubbles:true}))")
        H = await natija(bosib()); n = H.count("M 0EA"); tek(5 <= n <= 8 and H[-1] == "M 000", f"ovoz bosib turilsa takrorlanadi: {n}"); H = await natija(asyncio.sleep(0.4)); tek(H == [], "qoʻyib yuborilgach toʻxtaydi")
        await bos("#k-rejim"); H = await natija(bos('[data-t="key:LEFT"]')); tek(H == ["K 00 50", "K 00 00"], f"strelka {H}"); H = await natija(bos('[data-t="key:ENTER"]')); tek(H == ["K 00 28", "K 00 00"], f"OK {H}"); await rasm("s2"); await bos("#k-rejim")
        H = await natija(bos("#k-yt"), 0.9); tek(await t.evaluate("document.querySelector('#k-yt').getAttribute('aria-busy') === 'true' && document.querySelector('#holat span').textContent === 'Bajarilyapti'"), "YouTube ochilayotgani koʻrinadi"); await rasm("s3"); await tinch(); tek(H[:2] == ["K 08 05", "K 00 00"], f"YouTube brauzerda ochiladi {H[:2]}")

        # Qidirish: kirill va oʻzbekcha harflar
        await bos("#k-qidir"); await t.locator(".varaq input").fill("Юлдуз oʻzbek"); b = len(uart[0]); await t.get_by_text("YouTube da qidirish").tap(); await asyncio.sleep(0.8); await tinch(); await asyncio.sleep(0.3)
        kod = {**{0x04 + i: chr(97 + i) for i in range(26)}, **{0x1E + i: "1234567890"[i] for i in range(10)}, 0x37: ".", 0x38: "/", 0x2D: "-", 0x2E: "=", 0x28: "\n"}
        yoz = "".join({"5": "%", "=": "+", "/": "?", "-": "_"}.get(kod[int(q[5:], 16)], kod[int(q[5:], 16)].upper()) if q[2:4] == "02" else kod[int(q[5:], 16)] for q in hid(b) if q[0] == "K" and q[2:4] in ("00", "02") and q[5:] != "00")
        tek(yoz == "youtube.com/results?search_query=%D0%AE%D0%BB%D0%B4%D1%83%D0%B7+o%CA%BBzbek\n", f"qidiruv manzili {yoz!r}")
        await bos("#k-qidir"); tek(await t.get_by_text("Юлдуз oʻzbek").count() == 1, "oldingi qidiruv eslab qolinadi"); await t.locator(".varaq input").fill("abж"); H = await natija(t.get_by_text("Televizorga yozish").tap(), 0.6); tek(H == ["K 00 04", "K 00 00", "K 00 05", "K 00 00"] and "1 ta harf" in await t.locator("#xabar").inner_text(), f"televizorga yozish {H}"); await rasm("s4"); await t.get_by_text("Yopish").tap()

        # Sozlamalar: tezlik, YouTube usuli, yangi tugma
        await bos("#k-sozlama"); await rasm("s5"); tek("[object" not in await t.locator(".varaq").inner_text(), "sozlamalarda begona yozuv yoʻq")
        await t.evaluate("(e => { e.value = 2.5; e.dispatchEvent(new Event('input')); e.dispatchEvent(new Event('change')); })(document.querySelector('input[type=range]'))"); await asyncio.sleep(0.3)
        await t.get_by_text("YouTube qanday ochilsin").tap(); await t.get_by_text("Belgisini bosib").tap(); k = await t.locator(".tv").bounding_box(); await t.touchscreen.tap(k["x"] + k["width"] * 0.25, k["y"] + k["height"] * 0.5); await rasm("s6")
        H = await natija(t.get_by_text("Televizorda sinab koʻrish").tap(), 1.6); m = re.match(r"T 1 (\d+) (\d+)", H[2] if len(H) > 2 else ""); tek(H[:2] == ["K 08 28", "K 00 00"] and m and abs(int(m[1]) / 32767 - 0.25) < 0.02 and abs(int(m[2]) / 32767 - 0.5) < 0.03, f"belgi joyini sinash {H}")
        await t.get_by_text("Saqlash", exact=True).tap(); await asyncio.sleep(0.4); await t.get_by_text("Tugmalarni oʻzgartirish").tap(); await t.get_by_text("Yangi tugma", exact=True).tap(); i = t.locator(".varaq").last; await i.locator("input[type=text]").fill("Kino"); await i.locator("textarea").fill("key META\nbema 5")
        await t.get_by_text("Saqlash", exact=True).tap(); await asyncio.sleep(0.4); tek("2-qator" in await t.locator("#xabar").inner_text(), "xato qadam tushuntiriladi"); await i.locator("textarea").fill("key META\nwait 50\ntext kino"); await rasm("s7"); await t.get_by_text("Saqlash", exact=True).tap(); await asyncio.sleep(0.5)
        tek(await t.locator(".varaq").count() == 2, f"saqlagach tahrir oynasi yopiladi: {await t.locator('.varaq h1').all_inner_texts()} {await t.locator('#xabar').inner_text()}"); await rasm("s7b")
        await t.locator(".varaq .tepa button").last.tap(); await t.locator(".varaq .tepa button").last.tap(); H = await natija(t.locator("#qoshimcha .k", has_text="Kino").tap(), 0.8); tek(H[0] == "K 08 00" and "K 00 0E" in H, f"yangi tugma ishlaydi {H[:3]}")

        # Sahifa yopilib ochilsa: PIN soʻralmaydi, sozlama qurilmada saqlangan
        await t.reload(); await t.wait_for_selector("body.yoniq", timeout=9000); await asyncio.sleep(0.3); tek(await t.evaluate("soz.speed") == 2.5 and await t.locator("#qoshimcha .k", has_text="Kino").count() == 1, "sozlamalar saqlangan"); H = await natija(bos("#k-yt"), 1.6); tek(len(H) == 4 and H[2].startswith("T 1"), f"YouTube endi belgisidan ochiladi {H}"); await rasm("s8")
        # Aloqa uzilib qolsa oʻzi qayta ulanadi
        await t.evaluate("ws.close()"); await asyncio.sleep(0.1); tek(not await t.evaluate("document.body.classList.contains('yoniq')"), "uzilganda chiroq oʻchadi"); await rasm("s9"); await t.wait_for_selector("body.yoniq", timeout=5000)
        # Tugmani va PIN ni almashtirish
        await bos("#k-sozlama"); await t.get_by_text("PIN ni almashtirish").tap(); q = t.locator(".varaq").last.locator("input"); await q.nth(0).fill("0000"); await q.nth(1).fill("9876"); await t.get_by_text("Almashtirish", exact=True).tap(); await asyncio.sleep(0.4); tek("eski PIN" in await t.locator(".varaq").last.inner_text(), "eski PIN tekshiriladi"); await q.nth(0).fill("4821"); await t.get_by_text("Almashtirish", exact=True).tap(); await asyncio.sleep(0.5)
        await t.reload(); await t.wait_for_selector("body.yoniq", timeout=9000); tek(await t.locator(".pin").count() == 0, "PIN ni almashtirgan telefon chiqib ketmaydi")
        tek(js == [], f"sahifada xato yoʻq {js}"); await br.close()
    print(f"{jami} tekshiruv, {xato} xato"); return 1 if xato else 0
try: sys.exit(asyncio.run(main()))
except Exception as x: print("TOʻXTADI:", str(x)[:500]); raise SystemExit(2)
