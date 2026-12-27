#include "store.h"

#include <mutex>
#include <vector>

#include "esp_random.h"
#include "mbedtls/sha256.h"
#include "nvs_flash.h"

namespace {
std::mutex m;
nvs_handle_t h;

std::string get(const char *k) {
    size_t n = 0;
    if (nvs_get_blob(h, k, nullptr, &n) != ESP_OK || !n) return "";
    std::string s(n, 0);
    return nvs_get_blob(h, k, s.data(), &n) == ESP_OK ? s : "";
}

void put(const char *k, const std::string &v) {
    if (v.empty()) nvs_erase_key(h, k);
    else ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_set_blob(h, k, v.data(), v.size()));
    nvs_commit(h);
}

std::string random(size_t n) {
    std::string s(n, 0);
    esp_fill_random(s.data(), n);
    return s;
}

std::string hash(const std::string &salt, const std::string &pin) {
    const std::string in = salt + pin;
    std::string out(32, 0);
    mbedtls_sha256(reinterpret_cast<const uint8_t *>(in.data()), in.size(), reinterpret_cast<uint8_t *>(out.data()), 0);
    return out;
}
}  // namespace

void storeInit() {
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        e = nvs_flash_init();
    }
    ESP_ERROR_CHECK(e);
    ESP_ERROR_CHECK(nvs_open("poko", NVS_READWRITE, &h));
}

void storeWifi(std::string &ssid, std::string &pass) {
    std::lock_guard<std::mutex> l(m);
    ssid = get("ssid");
    pass = get("pass");
}

void storeSetWifi(const std::string &ssid, const std::string &pass) {
    std::lock_guard<std::mutex> l(m);
    put("ssid", ssid);
    put("pass", pass);
}

bool storeHasPin() {
    std::lock_guard<std::mutex> l(m);
    return !get("pin").empty();
}

bool storePinOk(const std::string &pin) {
    std::lock_guard<std::mutex> l(m);
    const std::string s = get("pin");
    if (s.size() != 48 || pin.empty()) return false;
    const std::string a = s.substr(16), b = hash(s.substr(0, 16), pin);
    uint8_t d = 0;
    for (size_t i = 0; i < 32; ++i) d |= static_cast<uint8_t>(a[i] ^ b[i]);
    return d == 0;
}

void storeSetPin(const std::string &pin) {
    std::lock_guard<std::mutex> l(m);
    const std::string salt = random(16), raw = random(16);
    std::string key;
    for (unsigned char c : raw) {
        key += "0123456789abcdef"[c >> 4];
        key += "0123456789abcdef"[c & 15];
    }
    put("pin", salt + hash(salt, pin));
    put("key", key);
}

std::string storeKey() {
    std::lock_guard<std::mutex> l(m);
    return get("key");
}

std::string storeConfig() {
    std::lock_guard<std::mutex> l(m);
    return get("cfg");
}

void storeSetConfig(const std::string &json) {
    std::lock_guard<std::mutex> l(m);
    put("cfg", json);
}

void storeResetAccess() {
    std::lock_guard<std::mutex> l(m);
    for (const char *k : {"ssid", "pass", "pin", "key"}) nvs_erase_key(h, k);
    nvs_commit(h);
}
