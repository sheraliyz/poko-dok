#include "engine.h"

#include <algorithm>
#include <cmath>

#include "json.h"

namespace poko {

const char *const kVersion = "1.0.0";

namespace {
constexpr uint32_t kStateMs = 2000;
constexpr uint32_t kCheckMs = 100;
constexpr uint32_t kStuckMs = 5000;         // S22 shuncha vaqt javob bermasa, buyruqlar bekor qilinadi
constexpr uint32_t kDragLimitMs = 15000;   // tugma bosilib qolsa, shuncha jimlikdan keyin qoʻyib yuboriladi
constexpr unsigned kPinTries = 5;
constexpr uint32_t kLoginMs = 180000;       // PIN kiritmay turgan ulanish joyni band qilib oʻtirmasin
constexpr size_t kMaxText = 1000;

const cJSON *get(const cJSON *o, const char *k) { return cJSON_GetObjectItemCaseSensitive(o, k); }

std::string str(const cJSON *o, const char *k) {
    const cJSON *v = get(o, k);
    return cJSON_IsString(v) ? v->valuestring : "";
}

double num(const cJSON *o, const char *k, double lo, double hi, double def = 0) {
    const cJSON *v = get(o, k);
    if (!cJSON_IsNumber(v) || !std::isfinite(v->valuedouble)) return def;
    return std::max(lo, std::min(hi, v->valuedouble));
}

std::string print(cJSON *j) {
    char *s = cJSON_PrintUnformatted(j);
    std::string o = s ? s : "{}";
    cJSON_free(s);
    cJSON_Delete(j);
    return o;
}

cJSON *msg(const char *type) {
    cJSON *j = cJSON_CreateObject();
    cJSON_AddStringToObject(j, "t", type);
    return j;
}

// Kalitni harfma-harf taxmin qilib boʻlmasin: vaqt mos kelgan harflar soniga bogʻliq emas.
bool same(const std::string &a, const std::string &b) {
    if (a.empty() || a.size() != b.size()) return false;
    unsigned char d = 0;
    for (size_t i = 0; i < a.size(); ++i) d |= static_cast<unsigned char>(a[i] ^ b[i]);
    return d == 0;
}

bool pinFormat(const std::string &p) {
    return p.size() >= 4 && p.size() <= 8 && std::all_of(p.begin(), p.end(), [](char c) { return c >= '0' && c <= '9'; });
}
}  // namespace

void Engine::begin(const std::string &saved) {
    std::string err;
    if (saved.empty() || !Config::fromJson(saved, cfg_, err)) cfg_ = Config::defaults();
}

bool Engine::authed(int client) const {
    const auto it = clients_.find(client);
    return it != clients_.end() && it->second.ok;
}

void Engine::onConnect(int client, bool trusted) {
    Client c;
    c.trusted = trusted;
    c.ok = trusted;
    c.since = lastTick_;
    clients_[client] = c;
}

void Engine::onDisconnect(int client) {
    clients_.erase(client);
    pending_.erase(std::remove_if(pending_.begin(), pending_.end(), [client](const Pending &p) { return p.client == client; }),
                   pending_.end());
    if (buttonOwner_ == client) {  // sudrab turgan telefon uzilib qoldi
        ptr_.releaseAll();
        buttonOwner_ = -1;
    }
}

void Engine::broadcast(const std::string &json) {
    for (const auto &c : clients_)
        if (c.second.ok) host_.send(c.first, json);
}

void Engine::reply(int client, const cJSON *m, const std::string &err) {
    const cJSON *id = get(m, "id");
    if (err.empty() && !cJSON_IsNumber(id)) return;  // raqamsiz buyruqqa muvaffaqiyat haqida yozilmaydi
    cJSON *j = msg(err.empty() ? "ok" : "err");
    if (cJSON_IsNumber(id)) cJSON_AddNumberToObject(j, "id", id->valuedouble);
    if (!err.empty()) cJSON_AddStringToObject(j, "err", err.c_str());
    host_.send(client, print(j));
}

void Engine::queue(int client, const cJSON *m, std::vector<Step> steps, const std::string &query) {
    if (!hid_.connected()) return reply(client, m, "S22 ulanmagan");
    const uint32_t job = nextJob_++;
    if (nextJob_ == 0) nextJob_ = 1;
    if (!player_.add(job, std::move(steps), query)) return reply(client, m, "navbat toʻla, biroz kuting");
    const cJSON *id = get(m, "id");
    if (cJSON_IsNumber(id)) pending_.push_back({job, client, id->valuedouble});
}

std::string Engine::stateJson(const State &s) const {
    cJSON *j = msg("st");
    cJSON_AddNumberToObject(j, "usb", s.usb);
    cJSON_AddBoolToObject(j, "busy", player_.busy());
    cJSON_AddNumberToObject(j, "rssi", s.rssi);
    cJSON_AddStringToObject(j, "ip", s.ip.c_str());
    return print(j);
}

std::string Engine::hello() const {
    const State s = host_.state();
    cJSON *j = msg("hello");
    cJSON_AddBoolToObject(j, "ok", true);
    cJSON_AddStringToObject(j, "ver", kVersion);
    cJSON_AddStringToObject(j, "board", s.board.c_str());
    cJSON_AddBoolToObject(j, "relays", s.relays);
    cJSON_AddNumberToObject(j, "heap", s.heap);
    cJSON_AddItemToObject(j, "cfg", cJSON_Parse(cfg_.toJson().c_str()));
    return print(j);
}

void Engine::pushState(uint32_t now) {
    if (now - lastCheck_ < kCheckMs) return;
    lastCheck_ = now;
    dropIdle(now);
    const State s = host_.state();
    const bool busy = player_.busy();
    if (s.usb == lastUsb_ && busy == lastBusy_ && now - lastState_ < kStateMs) return;
    lastUsb_ = s.usb;
    lastBusy_ = busy;
    lastState_ = now;
    if (!clients_.empty()) broadcast(stateJson(s));
}

void Engine::failAll(const std::string &why) {
    player_.stop();
    player_.forget();
    ptr_.clear();
    for (const Pending &p : pending_) {
        cJSON *j = msg("err");
        cJSON_AddNumberToObject(j, "id", p.id);
        cJSON_AddStringToObject(j, "err", why.c_str());
        host_.send(p.client, print(j));
    }
    pending_.clear();
    buttonOwner_ = -1;
}

void Engine::login(int client, Client &c, const cJSON *m, const std::string &type, uint32_t now) {
    if (locked_ && static_cast<int32_t>(now - lockUntil_) >= 0) locked_ = false;
    if (type == "hello") {
        if (c.trusted || same(str(m, "key"), host_.key())) {
            c.ok = true;
            host_.send(client, hello());
            host_.send(client, stateJson(host_.state()));
            return;
        }
        cJSON *j = msg("hello");
        cJSON_AddBoolToObject(j, "ok", false);
        cJSON_AddStringToObject(j, "name", cfg_.name.c_str());
        host_.send(client, print(j));
        return;
    }
    cJSON *j = msg("pin");
    if (locked_) {
        cJSON_AddBoolToObject(j, "ok", false);
        cJSON_AddNumberToObject(j, "wait", (lockUntil_ - now + 999) / 1000);
    } else if (host_.pinOk(str(m, "pin"))) {
        fails_ = 0;
        cJSON_AddBoolToObject(j, "ok", true);
        cJSON_AddStringToObject(j, "key", host_.key().c_str());
    } else {
        if (++fails_ >= kPinTries) {  // har besh xatodan keyin kutish uzayadi: 1, 2, 4 ... 16 daqiqa
            const unsigned round = std::min(4u, fails_ / kPinTries - 1);
            if (fails_ % kPinTries == 0) { locked_ = true; lockUntil_ = now + (60000u << round); }
        }
        cJSON_AddBoolToObject(j, "ok", false);
        cJSON_AddNumberToObject(j, "wait", locked_ ? (lockUntil_ - now + 999) / 1000 : 0);
        cJSON_AddNumberToObject(j, "left", locked_ ? 0 : kPinTries - fails_ % kPinTries);
    }
    host_.send(client, print(j));
}

void Engine::onMessage(int client, const std::string &data, uint32_t now) {
    const auto it = clients_.find(client);
    if (it == clients_.end()) return;
    // Kirmaganlar faqat qisqa xabar yubora oladi: xotirani toʻldirib qoʻyishning oldi olinadi
    cJSON *m = data.size() <= (it->second.ok ? kMaxMessage : 256) ? parseJson(data.data(), data.size()) : nullptr;
    if (!cJSON_IsObject(m)) {
        cJSON_Delete(m);
        cJSON *j = msg("err");
        cJSON_AddStringToObject(j, "err", "buyruq buzuq");
        host_.send(client, print(j));
        return;
    }
    handle(client, it->second, m, now);
    cJSON_Delete(m);
}

void Engine::handle(int client, Client &c, const cJSON *m, uint32_t now) {
    const std::string t = str(m, "t");
    if (t == "hello" || t == "pin") return login(client, c, m, t, now);
    if (!c.ok) return reply(client, m, "avval PIN kiriting");

    // Sichqoncha: tez-tez keladi, javob yozilmaydi
    if (t == "mv" || t == "wh" || t == "bt") {
        if (!hid_.connected()) return;
        const int x = static_cast<int>(num(m, "x", -2000, 2000)), y = static_cast<int>(num(m, "y", -2000, 2000));
        lastButton_ = now;
        if (t == "mv") ptr_.move(x, y);
        else if (t == "wh") ptr_.wheel(y, x);
        else {
            const uint8_t mask = static_cast<uint8_t>(num(m, "b", 1, 4, 1));
            const bool down = num(m, "d", 0, 1) > 0;
            ptr_.button(mask, down);
            buttonOwner_ = ptr_.buttons() ? client : -1;
        }
        return;
    }

    std::vector<Step> steps;
    std::string err;
    auto one = [&](const std::string &line) { return parseScript({line}, steps, err); };
    char buf[96];

    if (t == "ck") {
        const int b = static_cast<int>(num(m, "b", 1, 4, 1)), n = static_cast<int>(num(m, "n", 1, 3, 1));
        steps.assign(n, Step{});
        for (Step &s : steps) { s.type = Step::Click; s.n = b == 2 ? 2 : b == 4 ? 4 : 1; }
        return queue(client, m, std::move(steps), "");
    }
    if (t == "tap" || t == "swipe") {
        const cJSON *x = get(m, "x"), *y = get(m, "y");
        if (!cJSON_IsNumber(x) || !cJSON_IsNumber(y)) return reply(client, m, "x va y kerak (0 dan 1 gacha)");
        const double X = num(m, "x", 0, 1) * 100, Y = num(m, "y", 0, 1) * 100;
        if (t == "tap") {
            const int n = static_cast<int>(num(m, "n", 1, 3, 1));
            snprintf(buf, sizeof buf, "%s %.3f %.3f", cJSON_IsTrue(get(m, "hold")) ? "hold" : "tap", X, Y);
            if (!one(buf)) return reply(client, m, err);
            const Step s = steps[0];
            steps.assign(n, s);
        } else {
            snprintf(buf, sizeof buf, "swipe %.3f %.3f %.3f %.3f %.0f", X, Y, num(m, "x2", 0, 1) * 100, num(m, "y2", 0, 1) * 100,
                     num(m, "ms", 50, 5000, 300));
            if (!one(buf)) return reply(client, m, err);
        }
        return queue(client, m, std::move(steps), "");
    }
    if (t == "key" || t == "med" || t == "sys") {
        const std::string verb = t == "key" ? "key " : t == "med" ? "media " : "system ";
        if (!one(verb + str(m, "k"))) return reply(client, m, err);
        return queue(client, m, std::move(steps), "");
    }
    if (t == "txt") {
        const std::string s = str(m, "s");
        const bool enter = cJSON_IsTrue(get(m, "enter"));
        if (s.size() > kMaxText) return reply(client, m, "matn juda uzun");
        if (s.empty() && !enter) return reply(client, m, "matn boʻsh");
        if (!s.empty()) { Step x; x.type = Step::Text; x.text = s; steps.push_back(x); }
        if (enter) { Step x; x.type = Step::Key; x.text = "ENTER"; steps.push_back(x); }
        return queue(client, m, std::move(steps), "");
    }
    if (t == "run") {
        const Action *a = cfg_.find(str(m, "a"));
        const std::string q = str(m, "q");
        if (!a) return reply(client, m, "bunday tugma yoʻq");
        if (q.size() > 300) return reply(client, m, "qidiruv juda uzun");
        if (!parseScript(a->steps, steps, err)) return reply(client, m, err);
        return queue(client, m, std::move(steps), q);
    }
    if (t == "try") {  // sozlamalarda ssenariyni saqlamasdan sinash
        std::vector<std::string> lines;
        const cJSON *s, *list = get(m, "steps");
        cJSON_ArrayForEach(s, list) if (cJSON_IsString(s)) lines.push_back(s->valuestring);
        if (!parseScript(lines, steps, err)) return reply(client, m, err);
        return queue(client, m, std::move(steps), str(m, "q"));
    }
    if (t == "stop") {
        player_.stop();
        pending_.clear();
        buttonOwner_ = -1;
        return reply(client, m, "");
    }
    if (t == "get") {
        host_.send(client, hello());
        host_.send(client, stateJson(host_.state()));
        return;
    }
    if (t == "cfg") {
        Config n;
        char *raw = cJSON_PrintUnformatted(get(m, "cfg"));
        const std::string json = raw ? raw : "";
        cJSON_free(raw);
        if (!Config::fromJson(json, n, err)) return reply(client, m, err);
        cfg_ = std::move(n);
        host_.saveConfig(cfg_.toJson());
        reply(client, m, "");
        return broadcast(hello());
    }
    if (t == "reset_cfg") {
        cfg_ = Config::defaults();
        host_.saveConfig("");
        reply(client, m, "");
        return broadcast(hello());
    }
    if (t == "pinset") {
        if (!c.trusted && !host_.pinOk(str(m, "old"))) return reply(client, m, "eski PIN notoʻgʻri");
        if (!pinFormat(str(m, "new"))) return reply(client, m, "PIN 4-8 ta raqam boʻlsin");
        host_.setPin(str(m, "new"));
        for (auto &x : clients_)  // boshqa telefonlar yangi PIN bilan qayta kiradi
            if (!x.second.trusted && x.first != client) { x.second.ok = false; host_.drop(x.first); }
        cJSON *j = msg("pin");
        cJSON_AddBoolToObject(j, "ok", true);
        cJSON_AddStringToObject(j, "key", host_.key().c_str());
        host_.send(client, print(j));
        return reply(client, m, "");
    }
    if (t == "pwr") {
        if (!host_.power(str(m, "k"))) return reply(client, m, "bu platada quvvat relesi yoʻq");
        return reply(client, m, "");
    }
    reply(client, m, "«" + t + "» degan buyruq yoʻq");
}

void Engine::dropIdle(uint32_t now) {
    for (const auto &c : clients_)
        if (!c.second.ok && now - c.second.since > kLoginMs) host_.drop(c.first);
}

void Engine::tick(uint32_t now) {
    lastTick_ = now;
    const bool con = hid_.connected();
    // Eski buyruqlar qayta ulanganda kutilmaganda bajarilib ketmasin
    if (wasConnected_ && !con) failAll("S22 uzilib qoldi");
    else if (player_.blockedFor(now) > kStuckMs) failAll("S22 javob bermayapti");
    wasConnected_ = con;

    if (buttonOwner_ != -1 && now - lastButton_ > kDragLimitMs) {
        ptr_.releaseAll();
        buttonOwner_ = -1;
    }
    if (con) {
        ptr_.tick();
        if (const uint32_t job = player_.tick(now)) {
            for (size_t i = 0; i < pending_.size(); ++i)
                if (pending_[i].job == job) {
                    cJSON *j = msg("done");
                    cJSON_AddNumberToObject(j, "id", pending_[i].id);
                    if (player_.skipped()) cJSON_AddNumberToObject(j, "skip", player_.skipped());
                    host_.send(pending_[i].client, print(j));
                    pending_.erase(pending_.begin() + i);
                    break;
                }
        }
    }
    pushState(now);
}

}  // namespace poko
