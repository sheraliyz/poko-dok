#include "wifi.h"

#include <algorithm>

namespace poko {
namespace {
const char *text(Why w) {
    switch (w) {
        case Why::NotFound: return "Tarmoq topilmadi. Router 2.4 GHz da ishlayotganini tekshiring.";
        case Why::Security: return "Router himoya turi mos kelmadi. Router sozlamasida WPA2 ni tanlang.";
        case Why::Password: return "Wi-Fi paroli toʻgʻri kelmadi.";
        case Why::NoAddress: return "Router manzil bermadi. Routerni oʻchirib yoqing va qayta urinib koʻring.";
        default: return "Ulanib boʻlmadi. Parolni tekshiring va routerga yaqinroq qoʻyib koʻring.";
    }
}
}  // namespace

void Wifi::begin(const std::string &ssid, const std::string &pass, int64_t now) {
    ssid_ = info_.ssid = ssid;
    pass_ = pass;
    offlineSince_ = retryAt_ = now;
}

void Wifi::attempt(const std::string &ssid, const std::string &pass, const std::string &pin, int64_t now) {
    try_ = {ssid, pass, pin, true, false, now + kReplyMs, 0};
    info_.phase = Phase::Connecting;
    info_.ssid = ssid;
    info_.ip.clear();
    info_.err.clear();
}

void Wifi::onIp(const std::string &ip) {
    if (link_ == Link::Leaving) return;  // oʻzimiz uzayotgan tarmoqdan kechikib kelgan xabar
    ip_ = ip;
    link_ = Link::Up;
}

void Wifi::onLost(Why why, int64_t now) {
    if (link_ == Link::Idle) return;
    if (link_ != Link::Leaving) why_ = joined_ && link_ == Link::Joining && why == Why::Other ? Why::NoAddress : why;
    if (link_ == Link::Up) offlineSince_ = retryAt_ = now;
    link_ = Link::Idle;
}

void Wifi::join(const std::string &s, const std::string &p, bool hint, int64_t now) {
    if (!r_.join(s, p, hint)) return;
    link_ = Link::Joining;
    since_ = now;
    joined_ = false;
}

// Yangi ulanish faqat eskisi uzilgani haqida xabar kelgach boshlanadi, aks holda ikkalasi aralashib ketadi
void Wifi::leave(int64_t now) {
    if (link_ == Link::Idle || link_ == Link::Leaving) return;
    if (link_ == Link::Up) offlineSince_ = now;
    r_.leave();
    link_ = Link::Leaving;
    since_ = now;
}

void Wifi::setAp(bool on) {
    if (on == info_.ap) return;
    info_.ap = on;
    r_.ap(on);
}

bool Wifi::quiet(int64_t now) {
    if (try_.active) return false;
    if (link_ == Link::Joining) leave(now);
    retryAt_ = std::max(retryAt_, now + 60000);
    return true;
}

void Wifi::tick(int64_t now) {
    // Drayverdan javob kelmay qolsa ham, abadiy kutilmaydi
    if (link_ == Link::Leaving && now - since_ >= kLeaveMs) link_ = Link::Idle;
    if (link_ == Link::Joining && now - since_ >= kJoinMs) {
        why_ = joined_ ? Why::NoAddress : Why::Other;
        leave(now);
    }
    if (link_ == Link::Up) {
        if (r_.linked(info_.rssi)) deaf_ = 0;
        else if (++deaf_ >= 12) onLost(Why::Other, now);
    }
    if (try_.active) tickTry(now);
    else if (link_ == Link::Up) tickUp(now);
    else tickDown(now);
}

void Wifi::tickTry(int64_t now) {
    if (!try_.begun) {
        if (now < try_.at) return;
        try_.begun = true;
        try_.at = now;
        why_ = Why::None;
        leave(now);
        return;
    }
    if (link_ == Link::Up) {
        ssid_ = try_.ssid;
        pass_ = try_.pass;
        try_.active = false;
        r_.save(ssid_, pass_, try_.pin);
        return tickUp(now);
    }
    const bool late = now - try_.at >= kTryMs;
    if (link_ == Link::Idle && !late && try_.n < 3) {
        join(try_.ssid, try_.pass, try_.n < 2, now);
        if (link_ == Link::Joining) ++try_.n;
        return;
    }
    if (link_ != Link::Idle && !late) return;
    leave(now);
    try_.active = false;
    info_.phase = Phase::Failed;
    info_.err = text(why_);
    info_.ssid = ssid_;
    retryAt_ = now + (info_.ap ? 30000 : 0);  // eski tarmogʻi boʻlsa, oʻshanga qaytadi
}

void Wifi::tickUp(int64_t now) {
    if (info_.phase != Phase::Online || info_.ip != ip_) {
        info_.phase = Phase::Online;
        info_.ssid = ssid_;
        info_.ip = ip_;
        upSince_ = now;
        r_.online(ip_);
    }
    if (now - upSince_ >= kApLingerMs) setAp(false);
}

void Wifi::tickDown(int64_t now) {
    if (info_.phase == Phase::Online) info_.phase = Phase::Connecting;
    info_.ip.clear();
    if (ssid_.empty()) return setAp(true);
    if (now - offlineSince_ >= kApAfterMs) setAp(true);
    if (link_ != Link::Idle || now < retryAt_) return;
    if (info_.phase != Phase::Failed) info_.phase = Phase::Connecting;
    join(ssid_, pass_, false, now);
    // Kimdir sozlash sahifasida boʻlsa, kamroq urinadi. Butunlay toʻxtamaydi: svetdan keyin telefon shu
    // tarmoqqa oʻzi ulanib olsa, uy Wi-Fi siga hech qachon qaytmay qolardi.
    retryAt_ = now + (!info_.ap ? 3000 : r_.guests() ? 60000 : 20000);
}

}  // namespace poko
