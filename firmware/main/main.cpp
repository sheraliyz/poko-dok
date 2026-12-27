// Poko Dok: telefondan yoki kompyuterdan kelgan buyruqlarni S22 ga klaviatura, sichqoncha va sensorli ekran sifatida yetkazadi.
#include <cstring>

#include "app.h"
#include "driver/gpio.h"
#include "engine.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "hid_usb.h"
#include "led.h"
#include "net.h"
#include "sdkconfig.h"
#include "store.h"

namespace {
struct Ev {
    enum Kind : uint8_t { Connect, Disconnect, Message } kind;
    bool trusted;
    int client;
    char *data;
    size_t len;
};

QueueHandle_t queue;
portMUX_TYPE nameLock = portMUX_INITIALIZER_UNLOCKED;
char nameBuf[64] = "Poko Dok";

uint32_t now() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

class Board : public poko::Host {
  public:
    void send(int c, const std::string &j) override {
        if (c == kSerialClient) serialSend(j);
        else webSend(c, j);
    }
    void drop(int c) override { if (c != kSerialClient) webClose(c); }
    void saveConfig(const std::string &j) override { storeSetConfig(j); }
    bool pinOk(const std::string &p) override { return storePinOk(p); }
    void setPin(const std::string &p) override { storeSetPin(p); }
    std::string key() override { return storeKey(); }
    poko::State state() override {
        const NetInfo n = netInfo();
        poko::State s;
        s.usb = hidState();
        s.rssi = n.rssi;
        s.ip = n.ip;
        s.heap = esp_get_free_heap_size();
#if CONFIG_POKO_BOARD_POKODOK
        s.board = "pokodok";
#else
        s.board = "devkit";
#endif
        return s;
    }
    bool power(const std::string &) override { return false; }  // quvvat relelari faqat oʻz platamizda
} board;

void engineTask(void *) {
    static poko::Engine engine(hidSink(), board);
    engine.begin(storeConfig());
    std::string name;
    for (;;) {
        Ev e;
        TickType_t wait = 1;
        while (xQueueReceive(queue, &e, wait) == pdTRUE) {
            wait = 0;
            if (e.kind == Ev::Connect) engine.onConnect(e.client, e.trusted);
            else if (e.kind == Ev::Disconnect) engine.onDisconnect(e.client);
            else engine.onMessage(e.client, std::string(e.data, e.len), now());
            free(e.data);
            engine.tick(now());
        }
        engine.tick(now());
        if (engine.config().name != name) {
            name = engine.config().name;
            taskENTER_CRITICAL(&nameLock);
            strlcpy(nameBuf, name.c_str(), sizeof nameBuf);
            taskEXIT_CRITICAL(&nameLock);
        }
    }
}

// BOOT tugmasi 5 soniya bosib turilsa: Wi-Fi va PIN oʻchadi, sozlash qaytadan boshlanadi.
// Shu vazifa holat chirogʻini ham boshqaradi va yangi versiyaning ishlaganini tasdiqlaydi.
void watchTask(void *) {
    gpio_config_t g = {};
    g.pin_bit_mask = 1ULL << GPIO_NUM_0;
    g.mode = GPIO_MODE_INPUT;
    g.pull_up_en = GPIO_PULLUP_ENABLE;
    gpio_config(&g);
    int held = 0, healthy = 0;
    bool confirmed = false;
    for (uint32_t t = 0;; ++t) {
        const NetInfo n = netInfo();
#if !CONFIG_POKO_SIM  // emulyatorda bu oyoq doim bosilgandek oʻqiladi
        held = gpio_get_level(GPIO_NUM_0) ? 0 : held + 1;
#endif
        if (held >= 50) {
            ledSet(LedState::Reset, t);
            storeResetAccess();
            vTaskDelay(pdMS_TO_TICKS(600));
            esp_restart();
        }
        const bool fine = n.phase == Phase::Online || (n.ap && n.ssid.empty());
        healthy = fine ? healthy + 1 : 0;
        if (!confirmed && healthy > 100) {
            esp_ota_mark_app_valid_cancel_rollback();
            confirmed = true;
        }
        ledSet(held > 5                           ? LedState::Holding
               : n.ap && n.phase != Phase::Online ? LedState::Setup
               : n.phase != Phase::Online         ? LedState::Connecting
               : hidState() == 0                  ? LedState::NoPhone
                                                  : LedState::Ready,
               t);
#if CONFIG_POKO_SIM  // sinov: har bir vazifada stekning eng kam qolgan joyi
        if (t % 20 == 0) {
            static TaskStatus_t st[24];
            const UBaseType_t k = uxTaskGetSystemState(st, 24, nullptr);
            for (UBaseType_t i = 0; i < k; ++i) serialSend(std::string("STEK ") + st[i].pcTaskName + " " + std::to_string(st[i].usStackHighWaterMark));
        }
#endif
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

bool push(const Ev &e, TickType_t wait) { return queue && xQueueSend(queue, &e, wait) == pdTRUE; }
}  // namespace

void appConnect(int client, bool trusted) { push({Ev::Connect, trusted, client, nullptr, 0}, portMAX_DELAY); }
void appDisconnect(int client) { push({Ev::Disconnect, false, client, nullptr, 0}, portMAX_DELAY); }

bool appMessage(int client, const char *data, size_t len) {
    char *c = static_cast<char *>(malloc(len));
    if (!c) return false;
    memcpy(c, data, len);
    if (push({Ev::Message, false, client, c, len}, pdMS_TO_TICKS(50))) return true;
    free(c);
    return false;
}

std::string appName() {
    char b[sizeof nameBuf];
    taskENTER_CRITICAL(&nameLock);
    memcpy(b, nameBuf, sizeof b);
    taskEXIT_CRITICAL(&nameLock);
    return b;
}

void appRestartSoon() {
    static esp_timer_handle_t t;
    const esp_timer_create_args_t a = {.callback = [](void *) { esp_restart(); }, .arg = nullptr, .dispatch_method = ESP_TIMER_TASK, .name = "restart", .skip_unhandled_events = true};
    if (!t && esp_timer_create(&a, &t) == ESP_OK) esp_timer_start_once(t, 900000);
}

extern "C" void app_main() {
    storeInit();
    serialStart();
    serialSend(std::string("{\"t\":\"boot\",\"ver\":\"") + poko::kVersion + "\"}");
    queue = xQueueCreate(64, sizeof(Ev));
    hidStart();
    ledStart();
    netStart();
    xTaskCreatePinnedToCore(engineTask, "engine", 8192, nullptr, 10, nullptr, 1);
    webStart();
    xTaskCreate(watchTask, "watch", 5120, nullptr, 2, nullptr);
}
