// Yadroning kompyuterda ishlaydigan sinovlari: soxta S22 kelgan har bir tugmani yozib boradi.
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <random>
#include <set>

#include "engine.h"

using namespace poko;

static int xato = 0, jami = 0;
#define TEKSHIR(shart) do { ++jami; if (!(shart)) { ++xato; printf("XATO %s:%d  %s\n", __FILE__, __LINE__, #shart); } } while (0)

struct SoxtaS22 : HidSink {
    bool ulangan = true, band = false;
    std::string yozuv;          // ekranda paydo boʻlgan matn
    std::vector<std::string> log;
    uint32_t *soat = nullptr;
    bool tugmaBosiq = false, barmoq = false;
    uint8_t sichqoncha = 0;
    long X = 0, Y = 0, G = 0;
    bool connected() override { return ulangan; }
    bool keyReady() override { return ulangan && !band; }
    bool mouseReady() override { return ulangan && !band; }
    bool touchReady() override { return ulangan && !band; }
    void key(uint8_t m, uint8_t c) override {
        char b[48]; snprintf(b, sizeof b, "K%02X:%02X", m, c); log.push_back(b);
        const bool bosiq = m || c;
        TEKSHIR(!(bosiq && tugmaBosiq));  // ikki bosish orasida albatta qoʻyib yuborish boʻlsin
        tugmaBosiq = bosiq;
        if (c && !(m & ~SHIFT))
            for (uint32_t ch = 9; ch < 127; ++ch) { Stroke s; if (charToStroke(ch, s) && s.code == c && s.mods == m && ch != 96) { yozuv += static_cast<char>(ch); break; } }
    }
    void media(uint16_t u) override { log.push_back("M" + std::to_string(u)); }
    void system(uint8_t c) override { log.push_back("S" + std::to_string(c)); }
    void mouse(uint8_t b, int8_t x, int8_t y, int8_t w, int8_t) override {
        X += x; Y += y; G += w;
        if (b != sichqoncha) { log.push_back("B" + std::to_string(b) + "@" + std::to_string(X)); sichqoncha = b; }
    }
    void touch(bool d, uint16_t x, uint16_t y) override {
        if (d != barmoq) log.push_back(std::string(d ? "T+" : "T-") + std::to_string(x) + "," + std::to_string(y));
        barmoq = d;
    }
};

struct SoxtaHost : Host {
    std::map<int, std::vector<std::string>> chiqdi;
    std::string saqlandi = "?", pin = "4821", kalit = "kalit-1", quvvat;
    int usb = 1; bool rele = false; std::vector<int> uzildi;
    void send(int c, const std::string &j) override { chiqdi[c].push_back(j); }
    void drop(int c) override { uzildi.push_back(c); }
    void saveConfig(const std::string &j) override { saqlandi = j; }
    bool pinOk(const std::string &p) override { return p == pin; }
    void setPin(const std::string &p) override { pin = p; kalit = "kalit-2"; }
    std::string key() override { return kalit; }
    State state() override { State s; s.usb = usb; s.board = "sinov"; s.relays = rele; return s; }
    bool power(const std::string &w) override { quvvat = w; return rele; }
};

struct Dala {
    SoxtaS22 s22; SoxtaHost host; Engine e{s22, host}; uint32_t t = 1000;
    Dala() { e.begin(""); }
    void yur(uint32_t ms) { for (uint32_t i = 0; i < ms; ++i) e.tick(++t); }
    void ayt(int c, const std::string &j) { e.onMessage(c, j, t); }
    std::string oxirgi(int c) { return host.chiqdi[c].empty() ? "" : host.chiqdi[c].back(); }
    bool bormi(int c, const std::string &x) { for (auto &m : host.chiqdi[c]) if (m.find(x) != std::string::npos) return true; return false; }
    void kir(int c) { e.onConnect(c, false); ayt(c, R"({"t":"hello","key":")" + host.kalit + "\"}"); host.chiqdi[c].clear(); }
};

static void tugmalar() {
    Stroke s; uint16_t u; uint8_t c;
    TEKSHIR(parseCombo("CTRL+L", s) && s.mods == CTRL && s.code == 0x0F);
    TEKSHIR(parseCombo("ctrl + shift + t", s) && s.mods == (CTRL | SHIFT) && s.code == 0x17);
    TEKSHIR(parseCombo("META", s) && s.mods == META && s.code == 0);
    TEKSHIR(parseCombo("F11", s) && s.code == 0x44);
    TEKSHIR(parseCombo("META+/", s) && s.code == 0x38);
    TEKSHIR(!parseCombo("", s) && !parseCombo("CTRL+", s) && !parseCombo("+", s) && !parseCombo("L+CTRL", s) && !parseCombo("F13", s) && !parseCombo("YOQ", s));
    TEKSHIR(parseMedia("vol_up", u) && u == 0xE9 && !parseMedia("X", u));
    TEKSHIR(parseSystem("WAKE", c) && c == 3);
    TEKSHIR(charToStroke(0x02BB, s) && s.code == 0x34 && s.mods == 0);  // oʻ dagi belgi
    TEKSHIR(!charToStroke(0x0436, s));                                   // kirill «ж»
    TEKSHIR(urlEncode("oʻzbek kuy") == "o%CA%BBzbek+kuy");
    TEKSHIR(urlEncode("Музыка & 100%") == "%D0%9C%D1%83%D0%B7%D1%8B%D0%BA%D0%B0+%26+100%25");
    // Har bir ASCII belgi alohida tugmaga tushadi
    std::set<int> k; int n = 0;
    for (int ch = 32; ch < 127; ++ch) { if (ch == '`') continue; ++n; TEKSHIR(charToStroke(ch, s)); k.insert(s.mods << 8 | s.code); }
    TEKSHIR(static_cast<int>(k.size()) == n);
    // Buzuq UTF-8 cheksiz aylanib qolmasin
    size_t i = 0; uint32_t cp; int q = 0; const std::string b = "a\xC3\xE2\x82\xF0\x9F" "b\xFF";
    while (nextUtf8(b, i, cp)) if (++q > 20) break;
    TEKSHIR(q <= 8 && i == b.size());
}

static void ssenariy() {
    Dala d; d.kir(1);
    d.ayt(1, R"({"t":"run","a":"youtube","id":7})");
    d.yur(200);
    TEKSHIR(d.s22.log.size() == 2 && d.s22.log[0] == "K08:05" && d.s22.log[1] == "K00:00");  // META+B, keyin kutish
    d.yur(4000);
    TEKSHIR(d.s22.yozuv == "youtube.com\n");
    TEKSHIR(d.bormi(1, R"({"t":"done","id":7})"));
    TEKSHIR(!d.s22.tugmaBosiq);

    d.s22.yozuv.clear();
    d.ayt(1, R"({"t":"run","a":"yt_search","q":"Шахзода yangi","id":8})");
    d.yur(8000);
    TEKSHIR(d.s22.yozuv == "youtube.com/results?search_query=%D0%A8%D0%B0%D1%85%D0%B7%D0%BE%D0%B4%D0%B0+yangi\n");

    // Matn: yozib boʻlmaydigan harflar soni aytiladi, qolgani yoziladi
    d.s22.yozuv.clear();
    d.ayt(1, R"({"t":"txt","s":"Salom, oʻzim! ж","enter":true,"id":9})");
    d.yur(1500);
    TEKSHIR(d.s22.yozuv == "Salom, o'zim! \n");
    TEKSHIR(d.bormi(1, R"("id":9,"skip":1)"));

    // Ketma-ket buyruqlar aralashmasdan, tartib bilan bajariladi
    d.s22.yozuv.clear();
    for (int i = 0; i < 9; ++i) d.ayt(1, "{\"t\":\"txt\",\"s\":\"" + std::to_string(i) + "\"}");
    d.yur(1000);
    TEKSHIR(d.s22.yozuv == "012345678");

    // USB band boʻlib qolsa hech narsa yoʻqolmaydi
    d.s22.yozuv.clear();
    d.ayt(1, R"({"t":"txt","s":"abcdef"})");
    for (int i = 0; i < 3000; ++i) { d.s22.band = i % 7 != 0; d.yur(1); }
    d.s22.band = false; d.yur(500);
    TEKSHIR(d.s22.yozuv == "abcdef");
}

static void sichqoncha() {
    Dala d; d.kir(1);
    d.ayt(1, R"({"t":"mv","x":300,"y":-500})");
    d.ayt(1, R"({"t":"mv","x":10,"y":0})");
    d.ayt(1, R"({"t":"bt","b":1,"d":1})");
    d.ayt(1, R"({"t":"mv","x":50,"y":0})");
    d.ayt(1, R"({"t":"bt","b":1,"d":0})");
    d.yur(50);
    TEKSHIR(d.s22.X == 360 && d.s22.Y == -500);
    TEKSHIR(d.s22.log.size() == 2 && d.s22.log[0] == "B1@310" && d.s22.log[1] == "B0@360");  // tugma siljishdan keyin bosildi
    d.ayt(1, R"({"t":"wh","y":-3})"); d.yur(5);
    TEKSHIR(d.s22.G == -3);
    d.s22.log.clear(); d.ayt(1, R"({"t":"ck","b":1,"n":2})"); d.yur(400);
    TEKSHIR(d.s22.log.size() == 4 && d.s22.sichqoncha == 0);
    // Sudrab turganda telefon uzilsa, tugma qoʻyib yuboriladi
    d.ayt(1, R"({"t":"bt","b":1,"d":1})"); d.yur(5); TEKSHIR(d.s22.sichqoncha == 1);
    d.e.onDisconnect(1); d.yur(5); TEKSHIR(d.s22.sichqoncha == 0);
    // Jim qolsa ham
    d.kir(2); d.ayt(2, R"({"t":"bt","b":1,"d":1})"); d.yur(5); TEKSHIR(d.s22.sichqoncha == 1);
    d.yur(15100); TEKSHIR(d.s22.sichqoncha == 0);
    // Sensorli ekran: foizdan 0..32767 ga
    d.s22.log.clear(); d.ayt(2, R"({"t":"tap","x":0.5,"y":1,"id":3})"); d.yur(200);
    TEKSHIR(d.s22.log.size() == 2 && d.s22.log[0] == "T+16384,32767" && d.s22.log[1] == "T-16384,32767");
    TEKSHIR(d.bormi(2, R"("done","id":3)"));
    d.s22.log.clear(); d.ayt(2, R"({"t":"swipe","x":0.5,"y":0.8,"x2":0.5,"y2":0.2,"ms":300})"); d.yur(600);
    TEKSHIR(d.s22.log.size() == 2 && d.s22.log[1] == "T-16384,6553");
}

static void himoya() {
    Dala d;
    d.e.onConnect(1, false);
    d.ayt(1, R"({"t":"key","k":"A","id":1})"); d.yur(100);
    TEKSHIR(d.s22.log.empty() && d.bormi(1, "avval PIN"));
    d.ayt(1, R"({"t":"mv","x":9})"); d.yur(10); TEKSHIR(d.s22.X == 0);
    d.ayt(1, "{\"t\":\"hello\",\"x\":[1" + [] { std::string s; for (int i = 0; i < 5000; ++i) s += ",1"; return s; }() + "]}"); TEKSHIR(d.oxirgi(1).find("buzuq") != std::string::npos);
    d.ayt(1, R"({"t":"hello","key":"xato"})"); TEKSHIR(d.bormi(1, R"("ok":false)"));
    d.ayt(1, R"({"t":"hello"})"); d.ayt(1, R"({"t":"hello","key":""})"); TEKSHIR(!d.e.authed(1));
    for (int i = 0; i < 4; ++i) d.ayt(1, R"({"t":"pin","pin":"0000"})");
    TEKSHIR(d.oxirgi(1).find(R"("left":1)") != std::string::npos);
    d.ayt(1, R"({"t":"pin","pin":"0000"})");
    TEKSHIR(d.oxirgi(1).find(R"("wait":60)") != std::string::npos);
    d.ayt(1, R"({"t":"pin","pin":"4821"})");  // qulflangan paytda toʻgʻri PIN ham oʻtmaydi
    TEKSHIR(d.oxirgi(1).find("key") == std::string::npos);
    d.yur(60001); d.host.chiqdi.clear();
    d.ayt(1, R"({"t":"pin","pin":"4821"})");
    TEKSHIR(d.bormi(1, R"("key":"kalit-1")") && !d.e.authed(1));  // PIN kalit beradi, kirish kalit bilan
    d.ayt(1, R"({"t":"hello","key":"kalit-1"})"); TEKSHIR(d.e.authed(1) && d.bormi(1, R"("ver":")"));

    // PIN almashsa, boshqa telefonlar chiqariladi
    d.kir(5);
    d.ayt(1, R"({"t":"pinset","old":"1111","new":"5678","id":2})"); TEKSHIR(d.bormi(1, "eski PIN"));
    d.ayt(1, R"({"t":"pinset","old":"4821","new":"12","id":2})"); TEKSHIR(d.bormi(1, "4-8 ta raqam"));
    d.ayt(1, R"({"t":"pinset","old":"4821","new":"5678","id":2})");
    TEKSHIR(d.host.pin == "5678" && d.e.authed(1) && !d.e.authed(5) && d.host.uzildi == std::vector<int>{5});

    // PIN kiritmay turgan ulanish 3 daqiqadan keyin uziladi, kirgani esa qoladi
    d.host.uzildi.clear(); d.e.onConnect(7, false); d.yur(179000); TEKSHIR(d.host.uzildi.empty()); d.yur(1500); TEKSHIR(!d.host.uzildi.empty() && d.host.uzildi.back() == 7 && d.e.authed(1)); d.e.onDisconnect(7);
    // Kompyuter simidan (UART) PIN soʻralmaydi
    d.e.onConnect(99, true); d.s22.yozuv.clear(); d.ayt(99, R"({"t":"txt","s":"ok"})"); d.yur(200); TEKSHIR(d.s22.yozuv == "ok");
}

static void uzilish() {
    Dala d; d.kir(1);
    d.ayt(1, R"({"t":"run","a":"youtube","id":4})"); d.yur(8); TEKSHIR(d.s22.tugmaBosiq);  // aynan tugma bosiq paytda uziladi
    d.s22.ulangan = false; d.host.usb = 0; d.yur(120);
    TEKSHIR(d.bormi(1, "S22 uzilib qoldi") && d.bormi(1, R"("usb":0)"));
    d.ayt(1, R"({"t":"key","k":"A","id":5})"); TEKSHIR(d.bormi(1, "S22 ulanmagan"));
    d.s22.log.clear(); d.s22.tugmaBosiq = false; d.s22.ulangan = true; d.host.usb = 1; d.yur(6000);
    TEKSHIR(d.s22.log.empty());  // eski buyruq qayta ulanganda bajarilmaydi
    // «Toʻxta» bosilgan tugmani qoʻyib yuboradi
    d.ayt(1, R"({"t":"txt","s":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"})"); d.yur(6); TEKSHIR(d.s22.tugmaBosiq);
    d.ayt(1, R"({"t":"stop","id":6})"); d.yur(100); TEKSHIR(!d.s22.tugmaBosiq); const size_t n = d.s22.log.size(); d.yur(500); TEKSHIR(d.s22.log.size() == n);
    // Uxlab qolib javob bermasa, buyruq bekor boʻladi va kechikib bajarilib ketmaydi
    d.s22.band = true; d.ayt(1, R"({"t":"txt","s":"kech","id":11})"); d.yur(4000); TEKSHIR(!d.bormi(1, "javob bermayapti"));
    d.yur(1200); TEKSHIR(d.bormi(1, "S22 javob bermayapti")); d.s22.band = false; d.s22.yozuv.clear(); d.yur(1000); TEKSHIR(d.s22.yozuv.empty());
    d.ayt(1, R"({"t":"txt","s":"yangi","id":12})"); d.yur(500); TEKSHIR(d.s22.yozuv == "yangi");
    // Holat har 2 soniyada yuboriladi
    d.host.chiqdi.clear(); d.yur(6100); TEKSHIR(d.host.chiqdi[1].size() >= 3 && d.host.chiqdi[1].size() <= 4);
}

static void sozlama() {
    Dala d; d.kir(1); std::string err; Config c;
    const std::string asl = d.e.config().toJson();
    TEKSHIR(Config::fromJson(asl, c, err) && c.toJson() == asl);
    d.ayt(1, R"({"t":"cfg","id":1,"cfg":{"name":"Zal","speed":2,"natural":false,"actions":[{"id":"youtube","name":"YouTube","show":true,"steps":["key META+ENTER","wait 500","tap 12.5 93"]}]}})");
    TEKSHIR(d.bormi(1, R"("ok","id":1)") && d.host.saqlandi.find("tap 12.5 93") != std::string::npos && d.e.config().name == "Zal");
    d.s22.log.clear(); d.ayt(1, R"({"t":"run","a":"youtube"})"); d.yur(1000);
    TEKSHIR(d.s22.log.size() == 4 && d.s22.log[2] == "T+4096,30473");
    const std::string oldin = d.e.config().toJson();
    auto rad = [&](const std::string &j, const std::string &sabab) { d.host.chiqdi[1].clear(); d.ayt(1, "{\"t\":\"cfg\",\"id\":2,\"cfg\":" + j + "}"); TEKSHIR(d.bormi(1, sabab)); TEKSHIR(d.e.config().toJson() == oldin); };
    rad(R"({"actions":[{"id":"a","name":"A","steps":["key CTRL+YOQ"]}]})", "«A», 1-qator: «CTRL+YOQ» degan tugma yoʻq");
    rad(R"({"actions":[{"id":"a","name":"A","steps":["wait 1","tap 10"]}]})", "2-qator: tap dan keyin ikkita foiz");
    rad(R"({"actions":[{"id":"a","name":"A","steps":[]}]})", "kamida bitta qator");
    rad(R"({"actions":[{"id":"a","name":"A","steps":["wait 1"]},{"id":"a","name":"B","steps":["wait 1"]}]})", "ikki marta");
    rad(R"({"actions":[{"id":"A b","name":"A","steps":["wait 1"]}]})", "id");
    rad(R"("salom")", "sozlama buzuq");
    d.ayt(1, R"({"t":"reset_cfg"})"); TEKSHIR(d.host.saqlandi.empty() && d.e.config().toJson() == asl);
    Engine b(d.s22, d.host); b.begin("{buzuq"); TEKSHIR(b.config().find("youtube") != nullptr);  // saqlangani buzilsa ham ishlaydi
    // Har bir tayyor ssenariy oʻqiladi
    for (const Action &a : Config::defaults().actions) { std::vector<Step> s; TEKSHIR(parseScript(a.steps, s, err)); }
    d.ayt(1, R"({"t":"pwr","k":"press","id":3})"); TEKSHIR(d.bormi(1, "relesi yoʻq"));
}

// Tasodifiy va buzilgan xabarlar: qulab tushmasligi va tugma bosilib qolmasligi kerak
static void buzuq() {
    std::mt19937 r(12345);
    const std::vector<std::string> namuna = {
        R"({"t":"mv","x":3,"y":4})", R"({"t":"txt","s":"salom","enter":true,"id":1})", R"({"t":"run","a":"youtube","q":"x","id":2})",
        R"({"t":"tap","x":0.1,"y":0.9,"n":2,"id":3})", R"({"t":"cfg","cfg":{"actions":[{"id":"a","name":"n","steps":["wait 5"]}]}})",
        R"({"t":"try","steps":["swipe 1 2 3 4 100","wheel 3","click RIGHT","system SLEEP"],"id":4})", R"({"t":"hello","key":"kalit-1"})", R"({"t":"stop"})"};
    Dala d; d.kir(1);
    for (int i = 0; i < 60000; ++i) {
        std::string s = namuna[r() % namuna.size()];
        for (int k = r() % 4; k > 0 && !s.empty(); --k) {
            const size_t p = r() % s.size();
            switch (r() % 4) { case 0: s[p] = static_cast<char>(r()); break; case 1: s.erase(p, 1 + r() % 5); break; case 2: s.insert(p, 1, "{}[]\",:0-e9"[r() % 11]); break; default: s = s.substr(0, p); }
        }
        d.ayt(1, s);
        if (i % 500 == 0) { d.host.chiqdi.clear(); d.s22.log.clear(); d.s22.yozuv.clear(); }
        d.yur(r() % 6);
        if (r() % 900 == 0) { d.s22.ulangan = false; d.yur(2); d.s22.tugmaBosiq = false; d.s22.barmoq = false; d.s22.sichqoncha = 0; d.s22.ulangan = true; }
    }
    d.ayt(1, R"({"t":"stop"})"); d.yur(500);
    TEKSHIR(!d.s22.tugmaBosiq && !d.s22.barmoq && d.s22.sichqoncha == 0);
    d.ayt(1, std::string(9000, '[')); d.ayt(1, "{\"t\":" + std::string(5000, '{')); d.ayt(1, "{\"t\":\"txt\",\"s\":\"" + std::string(500, '[') + "\",\"id\":9}"); d.yur(20000); TEKSHIR(d.bormi(1, R"("done","id":9)"));  // matn ichidagi qavslar hisobga olinmaydi
    d.ayt(1, std::string(20000, 'x')); d.ayt(1, "{\"t\":\"txt\",\"s\":\"" + std::string(5000, 'a') + "\",\"id\":1}"); TEKSHIR(d.bormi(1, "juda uzun"));
}

int main() {
    tugmalar(); ssenariy(); sichqoncha(); himoya(); uzilish(); sozlama(); buzuq();
    printf("%d tekshiruv, %d xato\n", jami, xato);
    return xato != 0;
}
