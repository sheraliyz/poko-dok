// Wi-Fi ga ulanish tartibi: qachon ulanish, qachon qayta urinish, qachon oʻz tarmogʻini yoqish.
// Haqiqiy Wi-Fi dan ajratilgan, shuning uchun kompyuterda soxta router bilan sinaladi.
#pragma once
#include <cstdint>
#include <string>

namespace poko {

enum class Phase : uint8_t { Idle, Connecting, Online, Failed };
enum class Why : uint8_t { None, NotFound, Security, Password, NoAddress, Other };

struct NetInfo {
    Phase phase = Phase::Idle;
    bool ap = false;          // "Poko-Dok" tarmogʻi yoqilganmi
    std::string ssid, ip, err;
    int rssi = 0;
};

// Wi-Fi drayveri. Natijasi keyinroq onJoined, onIp, onLost orqali keladi.
struct Radio {
    virtual ~Radio() = default;
    virtual bool join(const std::string &ssid, const std::string &pass, bool hint) = 0;  // false: hozir iloji yoʻq
    virtual void leave() = 0;
    virtual bool linked(int &rssi) = 0;  // routerga hozir haqiqatan ulanganmi
    virtual void ap(bool on) = 0;
    virtual int guests() = 0;            // oʻz tarmogʻimizga ulangan telefonlar soni
    virtual void save(const std::string &ssid, const std::string &pass, const std::string &pin) = 0;
    virtual void online(const std::string &ip) = 0;
};

class Wifi {
  public:
    explicit Wifi(Radio &r) : r_(r) {}
    void begin(const std::string &ssid, const std::string &pass, int64_t now);
    // Yangi tarmoqni sinab koʻradi, faqat ulansa saqlaydi. pin boʻsh boʻlsa, eskisi qoladi.
    void attempt(const std::string &ssid, const std::string &pass, const std::string &pin, int64_t now);
    void onJoined() { joined_ = true; }
    void onIp(const std::string &ip);
    void onLost(Why why, int64_t now);
    void tick(int64_t now);              // har 250 ms da
    bool quiet(int64_t now);             // tarmoqlarni qidirishdan oldin ulanishni toʻxtatib turadi
    bool still() const { return link_ == Link::Idle || link_ == Link::Up; }
    const NetInfo &info() const { return info_; }

    static constexpr int64_t kReplyMs = 500;        // avval telefon javobini olib ulgursin
    static constexpr int64_t kLeaveMs = 1500;
    static constexpr int64_t kJoinMs = 15000;
    static constexpr int64_t kTryMs = 30000;
    static constexpr int64_t kApAfterMs = 120000;   // router svetdan keyin 1-2 daqiqada yonadi
    static constexpr int64_t kApLingerMs = 90000;   // sozlash sahifasi natijani koʻrsatib ulgursin

  private:
    enum class Link : uint8_t { Idle, Joining, Up, Leaving };
    struct Try { std::string ssid, pass, pin; bool active = false, begun = false; int64_t at = 0; int n = 0; };

    void join(const std::string &s, const std::string &p, bool hint, int64_t now);
    void leave(int64_t now);
    void setAp(bool on);
    void tickTry(int64_t now);
    void tickUp(int64_t now);
    void tickDown(int64_t now);

    Radio &r_;
    NetInfo info_;
    Try try_;
    std::string ssid_, pass_, ip_;       // saqlangan tarmoq va olingan manzil
    Link link_ = Link::Idle;
    Why why_ = Why::None;
    bool joined_ = false;
    int deaf_ = 0;
    int64_t since_ = 0, offlineSince_ = 0, upSince_ = 0, retryAt_ = 0;
};

}  // namespace poko
