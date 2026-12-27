// Tugma ssenariylari: "key META+B", "wait 1500", "text youtube.com" kabi qatorlar va ularni navbat bilan bajaruvchi.
#pragma once
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

#include "keymap.h"

namespace poko {

// S22 ga boradigan yoʻl. Haqiqiysi USB, sinovda esa yozib boruvchi soxta qurilma.
struct HidSink {
    virtual ~HidSink() = default;
    virtual bool connected() = 0;
    virtual bool keyReady() = 0;
    virtual bool mouseReady() = 0;  // sichqoncha, media va tizim tugmalari bitta yoʻldan boradi
    virtual bool touchReady() = 0;
    virtual void key(uint8_t mods, uint8_t code) = 0;
    virtual void media(uint16_t usage) = 0;
    virtual void system(uint8_t code) = 0;
    virtual void mouse(uint8_t buttons, int8_t dx, int8_t dy, int8_t wheel, int8_t pan) = 0;
    virtual void touch(bool down, uint16_t x, uint16_t y) = 0;  // 0..32767, butun ekran boʻyicha
};

struct Step {
    enum Type : uint8_t { Key, Text, Url, Media, System, Wait, Tap, Hold, Swipe, Move, Click, Wheel };
    Type type = Wait;
    std::string text;
    float a = 0, b = 0, c = 0, d = 0;
    uint32_t n = 0;
};

// Bitta qatorni oʻqiydi; xato boʻlsa sababi err ga yoziladi.
bool parseStep(const std::string &line, Step &out, std::string &err);

// Butun ssenariy. Xatoda qator raqami ham aytiladi.
bool parseScript(const std::vector<std::string> &lines, std::vector<Step> &out, std::string &err);

// Sichqoncha hodisalari: siljishlar qoʻshib yuboriladi, tugma bilan tartibi buzilmaydi.
class Pointer {
  public:
    explicit Pointer(HidSink &h) : hid_(h) {}
    void move(int dx, int dy);
    void wheel(int v, int h);
    void button(uint8_t mask, bool down);
    void releaseAll();
    void tick();
    bool idle() const { return q_.empty(); }
    uint8_t buttons() const { return wanted_; }
    void clear();

  private:
    struct Ev { int dx = 0, dy = 0, w = 0, p = 0; bool isButton = false; uint8_t buttons = 0; };
    HidSink &hid_;
    std::deque<Ev> q_;
    uint8_t wanted_ = 0, sent_ = 0;
    static constexpr size_t kMax = 64;
};

class Player {
  public:
    Player(HidSink &h, Pointer &p) : hid_(h), ptr_(p) {}
    // Ishni navbatga qoʻyadi. Navbat toʻla boʻlsa false. query {q} oʻrniga qoʻyiladi.
    bool add(uint32_t id, std::vector<Step> steps, const std::string &query);
    void stop();
    // Qurilma uzilganda: qoʻyib yuborishga ham hojat yoʻq, hammasi unutiladi.
    void forget() { ops_.clear(); keyDown_ = mediaDown_ = systemDown_ = touchDown_ = waiting_ = blocked_ = false; }
    bool busy() const { return !jobs_.empty() || !ops_.empty() || typePos_ < typing_.size(); }
    // Bajarilib boʻlgan ish raqamini qaytaradi, yoʻq boʻlsa 0.
    uint32_t tick(uint32_t now);
    // Klaviaturada yozib boʻlmagani uchun tashlab ketilgan belgilar soni (oxirgi ish boʻyicha).
    unsigned skipped() const { return skipped_; }
    // S22 navbatdagi amalni qancha vaqtdan beri olmayapti (uxlab qolgan boʻlishi mumkin), ms
    uint32_t blockedFor(uint32_t now) const { return blocked_ ? now - blockedAt_ : 0; }

  private:
    struct Op {
        enum Kind : uint8_t { Key, Media, System, Touch, Wait, PtrMove, PtrButton, PtrWheel, PtrDrain } kind;
        uint8_t mods = 0, code = 0;
        uint16_t u = 0, x = 0, y = 0;
        int dx = 0, dy = 0;
        bool down = false;
        uint32_t after = 0;  // shu amaldan keyin kutiladigan vaqt, ms
    };
    struct Job { uint32_t id; std::vector<Step> steps; std::string query; };
    void expand(const Step &s, const std::string &query);
    bool typeNext();
    bool perform(const Op &o);

    HidSink &hid_;
    Pointer &ptr_;
    std::deque<Job> jobs_;
    std::deque<Op> ops_;
    std::string typing_;   // yozilayotgan matn, harflar bittadan ochiladi
    size_t typePos_ = 0;
    size_t step_ = 0;
    uint32_t until_ = 0;
    bool waiting_ = false, blocked_ = false;
    uint32_t blockedAt_ = 0;
    bool keyDown_ = false, mediaDown_ = false, systemDown_ = false, touchDown_ = false;
    uint16_t tx_ = 0, ty_ = 0;
    unsigned skipped_ = 0;
    static constexpr size_t kMaxJobs = 24;
};

}  // namespace poko
