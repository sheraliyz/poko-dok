#include "net.h"

#include "sdkconfig.h"

#if !CONFIG_POKO_SIM

#include <algorithm>
#include <cstring>
#include <mutex>

#include "app.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include "mdns.h"
#include "store.h"

namespace {
const char *TAG = "net";
constexpr char kApSsid[] = "Poko-Dok";
constexpr char kApPass[] = "pokodok1";

std::mutex m;                  // quyidagilarning hammasi shu qulf ostida
std::vector<NetAp> lastScan;
std::vector<uint8_t> lastChannel;
esp_netif_t *apIf = nullptr;

int64_t ms() { return esp_timer_get_time() / 1000; }

wifi_config_t apConfig() {
    wifi_config_t c = {};
    memcpy(c.ap.ssid, kApSsid, sizeof kApSsid - 1);
    c.ap.ssid_len = sizeof kApSsid - 1;
    memcpy(c.ap.password, kApPass, sizeof kApPass - 1);
    c.ap.authmode = WIFI_AUTH_WPA2_PSK;
    c.ap.channel = 6;
    c.ap.max_connection = 4;
    c.ap.pmf_cfg.capable = true;
    return c;
}

class EspRadio : public poko::Radio {
  public:
    bool join(const std::string &s, const std::string &p, bool hint) override {
        wifi_config_t c = {};
        memcpy(c.sta.ssid, s.data(), std::min(s.size(), sizeof c.sta.ssid));
        memcpy(c.sta.password, p.data(), std::min(p.size(), sizeof c.sta.password));
        c.sta.threshold.authmode = p.empty() ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA_PSK;
        c.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
        c.sta.pmf_cfg.capable = true;
        c.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
        c.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
        for (size_t i = 0; hint && i < lastScan.size(); ++i)
            if (lastScan[i].ssid == s) {  // kanali maʼlum: qidiruv qisqa boʻladi, sozlayotgan telefon uzilib qolmaydi
                c.sta.channel = lastChannel[i];
                c.sta.scan_method = WIFI_FAST_SCAN;
                break;
            }
        const esp_err_t e = esp_wifi_set_config(WIFI_IF_STA, &c);
        return e == ESP_OK && esp_wifi_connect() == ESP_OK;
    }
    void leave() override { esp_wifi_disconnect(); }
    bool linked(int &rssi) override {
        wifi_ap_record_t r;
        if (esp_wifi_sta_get_ap_info(&r) != ESP_OK) return false;
        rssi = r.rssi;
        return true;
    }
    void ap(bool on) override {
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_set_mode(on ? WIFI_MODE_APSTA : WIFI_MODE_STA));
        if (!on) return;
        wifi_config_t c = apConfig();
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_set_config(WIFI_IF_AP, &c));
    }
    int guests() override {
        wifi_sta_list_t l = {};
        return esp_wifi_ap_get_sta_list(&l) == ESP_OK ? l.num : 0;
    }
    void save(const std::string &s, const std::string &p, const std::string &pin) override {
        storeSetWifi(s, p);
        if (!pin.empty()) storeSetPin(pin);
    }
    void online(const std::string &ip) override {
        esp_wifi_set_ps(WIFI_PS_NONE);  // sichqoncha kechikmasin
        serialSend("{\"t\":\"net\",\"ip\":\"" + ip + "\"}");
    }
} radio;

poko::Wifi wifi(radio);

poko::Why whyOf(int r) {
    switch (r) {
        case WIFI_REASON_NO_AP_FOUND: return poko::Why::NotFound;
        case WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY:
        case WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD: return poko::Why::Security;
        case WIFI_REASON_AUTH_FAIL:
        case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
        case WIFI_REASON_HANDSHAKE_TIMEOUT:
        case WIFI_REASON_MIC_FAILURE: return poko::Why::Password;
        default: return poko::Why::Other;
    }
}

void onWifi(void *, esp_event_base_t base, int32_t id, void *data) {
    std::lock_guard<std::mutex> l(m);
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_CONNECTED) {
        wifi.onJoined();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi.onLost(whyOf(static_cast<wifi_event_sta_disconnected_t *>(data)->reason), ms());
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        char ip[16];
        esp_ip4addr_ntoa(&static_cast<ip_event_got_ip_t *>(data)->ip_info.ip, ip, sizeof ip);
        wifi.onIp(ip);
    }
}

// Sozlash tarmogʻida har qanday nom shu qurilmaga olib keladi: iPhone sahifani oʻzi ochadi.
void dnsTask(void *) {
    const int s = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(53);
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (s < 0 || bind(s, reinterpret_cast<sockaddr *>(&a), sizeof a) < 0) {
        ESP_LOGE(TAG, "DNS ishga tushmadi");
        vTaskDelete(nullptr);
    }
    static uint8_t b[512];
    for (;;) {
        sockaddr_in from;
        socklen_t fl = sizeof from;
        int n = recvfrom(s, b, sizeof b - 16, 0, reinterpret_cast<sockaddr *>(&from), &fl);
        esp_netif_ip_info_t ip;
        if (n < 17 || !netInfo().ap || esp_netif_get_ip_info(apIf, &ip) != ESP_OK) continue;
        if ((from.sin_addr.s_addr & ip.netmask.addr) != (ip.ip.addr & ip.netmask.addr)) continue;  // faqat oʻz tarmogʻimizga
        if ((b[2] & 0xF8) || b[4] || b[5] != 1) continue;   // faqat bitta savolli oddiy soʻrov
        int p = 12;
        while (p < n && b[p]) p += b[p] + 1;
        if (p + 5 > n) continue;
        const bool a4 = b[p + 1] == 0 && b[p + 2] == 1;
        p += 5;
        b[2] = 0x84; b[3] = 0;
        b[6] = 0; b[7] = a4 ? 1 : 0;
        memset(b + 8, 0, 4);
        if (a4) {
            const uint8_t r[12] = {0xC0, 0x0C, 0, 1, 0, 1, 0, 0, 0, 30, 0, 4};
            memcpy(b + p, r, 12);
            memcpy(b + p + 12, &ip.ip.addr, 4);
            p += 16;
        }
        sendto(s, b, p, 0, reinterpret_cast<sockaddr *>(&from), fl);
    }
}

void netTask(void *) {
    for (;;) {
        {
            std::lock_guard<std::mutex> l(m);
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
    {
        std::lock_guard<std::mutex> l(m);
        if (!wifi.quiet(ms())) return lastScan;
    }
    for (int i = 0; i < 50; ++i) {  // boshlangan ulanish toʻxtaguncha kutadi
        {
            std::lock_guard<std::mutex> l(m);
            if (wifi.still()) break;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    wifi_scan_config_t c = {};
    c.scan_time.active.min = 60;
    c.scan_time.active.max = 120;
    esp_err_t e = esp_wifi_scan_start(&c, true);
    for (int i = 0; e == ESP_ERR_WIFI_STATE && i < 4; ++i) {
        vTaskDelay(pdMS_TO_TICKS(300));
        e = esp_wifi_scan_start(&c, true);
    }
    if (e == ESP_OK) {
        uint16_t n = 30;
        std::vector<wifi_ap_record_t> r(n);
        if (esp_wifi_scan_get_ap_records(&n, r.data()) == ESP_OK) {
            std::vector<NetAp> list;
            std::vector<uint8_t> ch;
            for (uint16_t i = 0; i < n; ++i) {  // kuchlisi birinchi keladi, takrorlari tashlanadi
                const std::string s(reinterpret_cast<char *>(r[i].ssid), strnlen(reinterpret_cast<char *>(r[i].ssid), 32));
                if (s.empty() || std::any_of(list.begin(), list.end(), [&](const NetAp &a) { return a.ssid == s; })) continue;
                list.push_back({s, r[i].rssi, r[i].authmode != WIFI_AUTH_OPEN});
                ch.push_back(r[i].primary);
            }
            std::lock_guard<std::mutex> l(m);
            lastScan = std::move(list);
            lastChannel = std::move(ch);
        }
    }
    std::lock_guard<std::mutex> l(m);
    return lastScan;
}

void netTry(const std::string &s, const std::string &p, const std::string &pin) {
    std::lock_guard<std::mutex> l(m);
    wifi.attempt(s, p, pin, ms());
}

void netStart() {
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    apIf = esp_netif_create_default_wifi_ap();
    const wifi_init_config_t c = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&c));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    wifi_country_t cc = {};
    memcpy(cc.cc, "01", 3);
    cc.schan = 1;
    cc.nchan = 13;   // routerlar 12 va 13-kanalda ham ishlashi mumkin
    cc.policy = WIFI_COUNTRY_POLICY_AUTO;
    esp_wifi_set_country(&cc);
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, onWifi, nullptr));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, onWifi, nullptr));
    // Oʻz tarmogʻining nomi va paroli oldindan beriladi, aks holda u bir lahza parolsiz ochilardi
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
    wifi_config_t a = apConfig();
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &a));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    std::string ssid, pass;
    storeWifi(ssid, pass);
    wifi.begin(ssid, pass, ms());
    ESP_ERROR_CHECK_WITHOUT_ABORT(mdns_init());
    mdns_hostname_set("pokodok");
    mdns_instance_name_set("Poko Dok");
    mdns_service_add(nullptr, "_http", "_tcp", 80, nullptr, 0);
    xTaskCreate(netTask, "net", 6144, nullptr, 4, nullptr);
    xTaskCreate(dnsTask, "dns", 3072, nullptr, 3, nullptr);
}

#endif
