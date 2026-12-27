#include "keymap.h"

#include <cctype>
#include <cstring>

namespace poko {

bool nextUtf8(const std::string &s, size_t &i, uint32_t &cp) {
    if (i >= s.size()) return false;
    const uint8_t b = s[i];
    int n = b < 0x80 ? 0 : (b >> 5) == 6 ? 1 : (b >> 4) == 14 ? 2 : (b >> 3) == 30 ? 3 : -1;
    if (n < 0 || i + n >= s.size() + (n == 0)) {
        ++i;
        cp = 0xFFFD;
        return true;
    }
    cp = n == 0 ? b : b & (0x3F >> n);
    for (int k = 1; k <= n; ++k) {
        const uint8_t c = s[i + k];
        if ((c & 0xC0) != 0x80) {
            i += k;
            cp = 0xFFFD;
            return true;
        }
        cp = cp << 6 | (c & 0x3F);
    }
    i += n + 1;
    return true;
}

bool charToStroke(uint32_t cp, Stroke &o) {
    // Telefon klaviaturasi qoʻyadigan chiroyli belgilar oddiysiga almashtiriladi.
    switch (cp) {
        case 0x02BB: case 0x02BC: case 0x2018: case 0x2019: case 0x0060: case 0x00B4: cp = '\''; break;
        case 0x201C: case 0x201D: case 0x00AB: case 0x00BB: cp = '"'; break;
        case 0x2013: case 0x2014: case 0x2212: cp = '-'; break;
        case 0x00A0: case 0x202F: cp = ' '; break;
        default: break;
    }
    o = {};
    if (cp >= 'a' && cp <= 'z') { o.code = 0x04 + (cp - 'a'); return true; }
    if (cp >= 'A' && cp <= 'Z') { o.code = 0x04 + (cp - 'A'); o.mods = SHIFT; return true; }
    if (cp >= '1' && cp <= '9') { o.code = 0x1E + (cp - '1'); return true; }
    struct Row { char c; uint8_t code; bool shift; };
    static const Row T[] = {
        {'0', 0x27, false}, {'\n', 0x28, false}, {'\t', 0x2B, false}, {' ', 0x2C, false},
        {'-', 0x2D, false}, {'_', 0x2D, true},   {'=', 0x2E, false},  {'+', 0x2E, true},
        {'[', 0x2F, false}, {'{', 0x2F, true},   {']', 0x30, false},  {'}', 0x30, true},
        {'\\', 0x31, false}, {'|', 0x31, true},  {';', 0x33, false},  {':', 0x33, true},
        {'\'', 0x34, false}, {'"', 0x34, true},  {'~', 0x35, true},   {',', 0x36, false},
        {'<', 0x36, true},  {'.', 0x37, false},  {'>', 0x37, true},   {'/', 0x38, false},
        {'?', 0x38, true},  {'!', 0x1E, true},   {'@', 0x1F, true},   {'#', 0x20, true},
        {'$', 0x21, true},  {'%', 0x22, true},   {'^', 0x23, true},   {'&', 0x24, true},
        {'*', 0x25, true},  {'(', 0x26, true},   {')', 0x27, true},
    };
    if (cp < 0x80)
        for (const Row &r : T)
            if (static_cast<uint32_t>(r.c) == cp) {
                o.code = r.code;
                o.mods = r.shift ? SHIFT : 0;
                return true;
            }
    return false;
}

static std::string upper(const std::string &s) {
    std::string o;
    for (char c : s)
        if (!isspace(static_cast<unsigned char>(c))) o += static_cast<char>(toupper(static_cast<unsigned char>(c)));
    return o;
}

static bool keyByName(const std::string &n, Stroke &o) {
    struct Row { const char *name; uint8_t code; };
    static const Row T[] = {
        {"ENTER", 0x28}, {"ESC", 0x29}, {"BACKSPACE", 0x2A}, {"TAB", 0x2B}, {"SPACE", 0x2C},
        {"PRINT", 0x46}, {"HOME", 0x4A}, {"PAGEUP", 0x4B}, {"DELETE", 0x4C}, {"END", 0x4D},
        {"PAGEDOWN", 0x4E}, {"RIGHT", 0x4F}, {"LEFT", 0x50}, {"DOWN", 0x51}, {"UP", 0x52},
        {"MENU", 0x65}, {"PLUS", 0x2E}, {"MINUS", 0x2D}, {"SLASH", 0x38},
    };
    for (const Row &r : T)
        if (n == r.name) { o.code = r.code; return true; }
    if (n.size() >= 2 && n.size() <= 3 && n[0] == 'F') {
        int f = 0;
        for (size_t i = 1; i < n.size(); ++i) {
            if (!isdigit(static_cast<unsigned char>(n[i]))) return false;
            f = f * 10 + (n[i] - '0');
        }
        if (f >= 1 && f <= 12) { o.code = 0x3A + f - 1; return true; }
        return false;
    }
    if (n.size() == 1) {
        Stroke s;
        const char c = static_cast<char>(tolower(static_cast<unsigned char>(n[0])));
        if (charToStroke(static_cast<uint8_t>(c), s)) { o.code = s.code; o.mods |= s.mods; return true; }
    }
    return false;
}

bool parseCombo(const std::string &in, Stroke &out) {
    const std::string s = upper(in);
    Stroke o;
    size_t i = 0;
    bool any = false;
    while (i <= s.size()) {
        size_t j = s.find('+', i);
        if (j == std::string::npos) j = s.size();
        const std::string p = s.substr(i, j - i);
        if (p.empty() || o.code) return false;  // tugmadan keyin boshqa narsa boʻlmasin
        if (p == "CTRL") o.mods |= CTRL;
        else if (p == "SHIFT") o.mods |= SHIFT;
        else if (p == "ALT") o.mods |= ALT;
        else if (p == "META" || p == "WIN" || p == "CMD") o.mods |= META;
        else if (!keyByName(p, o)) return false;
        any = true;
        i = j + 1;
    }
    if (!any) return false;
    out = o;
    return true;
}

bool parseMedia(const std::string &in, uint16_t &usage) {
    struct Row { const char *name; uint16_t usage; };
    static const Row T[] = {
        {"PLAY", 0xCD}, {"NEXT", 0xB5}, {"PREV", 0xB6}, {"STOP", 0xB7}, {"MUTE", 0xE2},
        {"VOL_UP", 0xE9}, {"VOL_DOWN", 0xEA}, {"HOME", 0x223}, {"BACK", 0x224}, {"SEARCH", 0x221},
    };
    const std::string n = upper(in);
    for (const Row &r : T)
        if (n == r.name) { usage = r.usage; return true; }
    return false;
}

bool parseSystem(const std::string &in, uint8_t &code) {
    const std::string n = upper(in);
    if (n == "POWER") code = 1;
    else if (n == "SLEEP") code = 2;
    else if (n == "WAKE") code = 3;
    else return false;
    return true;
}

std::string urlEncode(const std::string &s) {
    static const char H[] = "0123456789ABCDEF";
    std::string o;
    for (unsigned char c : s) {
        if (isalnum(c) || (c && strchr("-_.~", c))) o += static_cast<char>(c);
        else if (c == ' ') o += '+';
        else { o += '%'; o += H[c >> 4]; o += H[c & 15]; }
    }
    return o;
}

}  // namespace poko
