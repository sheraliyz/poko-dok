// Wi-Fi tartibining sinovi: soxta drayver haqiqiysi kabi kechikib, baʼzan umuman javob bermay ishlaydi,
// soxta router esa oʻchib-yonadi, parolni rad etadi yoki manzil bermaydi.
#include "wifi.h"

#include <cstdio>
#include <functional>
#include <map>
#include <random>

using namespace poko;

static int xato = 0;
static long jami = 0;
#define TEKSHIR(shart, ...) do { ++jami; if (!(shart)) { if (++xato < 25) { printf("XATO %d-qator, %s: ", __LINE__, #shart); printf(__VA_ARGS__); printf("\n"); } } } while (0)

struct Router { std::string ssid, pass; bool yoniq = true, manzil = true; };

struct Dunyo : Radio {
    enum Hol { Bosh, Ulanyapti, Ulangan, Uzilyapti } hol = Bosh;
    std::map<std::string, Router> routerlar;
    std::multimap<int64_t, std::function<void()>> navbat;
    std::mt19937 r;
    int64_t t = 0, onlaynT = -1, oflaynT = 0;
    double yoqolish = 0;             // drayver xabari yoʻqolish ehtimoli
    bool apYoniq = false; int mehmon = 0, notogri = 0, joinlar = 0, chiqdi = 0;
    std::string qaysi, sSsid, sPass, sPin; uint32_t avlod = 0;
    Wifi w{*this};
    explicit Dunyo(unsigned urug) : r(urug) {}

    int oraliq(int a, int b) { return std::uniform_int_distribution<int>(a, b)(r); }
    bool tavakkal(double p) { return std::uniform_real_distribution<double>(0, 1)(r) < p; }
    void keyin(int ms, std::function<void()> f) { navbat.emplace(t + ms, std::move(f)); }
    void uz(Why y) { hol = Bosh; ++avlod; if (!tavakkal(yoqolish)) w.onLost(y, t); }

    bool join(const std::string &s, const std::string &p, bool) override {
        ++joinlar;
        if (hol != Bosh) { ++notogri; return false; }   // haqiqiy drayver ham rad etadi
        hol = Ulanyapti; qaysi = s; const uint32_t a = ++avlod;
        keyin(oraliq(300, 2500), [=, this] {
            if (a != avlod) return;
            const auto it = routerlar.find(s);
            if (it == routerlar.end() || !it->second.yoniq) return uz(Why::NotFound);
            if (it->second.pass != p) return keyin(oraliq(1000, 4500), [=, this] { if (a == avlod) uz(Why::Password); });
            keyin(oraliq(100, 600), [=, this] {
                if (a != avlod) return;
                if (!routerlar[s].yoniq) return uz(Why::Other);
                hol = Ulangan; w.onJoined();
                if (routerlar[s].manzil) keyin(oraliq(200, 3000), [=, this] { if (a == avlod && hol == Ulangan) w.onIp("192.168.1.57"); });
            });
        });
        return true;
    }
    void leave() override {
        if (hol == Bosh) return;
        hol = Uzilyapti; const uint32_t a = ++avlod;
        keyin(oraliq(2, 200), [=, this] { if (a == avlod) uz(Why::Other); });
    }
    bool linked(int &rssi) override { rssi = -50; return hol == Ulangan; }
    void ap(bool on) override { TEKSHIR(on != apYoniq, "AP ikki marta"); apYoniq = on; }
    int guests() override { return apYoniq ? mehmon : 0; }
    void save(const std::string &s, const std::string &p, const std::string &pin) override {
        TEKSHIR(hol == Ulangan && qaysi == s && routerlar[s].pass == p, "ulanmagan tarmoq saqlandi: %s", s.c_str());
        sSsid = s; sPass = p; if (!pin.empty()) sPin = pin;
    }
    void online(const std::string &) override { ++chiqdi; }

    void router(const std::string &s, bool yoniq) {
        routerlar[s].yoniq = yoniq;
        if (!yoniq && hol == Ulangan && qaysi == s) { const uint32_t a = avlod; keyin(oraliq(500, 6000), [=, this] { if (a == avlod) uz(Why::Other); }); }
    }
    void yur(int64_t ms, const std::function<void()> &har = {}) {
        for (const int64_t oxir = t + ms; t < oxir;) {
            const int64_t keyingi = std::min(oxir, t + 250);
            while (!navbat.empty() && navbat.begin()->first <= keyingi) { auto it = navbat.begin(); t = std::max(t, it->first); auto f = std::move(it->second); navbat.erase(it); f(); }
            t = keyingi; w.tick(t);
            if (hol == Ulangan && w.info().phase == Phase::Online) { if (onlaynT < 0) onlaynT = t; } else onlaynT = -1;
            if (har) har();
        }
    }
};

static void oddiy() {
    {   // Birinchi sozlash: oʻz tarmogʻi yonadi, xato paroldan keyin toʻgʻrisi qabul qilinadi
        Dunyo d(1); d.routerlar["Uy"] = {"Uy", "togri-parol"}; d.w.begin("", "", 0); d.mehmon = 1; d.yur(1000);
        TEKSHIR(d.apYoniq && d.joinlar == 0 && d.w.info().phase == Phase::Idle, "bosh holat");
        d.w.attempt("Uy", "xato-parol", "4821", d.t); d.yur(400); TEKSHIR(d.joinlar == 0, "javob ketmasdan ulanishni boshladi"); d.yur(30000);
        TEKSHIR(d.w.info().phase == Phase::Failed && d.w.info().err.find("paroli") != std::string::npos && d.sPin.empty() && d.apYoniq && d.joinlar == 3, "xato parol: %s", d.w.info().err.c_str());
        d.w.attempt("Uy", "togri-parol", "4821", d.t); TEKSHIR(d.w.info().err.empty(), "eski xato"); d.yur(9000);
        TEKSHIR(d.w.info().phase == Phase::Online && d.w.info().ip == "192.168.1.57" && d.sSsid == "Uy" && d.sPin == "4821" && d.apYoniq && d.chiqdi == 1, "ulanish");
        d.yur(80000); TEKSHIR(d.apYoniq, "AP erta oʻchdi"); d.yur(12000); TEKSHIR(!d.apYoniq, "AP oʻchmadi"); TEKSHIR(d.notogri == 0, "drayver band paytda chaqirildi");
    }
    {   // Tarmoqni ulangan holda almashtirish: notoʻgʻri boʻlsa eskisiga qaytadi, toʻgʻri boʻlsa yangisida qoladi
        Dunyo d(2); d.routerlar["Uy"] = {"Uy", "togri-parol"}; d.routerlar["Ofis"] = {"Ofis", "ofis-parol"}; d.w.begin("Uy", "togri-parol", 0); d.yur(10000);
        TEKSHIR(d.w.info().phase == Phase::Online && !d.apYoniq, "saqlangan tarmoq");
        d.w.attempt("Ofis", "xato", "", d.t); d.yur(45000); TEKSHIR(d.w.info().phase == Phase::Online && d.w.info().ssid == "Uy" && d.qaysi == "Uy" && !d.w.info().err.empty() && !d.apYoniq, "eskisiga qaytish");
        d.w.attempt("Ofis", "ofis-parol", "", d.t); d.yur(15000); TEKSHIR(d.w.info().phase == Phase::Online && d.w.info().ssid == "Ofis" && d.qaysi == "Ofis" && d.sSsid == "Ofis" && d.w.info().err.empty(), "yangisiga oʻtish"); TEKSHIR(d.notogri == 0, "drayver band paytda chaqirildi");
    }
    {   // Svet oʻchib yondi: router 90 soniyada yonadi, oʻz tarmogʻi yoqilmaydi. Uzoq oʻchsa yoqiladi, router qaytsa ulanadi.
        Dunyo d(3); d.routerlar["Uy"] = {"Uy", "togri-parol"}; d.routerlar["Uy"].yoniq = false; d.w.begin("Uy", "togri-parol", 0); d.yur(90000); TEKSHIR(!d.apYoniq, "AP erta yondi"); d.router("Uy", true); d.yur(12000); TEKSHIR(d.w.info().phase == Phase::Online && !d.apYoniq, "router qaytdi");
        d.router("Uy", false); d.yur(135000); TEKSHIR(d.apYoniq && d.w.info().phase != Phase::Online, "uzoq uzilish"); d.mehmon = 1; d.yur(120000); d.router("Uy", true); d.yur(75000); TEKSHIR(d.w.info().phase == Phase::Online, "sozlash sahifasi ochiq boʻlsa ham qaytadi");
    }
    {   // Router manzil bermasa
        Dunyo d(4); d.routerlar["Uy"] = {"Uy", "togri-parol"}; d.routerlar["Uy"].manzil = false; d.w.begin("", "", 0); d.w.attempt("Uy", "togri-parol", "1234", 0); d.yur(35000); TEKSHIR(d.w.info().phase == Phase::Failed && d.w.info().err.find("manzil") != std::string::npos && d.sSsid.empty(), "%s", d.w.info().err.c_str());
    }
    {   // Qidirish ulanishni toʻxtatib turadi
        Dunyo d(5); d.routerlar["Uy"] = {"Uy", "p"}; d.routerlar["Uy"].yoniq = false; d.w.begin("Uy", "p", 0); d.yur(130000); TEKSHIR(d.w.quiet(d.t), "qidirish"); d.yur(2000); const int n = d.joinlar; TEKSHIR(d.w.still(), "tinch emas"); d.yur(50000); TEKSHIR(d.joinlar == n, "qidirish paytida ulandi"); d.w.attempt("Uy", "p", "", d.t); TEKSHIR(!d.w.quiet(d.t), "urinish paytida qidirish");
    }
    {   // Eski tarmoqdan kechikib kelgan manzil yangisiniki deb olinmaydi
        Dunyo d(6); d.routerlar["Uy"] = {"Uy", "uy-parol"}; d.routerlar["Ofis"] = {"Ofis", "ofis-parol"}; d.w.begin("Uy", "uy-parol", 0); d.yur(10000); d.w.attempt("Ofis", "xato", "", d.t);
        while (d.hol != Dunyo::Uzilyapti) d.yur(10);
        d.w.onIp("192.168.1.99"); d.w.tick(d.t); d.yur(45000); TEKSHIR(d.sSsid.empty() && d.w.info().ssid == "Uy" && d.w.info().ip == "192.168.1.57", "%s %s", d.sSsid.c_str(), d.w.info().ip.c_str());
    }
}

static void tasodifiy(unsigned urug, double yoqolish) {
    Dunyo d(urug); d.yoqolish = yoqolish;
    d.routerlar["Uy"] = {"Uy", "uy-parol"}; d.routerlar["Ofis"] = {"Ofis", "ofis-parol"};
    const bool saqlangan = d.tavakkal(0.7); if (saqlangan) { d.sSsid = "Uy"; d.sPass = "uy-parol"; }
    d.w.begin(d.sSsid, d.sPass, 0);
    int64_t yaxshi = 0, yomon = 0, urinishT = -1, tugadiT = 0; std::string oldin = d.sSsid;   // saqlangan router qachondan beri yoniq yoki oʻchiq
    auto qara = [&] {
        const NetInfo &i = d.w.info(); const bool bor = !d.sSsid.empty() && d.routerlar[d.sSsid].yoniq && d.routerlar[d.sSsid].manzil && urinishT < 0;
        if (bor || d.sSsid != oldin) yomon = d.t;
        if (!bor) yaxshi = d.t;
        oldin = d.sSsid;
        if (urinishT >= 0) {
            if (i.phase == Phase::Online || i.phase == Phase::Failed) { TEKSHIR(i.phase == Phase::Online || !i.err.empty(), "sababi aytilmadi"); urinishT = -1; tugadiT = d.t; }
            else TEKSHIR(d.t - urinishT < 33000, "urinish tugamadi, urugʻ %u", urug);
        }
        TEKSHIR(d.t - yaxshi < 85000 || i.phase == Phase::Online, "router yoniq, lekin ulanmagan, urugʻ %u, %lld s", urug, (long long)d.t / 1000);
        TEKSHIR(d.t - yomon < 12000 || i.phase != Phase::Online || urinishT >= 0 || d.hol == Dunyo::Ulangan, "router yoʻq, lekin ulangan deyapti, urugʻ %u", urug);
        TEKSHIR(i.phase != Phase::Online || !i.ip.empty(), "manzilsiz onlayn");
        TEKSHIR(d.t - yomon < 150000 || d.apYoniq || urinishT >= 0 || d.t - tugadiT < 1000 || i.phase == Phase::Online, "oʻz tarmogʻi yonmadi, urugʻ %u", urug);
        TEKSHIR(d.onlaynT < 0 || d.t - d.onlaynT < 95000 || !d.apYoniq || urinishT >= 0, "oʻz tarmogʻi oʻchmadi, urugʻ %u", urug);
    };
    for (int q = 0; q < 14; ++q) {
        switch (d.oraliq(0, 7)) {
            case 0: d.router(d.tavakkal(0.7) ? "Uy" : "Ofis", false); break;
            case 1: case 2: d.router("Uy", true); d.router("Ofis", true); break;
            case 3: { const bool togri = d.tavakkal(0.6); d.w.attempt("Ofis", togri ? "ofis-parol" : "xato", d.tavakkal(0.5) ? "1234" : "", d.t); urinishT = d.t; break; }
            case 4: { d.w.attempt("Uy", "uy-parol", "", d.t); urinishT = d.t; break; }
            case 5: d.mehmon = d.oraliq(0, 2); break;
            case 6: d.w.quiet(d.t); yaxshi = std::max(yaxshi, d.t - 8000); break;
            case 7: if (d.hol == Dunyo::Ulangan) { d.uz(Why::Other); yaxshi = std::max(yaxshi, d.t - 55000); } break;   // router uzib yubordi, 30 soniyada qaytishi kerak
        }
        d.yur(d.oraliq(100, d.tavakkal(0.3) ? 200000 : 20000), qara);
    }
    if (yoqolish == 0) TEKSHIR(d.notogri == 0, "drayver band paytda %d marta chaqirildi, urugʻ %u", d.notogri, urug);
}

int main() {
    oddiy();
    for (unsigned i = 1; i <= 1200; ++i) { tasodifiy(i, 0); tasodifiy(i + 100000, 0.3); }
    printf("Wi-Fi: %ld tekshiruv, %d xato\n", jami, xato);
    return xato != 0;
}
