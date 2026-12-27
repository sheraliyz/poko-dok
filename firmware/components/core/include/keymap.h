// Harf va tugma nomlarini USB HID kodlariga aylantirish (US klaviatura tartibi).
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

namespace poko {

// Klaviatura hisobotidagi modifikator bitlari
enum Mod : uint8_t { CTRL = 0x01, SHIFT = 0x02, ALT = 0x04, META = 0x08 };

struct Stroke {
    uint8_t mods = 0;
    uint8_t code = 0;
};

// UTF-8 matndan navbatdagi belgini oʻqiydi. Buzuq bayt U+FFFD boʻlib qaytadi.
bool nextUtf8(const std::string &s, size_t &i, uint32_t &cp);

// Belgini US tartibidagi tugmaga aylantiradi. Kirill harfi kabi yozib boʻlmaydiganida false.
bool charToStroke(uint32_t cp, Stroke &out);

// "CTRL+L", "META", "ENTER" kabi yozuvni oʻqiydi.
bool parseCombo(const std::string &s, Stroke &out);

// "PLAY", "VOL_UP" kabi media tugmasini HID Consumer kodiga aylantiradi.
bool parseMedia(const std::string &s, uint16_t &usage);

// "POWER", "SLEEP", "WAKE": HID System Control hisobotidagi tartib raqami (1..3).
bool parseSystem(const std::string &s, uint8_t &code);

// Istalgan tildagi matnni havolaga qoʻyish uchun %XX koʻrinishiga oʻtkazadi.
std::string urlEncode(const std::string &utf8);

}  // namespace poko
