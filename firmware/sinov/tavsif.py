"""Yigʻilgan proshivkadan USB tavsiflarini ajratib, tuzilishini tekshiradi va C sarlavhasiga yozadi."""
import subprocess, sys, re
elf, chiq = sys.argv[1:3]
nm = subprocess.run(["xtensa-esp32s3-elf-nm", "-S", "-C", elf], capture_output=True, text=True).stdout
S = {}
for q in nm.splitlines():
    m = re.match(r"(\w{8}) (\w{8}) \w \(anonymous namespace\)::(kKeyboard|kMouse|kTouch|kConfig|kDevice)$", q)
    if m: S[m[3]] = (int(m[1], 16), int(m[2], 16))
from elftools.elf.elffile import ELFFile
D = {}
with open(elf, "rb") as f:
    e = ELFFile(f)
    for n, (a, l) in S.items():
        for s in e.iter_sections():
            if s["sh_addr"] <= a < s["sh_addr"] + s["sh_size"] and s["sh_type"] == "SHT_PROGBITS": D[n] = s.data()[a - s["sh_addr"]:a - s["sh_addr"] + l]
d, c = D["kDevice"], D["kConfig"]
print("qurilma:", "USB", hex(d[2] | d[3] << 8), "VID:PID %04x:%04x" % (d[8] | d[9] << 8, d[10] | d[11] << 8), "EP0", d[7])
assert c[0] == 9 and c[1] == 2 and (c[2] | c[3] << 8) == len(c), "umumiy uzunlik xato"
print("konfiguratsiya: %d bayt, %d interfeys, atribut 0x%02x (masofadan uygʻotish %s), %d mA" % (len(c), c[4], c[7], "bor" if c[7] & 0x20 else "yoʻq", c[8] * 2))
i, ep, itf = 9, set(), None
nom = ["kKeyboard", "kMouse", "kTouch"]
while i < len(c):
    l, t = c[i], c[i + 1]
    if t == 4: itf = c[i + 2]; print(f" interfeys {itf}: sinf {c[i+5]} (HID=3), kichik sinf {c[i+6]}, protokol {c[i+7]}")
    elif t == 0x21: r = c[i + 7] | c[i + 8] << 8; assert r == len(D[nom[itf]]), "hisobot tavsifi uzunligi xato"; print(f"   HID {c[i+3]:x}.{c[i+2]:02x}, hisobot tavsifi {r} bayt, haqiqiysiga teng")
    elif t == 5: assert c[i + 2] not in ep; ep.add(c[i + 2]); print(f"   endpoint 0x{c[i+2]:02x} tur {c[i+3]} hajm {c[i+4]} har {c[i+6]} ms")
    i += l
assert i == len(c) and len(ep) == 3
open(chiq, "w").write("".join("static const unsigned char %s[] = {%s};\n" % (n, ",".join(map(str, D[n]))) for n in nom))
