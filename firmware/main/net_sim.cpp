// Emulyator (QEMU) uchun: haqiqiy Wi-Fi oʻrniga virtual Ethernet, sozlash jarayoni esa oʻynab koʻrsatiladi.
#include "net.h"

#include "sdkconfig.h"

#if CONFIG_POKO_SIM

#include <mutex>

#include "app.h"
#include "esp_eth.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "store.h"

namespace {
std::mutex m;
int64_t ms() { return esp_timer_get_time() / 1000; }

// Soxta Wi-Fi: 1.5 soniyada javob beradi, faqat bitta parolni qabul qiladi
class SimRadio : public poko::Radio {
  public:
    bool join(const std::string &, const std::string &p, bool) override { good_ = p == "togri-parol"; up_ = false; due_ = ms() + 1500; return true; }
    void leave() override { up_ = false; due_ = 0; gone_ = true; }
    bool linked(int &rssi) override { rssi = -51; return up_; }
    void ap(bool) override {}
    int guests() override { return 1; }
    void save(const std::string &s, const std::string &p, const std::string &pin) override {
        storeSetWifi(s, p);
        if (!pin.empty()) storeSetPin(pin);
    }
    void online(const std::string &ip) override { serialSend("{\"t\":\"net\",\"ip\":\"" + ip + "\"}"); }
    void run(poko::Wifi &w) {
        if (gone_) { gone_ = false; w.onLost(poko::Why::Other, ms()); }
        if (!due_ || ms() < due_) return;
        due_ = 0;
        up_ = good_;
        if (up_) { w.onJoined(); w.onIp("192.168.1.57"); } else w.onLost(poko::Why::Password, ms());
    }

  private:
    bool good_ = false, up_ = false, gone_ = false;
    int64_t due_ = 0;
} radio;

poko::Wifi wifi(radio);

void netTask(void *) {
    for (;;) {
        {
            std::lock_guard<std::mutex> l(m);
            radio.run(wifi);
            wifi.tick(ms());
        }
        vTaskDelay(pdMS_TO_TICKS(250));
    }
}
}  // namespace

NetInfo netInfo() {
    std::lock_guard<std::mutex> l(m);
    return wifi.info();
}

std::vector<NetAp> netScan() {
    return {{"Uy WiFi", -48, true}, {"TP-Link_5A20", -63, true}, {"Qoʻshni \"kafe\"", -77, false}, {"<b>HUAWEI</b>", -85, true}};
}

void netTry(const std::string &s, const std::string &p, const std::string &pin) {
    std::lock_guard<std::mutex> l(m);
    wifi.attempt(s, p, pin, ms());
}

void netStart() {
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_config_t nc = ESP_NETIF_DEFAULT_ETH();
    esp_netif_t *n = esp_netif_new(&nc);
    eth_mac_config_t mc = ETH_MAC_DEFAULT_CONFIG();
    eth_phy_config_t pc = ETH_PHY_DEFAULT_CONFIG();
    pc.phy_addr = 1;
    pc.reset_gpio_num = -1;
    pc.autonego_timeout_ms = 100;
    esp_eth_config_t ec = ETH_DEFAULT_CONFIG(esp_eth_mac_new_openeth(&mc), esp_eth_phy_new_dp83848(&pc));
    esp_eth_handle_t h = nullptr;
    ESP_ERROR_CHECK(esp_eth_driver_install(&ec, &h));
    ESP_ERROR_CHECK(esp_netif_attach(n, esp_eth_new_netif_glue(h)));
    ESP_ERROR_CHECK(esp_eth_start(h));
    std::string s, p;
    storeWifi(s, p);
    wifi.begin(s, p, ms());
    xTaskCreate(netTask, "net", 6144, nullptr, 4, nullptr);
}

#endif
