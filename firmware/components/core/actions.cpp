#include "actions.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace poko {

namespace {
constexpr uint32_t kKeyMs = 12;        // tugma bosilib turadigan vaqt
constexpr uint32_t kClickMs = 40;
constexpr uint32_t kTapMs = 60;
constexpr uint32_t kGapMs = 80;         // ikki bosish orasi: Android 40 ms dan qisqasini ikki marta bosish deb hisoblamaydi
constexpr uint32_t kHoldMs = 700;      // Android da uzoq bosish 400-500 ms dan boshlanadi
constexpr uint32_t kSwipeStepMs = 10;
constexpr uint32_t kMaxWait = 30000;
constexpr size_t kMaxText = 1000;
constexpr size_t kMaxSteps = 40;

std::string trim(const std::string &s) {
    const size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

// Boʻshliq bilan ajratilgan sonlarni oʻqiydi; ortiqcha yoki buzuq boʻlsa -1.
int numbers(const std::string &s, float *v, int max) {
    const char *p = s.c_str();
    int n = 0;
    for (;;) {
        while (*p == ' ' || *p == ',') ++p;
        if (!*p) return n;
        if (n == max) return -1;
        char *e = nullptr;
        const float f = strtof(p, &e);
        if (e == p || !std::isfinite(f) || (*e && *e != ' ' && *e != ',')) return -1;
        v[n++] = f;
        p = e;
    }
}

bool percent(float v) { return v >= 0 && v <= 100; }

uint16_t axis(float pct) { return static_cast<uint16_t>(std::lround(std::min(100.f, std::max(0.f, pct)) * 327.67f)); }
}  // namespace

bool parseStep(const std::string &raw, Step &out, std::string &err) {
    const std::string line = trim(raw);
    const size_t sp = line.find(' ');
    const std::string verb = line.substr(0, sp);
    const std::string arg = sp == std::string::npos ? "" : trim(line.substr(sp));
    Step s;
    float v[5];
    if (verb == "key") {
        Stroke k;
        s.type = Step::Key;
        s.text = arg;
        if (!parseCombo(arg, k)) { err = "«" + arg + "» degan tugma yoʻq"; return false; }
    } else if (verb == "text" || verb == "url") {
        s.type = verb == "text" ? Step::Text : Step::Url;
        s.text = arg;
        if (arg.empty() || arg.size() > kMaxText) { err = "matn boʻsh yoki juda uzun"; return false; }
    } else if (verb == "media") {
        uint16_t u;
        s.type = Step::Media;
        s.text = arg;
        if (!parseMedia(arg, u)) { err = "«" + arg + "» degan media tugma yoʻq"; return false; }
    } else if (verb == "system") {
        uint8_t c;
        s.type = Step::System;
        s.text = arg;
        if (!parseSystem(arg, c)) { err = "system faqat POWER, SLEEP yoki WAKE boʻladi"; return false; }
    } else if (verb == "wait") {
        s.type = Step::Wait;
        if (numbers(arg, v, 1) != 1 || v[0] < 0 || v[0] > kMaxWait) { err = "wait dan keyin 0-30000 ms yoziladi"; return false; }
        s.n = static_cast<uint32_t>(v[0]);
    } else if (verb == "tap" || verb == "hold") {
        s.type = verb == "tap" ? Step::Tap : Step::Hold;
        if (numbers(arg, v, 2) != 2 || !percent(v[0]) || !percent(v[1])) {
            err = verb + " dan keyin ikkita foiz yoziladi, masalan: " + verb + " 12.5 93";
            return false;
        }
        s.a = v[0]; s.b = v[1];
    } else if (verb == "swipe") {
        s.type = Step::Swipe;
        const int n = numbers(arg, v, 5);
        if (n < 4 || !percent(v[0]) || !percent(v[1]) || !percent(v[2]) || !percent(v[3]) ||
            (n == 5 && (v[4] < 50 || v[4] > 5000))) {
            err = "swipe: x1 y1 x2 y2 (foizda) va vaqt (50-5000 ms)";
            return false;
        }
        s.a = v[0]; s.b = v[1]; s.c = v[2]; s.d = v[3];
        s.n = n == 5 ? static_cast<uint32_t>(v[4]) : 300;
    } else if (verb == "move") {
        s.type = Step::Move;
        if (numbers(arg, v, 2) != 2 || std::fabs(v[0]) > 5000 || std::fabs(v[1]) > 5000) { err = "move: ikkita son, masalan: move 40 -10"; return false; }
        s.a = v[0]; s.b = v[1];
    } else if (verb == "click") {
        s.type = Step::Click;
        if (arg.empty() || arg == "LEFT") s.n = 1;
        else if (arg == "RIGHT") s.n = 2;
        else if (arg == "MIDDLE") s.n = 4;
        else { err = "click: LEFT, RIGHT yoki MIDDLE"; return false; }
    } else if (verb == "wheel") {
        s.type = Step::Wheel;
        if (numbers(arg, v, 1) != 1 || std::fabs(v[0]) > 100) { err = "wheel: -100 dan 100 gacha son"; return false; }
        s.a = v[0];
    } else {
        err = verb.empty() ? "boʻsh qator" : "«" + verb + "» degan buyruq yoʻq";
        return false;
    }
    out = std::move(s);
    return true;
}

bool parseScript(const std::vector<std::string> &lines, std::vector<Step> &out, std::string &err) {
    std::vector<Step> v;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (trim(lines[i]).empty()) continue;
        Step s;
        std::string e;
        if (!parseStep(lines[i], s, e)) { err = std::to_string(i + 1) + "-qator: " + e; return false; }
        v.push_back(std::move(s));
    }
    if (v.empty()) { err = "kamida bitta qator kerak"; return false; }
    if (v.size() > kMaxSteps) { err = "qatorlar 40 tadan oshmasin"; return false; }
    out = std::move(v);
    return true;
}

// ---------------------------------------------------------------- Pointer

void Pointer::move(int dx, int dy) {
    if (!q_.empty() && !q_.back().isButton && !q_.back().w && !q_.back().p) { q_.back().dx += dx; q_.back().dy += dy; return; }
    if (q_.size() >= kMax) return;
    Ev e; e.dx = dx; e.dy = dy; q_.push_back(e);
}

void Pointer::wheel(int v, int h) {
    if (!q_.empty() && !q_.back().isButton && !q_.back().dx && !q_.back().dy) { q_.back().w += v; q_.back().p += h; return; }
    if (q_.size() >= kMax) return;
    Ev e; e.w = v; e.p = h; q_.push_back(e);
}

void Pointer::button(uint8_t mask, bool down) {
    const uint8_t b = down ? wanted_ | mask : wanted_ & ~mask;
    if (b == wanted_) return;
    wanted_ = b;  // qoʻyib yuborish hech qachon yoʻqolmasin: tugma navbat toʻla boʻlsa ham qoʻshiladi
    Ev e; e.isButton = true; e.buttons = b; q_.push_back(e);
}

void Pointer::releaseAll() { button(0xFF, false); }

void Pointer::clear() {
    q_.clear();
    wanted_ = sent_ = 0;
}

void Pointer::tick() {
    if (q_.empty() || !hid_.mouseReady()) return;
    Ev &e = q_.front();
    if (e.isButton) {
        sent_ = e.buttons;
        hid_.mouse(sent_, 0, 0, 0, 0);
        q_.pop_front();
        return;
    }
    auto part = [](int &v) {
        const int c = std::max(-127, std::min(127, v));
        v -= c;
        return static_cast<int8_t>(c);
    };
    const int8_t x = part(e.dx), y = part(e.dy), w = part(e.w), p = part(e.p);
    if (x || y || w || p) hid_.mouse(sent_, x, y, w, p);
    if (!e.dx && !e.dy && !e.w && !e.p) q_.pop_front();
}

// ---------------------------------------------------------------- Player

bool Player::add(uint32_t id, std::vector<Step> steps, const std::string &query) {
    if (jobs_.size() >= kMaxJobs || steps.empty()) return false;
    jobs_.push_back({id, std::move(steps), query});
    return true;
}

// Matndagi navbatdagi bitta belgini amallarga aylantiradi. Matn tugagan boʻlsa false.
bool Player::typeNext() {
    uint32_t cp;
    if (!nextUtf8(typing_, typePos_, cp)) {
        typing_.clear();
        typePos_ = 0;
        return false;
    }
    Stroke k;
    if (!charToStroke(cp, k)) { ++skipped_; return true; }
    Op o{}; o.kind = Op::Key; o.mods = k.mods; o.code = k.code; o.down = true; o.after = kKeyMs; ops_.push_back(o);
    Op r{}; r.kind = Op::Key; r.after = kKeyMs; ops_.push_back(r);
    return true;
}

void Player::expand(const Step &s, const std::string &query) {
    auto put = [this](Op o) { ops_.push_back(o); };
    auto withQuery = [&](const std::string &t) {
        std::string r = t;
        const size_t p = r.find("{q}");
        if (p != std::string::npos) r.replace(p, 3, query);
        return r;
    };
    Op o{};
    switch (s.type) {
        case Step::Key: {
            Stroke k;
            parseCombo(s.text, k);
            o.kind = Op::Key; o.mods = k.mods; o.code = k.code; o.down = true; o.after = kKeyMs * 2; put(o);
            Op r{}; r.kind = Op::Key; r.after = kKeyMs; put(r);
            break;
        }
        case Step::Text: typing_ = withQuery(s.text); typePos_ = 0; break;
        case Step::Url: typing_ = urlEncode(withQuery(s.text)); typePos_ = 0; break;
        case Step::Media: {
            o.kind = Op::Media; parseMedia(s.text, o.u); o.down = true; o.after = kKeyMs * 2; put(o);
            Op r{}; r.kind = Op::Media; r.after = kKeyMs; put(r);
            break;
        }
        case Step::System: {
            o.kind = Op::System; parseSystem(s.text, o.code); o.down = true; o.after = kKeyMs * 4; put(o);
            Op r{}; r.kind = Op::System; r.after = kKeyMs; put(r);
            break;
        }
        case Step::Wait: o.kind = Op::Wait; o.after = s.n; put(o); break;
        case Step::Tap:
        case Step::Hold: {
            o.kind = Op::Touch; o.x = axis(s.a); o.y = axis(s.b); o.down = true;
            o.after = s.type == Step::Tap ? kTapMs : kHoldMs; put(o);
            o.down = false; o.after = kGapMs; put(o);
            break;
        }
        case Step::Swipe: {
            const int n = std::max<int>(2, s.n / kSwipeStepMs);
            for (int i = 0; i <= n; ++i) {
                const float t = static_cast<float>(i) / n;
                o.kind = Op::Touch; o.down = true; o.after = kSwipeStepMs;
                o.x = axis(s.a + (s.c - s.a) * t); o.y = axis(s.b + (s.d - s.b) * t); put(o);
            }
            o.down = false; o.after = kKeyMs; put(o);
            break;
        }
        case Step::Move:
            o.kind = Op::PtrMove; o.dx = static_cast<int>(s.a); o.dy = static_cast<int>(s.b); put(o);
            o.kind = Op::PtrDrain; o.after = kKeyMs; put(o);
            break;
        case Step::Click:
            o.kind = Op::PtrButton; o.code = static_cast<uint8_t>(s.n); o.down = true; put(o);
            { Op d{}; d.kind = Op::PtrDrain; d.after = kClickMs; put(d); }
            o.down = false; put(o);
            { Op d{}; d.kind = Op::PtrDrain; d.after = kGapMs; put(d); }
            break;
        case Step::Wheel:
            o.kind = Op::PtrWheel; o.dy = static_cast<int>(s.a); put(o);
            { Op d{}; d.kind = Op::PtrDrain; d.after = kKeyMs; put(d); }
            break;
    }
}

bool Player::perform(const Op &o) {
    switch (o.kind) {
        case Op::Key:
            if (!hid_.keyReady()) return false;
            hid_.key(o.mods, o.code); keyDown_ = o.down;
            return true;
        case Op::Media:
            if (!hid_.mouseReady()) return false;
            hid_.media(o.down ? o.u : 0); mediaDown_ = o.down;
            return true;
        case Op::System:
            if (!hid_.mouseReady()) return false;
            hid_.system(o.down ? o.code : 0); systemDown_ = o.down;
            return true;
        case Op::Touch:
            if (!hid_.touchReady()) return false;
            hid_.touch(o.down, o.x, o.y); touchDown_ = o.down; tx_ = o.x; ty_ = o.y;
            return true;
        case Op::Wait: return true;
        case Op::PtrMove: ptr_.move(o.dx, o.dy); return true;
        case Op::PtrButton: ptr_.button(o.code, o.down); return true;
        case Op::PtrWheel: ptr_.wheel(o.dy, 0); return true;
        case Op::PtrDrain: return ptr_.idle();
    }
    return true;
}

uint32_t Player::tick(uint32_t now) {
    if (waiting_) {
        if (static_cast<int32_t>(now - until_) < 0) return 0;
        waiting_ = false;
    }
    while (ops_.empty()) {
        if (typeNext()) continue;
        if (jobs_.empty()) return 0;
        Job &j = jobs_.front();
        if (step_ == 0) skipped_ = 0;
        if (step_ < j.steps.size()) {
            expand(j.steps[step_++], j.query);
            continue;
        }
        const uint32_t id = j.id;
        jobs_.pop_front();
        step_ = 0;
        return id;
    }
    if (!perform(ops_.front())) {
        if (!blocked_) { blocked_ = true; blockedAt_ = now; }
        return 0;
    }
    blocked_ = false;
    const uint32_t after = ops_.front().after;
    ops_.pop_front();
    if (after) { waiting_ = true; until_ = now + after; }
    return 0;
}

void Player::stop() {
    jobs_.clear();
    ops_.clear();
    typing_.clear();
    typePos_ = 0;
    step_ = 0;
    waiting_ = blocked_ = false;
    // Bosilib qolgan narsa boʻlsa, albatta qoʻyib yuboriladi
    auto rel = [this](Op::Kind k) { Op o{}; o.kind = k; o.after = kKeyMs; ops_.push_back(o); };
    if (keyDown_) rel(Op::Key);
    if (mediaDown_) rel(Op::Media);
    if (systemDown_) rel(Op::System);
    if (touchDown_) { Op o{}; o.kind = Op::Touch; o.x = tx_; o.y = ty_; o.after = kKeyMs; ops_.push_back(o); }
    ptr_.releaseAll();
}

}  // namespace poko
