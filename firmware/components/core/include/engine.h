// Pultning yuragi: telefondan (WebSocket) va kompyuterdan (UART) kelgan buyruqlarni tekshirib bajaradi.
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "actions.h"

struct cJSON;

namespace poko {

extern const char *const kVersion;

struct Action {
    std::string id, name;
    bool show = false;               // pultda alohida tugma boʻlib koʻrinadimi
    std::vector<std::string> steps;
};

struct Config {
    std::string name = "Poko Dok";
    float speed = 1.2f;              // sichqoncha tezligi, pult sahifasi ishlatadi
    bool natural = true;             // ikki barmoq bilan aylantirish yoʻnalishi
    std::vector<Action> actions;

    static Config defaults();
    std::string toJson() const;
    static bool fromJson(const std::string &json, Config &out, std::string &err);
    const Action *find(const std::string &id) const;
};

struct State {
    int usb = 0;                     // 0: S22 ulanmagan, 1: ishlayapti, 2: S22 uxlayapti
    int rssi = 0;
    std::string ip, board;
    unsigned heap = 0;               // boʻsh xotira, bayt (nosozlik izlash uchun)
    bool relays = false;             // quvvat tugmasi relesi bormi (faqat oʻz platamizda)
};

// Platformaga bogʻliq ishlar. Sinovda soxtasi ishlatiladi.
struct Host {
    virtual ~Host() = default;
    virtual void send(int client, const std::string &json) = 0;
    virtual void drop(int client) = 0;
    virtual void saveConfig(const std::string &json) = 0;
    virtual bool pinOk(const std::string &pin) = 0;
    virtual void setPin(const std::string &pin) = 0;  // kalit ham yangilanadi
    virtual std::string key() = 0;
    virtual State state() = 0;
    virtual bool power(const std::string &what) = 0;  // "press", "hold", "cut", "vol_up", "vol_down"
};

class Engine {
  public:
    Engine(HidSink &hid, Host &host) : hid_(hid), host_(host), ptr_(hid), player_(hid, ptr_) {}
    void begin(const std::string &savedConfig);
    void onConnect(int client, bool trusted);
    void onDisconnect(int client);
    void onMessage(int client, const std::string &data, uint32_t now);
    void tick(uint32_t now);
    const Config &config() const { return cfg_; }
    bool authed(int client) const;
    size_t clients() const { return clients_.size(); }

    static constexpr size_t kMaxMessage = 12 * 1024;

  private:
    struct Client { bool ok = false; bool trusted = false; uint32_t since = 0; };
    struct Pending { uint32_t job; int client; double id; };

    void handle(int client, Client &c, const cJSON *m, uint32_t now);
    void login(int client, Client &c, const cJSON *m, const std::string &type, uint32_t now);
    void reply(int client, const cJSON *m, const std::string &err);
    void queue(int client, const cJSON *m, std::vector<Step> steps, const std::string &query);
    void pushState(uint32_t now);
    void dropIdle(uint32_t now);
    void failAll(const std::string &why);
    std::string hello() const;
    std::string stateJson(const State &s) const;
    void broadcast(const std::string &json);

    HidSink &hid_;
    Host &host_;
    Pointer ptr_;
    Player player_;
    Config cfg_;
    std::map<int, Client> clients_;
    std::vector<Pending> pending_;
    uint32_t nextJob_ = 1;
    uint32_t lastState_ = 0, lastCheck_ = 0, lastButton_ = 0, lastTick_ = 0;
    int lastUsb_ = -1;
    bool lastBusy_ = false, wasConnected_ = false;
    int buttonOwner_ = -1;
    unsigned fails_ = 0;
    uint32_t lockUntil_ = 0;
    bool locked_ = false;
};

}  // namespace poko
