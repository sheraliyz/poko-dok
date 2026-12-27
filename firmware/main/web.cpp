// Telefon uchun sahifa, WebSocket va sozlash.
#include <cstring>
#include <map>

#include "app.h"
#include "engine.h"
#include "esp_app_desc.h"
#include "esp_app_format.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "json.h"
#include "lwip/sockets.h"
#include "net.h"
#include "store.h"

extern const uint8_t kPage[] asm("_binary_index_html_gz_start");
extern const uint8_t kPageEnd[] asm("_binary_index_html_gz_end");
extern const uint8_t kIcon[] asm("_binary_icon_png_start");
extern const uint8_t kIconEnd[] asm("_binary_icon_png_end");

namespace {
const char *TAG = "web";
httpd_handle_t server = nullptr;

// Faqat httpd vazifasi ichida ishlatiladi, shuning uchun qulf kerak emas
std::map<int, int> idToFd, fdToId;
int nextId = 1;

std::string header(httpd_req_t *r, const char *name) {
    const size_t n = httpd_req_get_hdr_value_len(r, name);
    if (!n || n > 256) return "";
    std::string s(n + 1, 0);
    if (httpd_req_get_hdr_value_str(r, name, s.data(), s.size()) != ESP_OK) return "";
    s.resize(n);
    return s;
}

// Begona sayt oʻz nomini shu qurilmaga qaratib qoʻysa ham, buyruq yubora olmasin (DNS rebinding)
bool goodHost(const std::string &h) {
    if (h.compare(0, 7, "pokodok") == 0) return true;
    return !h.empty() && h.find_first_not_of("0123456789.:") == std::string::npos;
}

bool goodKey(httpd_req_t *r) {
    const std::string a = header(r, "X-Key"), b = storeKey();
    if (b.empty() || a.size() != b.size()) return false;
    uint8_t d = 0;
    for (size_t i = 0; i < a.size(); ++i) d |= static_cast<uint8_t>(a[i] ^ b[i]);
    return d == 0;
}

esp_err_t sendJson(httpd_req_t *r, cJSON *j, const char *status = HTTPD_200) {
    char *s = cJSON_PrintUnformatted(j);
    cJSON_Delete(j);
    httpd_resp_set_status(r, status);
    httpd_resp_set_type(r, "application/json");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    const esp_err_t e = httpd_resp_sendstr(r, s ? s : "{}");
    cJSON_free(s);
    return e;
}

esp_err_t fail(httpd_req_t *r, const char *status, const char *why) {
    cJSON *j = cJSON_CreateObject();
    cJSON_AddStringToObject(j, "err", why);
    return sendJson(r, j, status);
}

esp_err_t toPortal(httpd_req_t *r) {
    httpd_resp_set_status(r, "302 Found");
    httpd_resp_set_hdr(r, "Location", "http://192.168.4.1/");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    return httpd_resp_sendstr(r, "Poko Dok");  // iPhone boʻsh javobni qabul qilmaydi
}

esp_err_t onPage(httpd_req_t *r) {
    if (!goodHost(header(r, "Host"))) return netInfo().ap ? toPortal(r) : httpd_resp_send_err(r, HTTPD_404_NOT_FOUND, "Not found");
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    httpd_resp_set_hdr(r, "Content-Encoding", "gzip");
    httpd_resp_set_hdr(r, "Cache-Control", "no-cache");
    httpd_resp_set_hdr(r, "X-Frame-Options", "DENY");
    return httpd_resp_send(r, reinterpret_cast<const char *>(kPage), kPageEnd - kPage);
}

esp_err_t onIcon(httpd_req_t *r) {
    httpd_resp_set_type(r, "image/png");
    httpd_resp_set_hdr(r, "Cache-Control", "max-age=86400");
    return httpd_resp_send(r, reinterpret_cast<const char *>(kIcon), kIconEnd - kIcon);
}

esp_err_t onManifest(httpd_req_t *r) {
    cJSON *j = cJSON_CreateObject();
    cJSON_AddStringToObject(j, "name", appName().c_str());
    cJSON_AddStringToObject(j, "short_name", appName().c_str());
    cJSON_AddStringToObject(j, "start_url", "/");
    cJSON_AddStringToObject(j, "display", "standalone");
    cJSON_AddStringToObject(j, "orientation", "portrait");
    cJSON_AddStringToObject(j, "background_color", "#101216");
    cJSON_AddStringToObject(j, "theme_color", "#101216");
    cJSON *ic = cJSON_CreateObject();
    cJSON_AddStringToObject(ic, "src", "/icon.png");
    cJSON_AddStringToObject(ic, "sizes", "512x512");
    cJSON_AddStringToObject(ic, "type", "image/png");
    cJSON_AddItemToArray(cJSON_AddArrayToObject(j, "icons"), ic);
    return sendJson(r, j);
}

esp_err_t onInfo(httpd_req_t *r) {
    static const char *const kPhase[] = {"idle", "connecting", "online", "failed"};
    const NetInfo n = netInfo();
    const bool pin = storeHasPin();
    cJSON *j = cJSON_CreateObject();
    cJSON_AddStringToObject(j, "ver", poko::kVersion);
    cJSON_AddStringToObject(j, "name", appName().c_str());
    cJSON_AddBoolToObject(j, "pin", pin);          // avval sozlanganmi
    cJSON_AddBoolToObject(j, "setup", n.ap);       // oʻz tarmogʻida turibdimi
    cJSON_AddStringToObject(j, "phase", kPhase[static_cast<int>(n.phase)]);
    if (n.ap) {
        cJSON_AddStringToObject(j, "ssid", n.ssid.c_str());
        cJSON_AddStringToObject(j, "ip", n.ip.c_str());
        cJSON_AddStringToObject(j, "err", n.err.c_str());
    }
    return sendJson(r, j);
}

bool mayConfigure(httpd_req_t *r) { return goodHost(header(r, "Host")) && (!storeHasPin() || goodKey(r)); }

esp_err_t onScan(httpd_req_t *r) {
    if (!mayConfigure(r)) return fail(r, "401 Unauthorized", "Avval PIN kiriting.");
    cJSON *j = cJSON_CreateObject(), *a = cJSON_AddArrayToObject(j, "list");
    for (const NetAp &x : netScan()) {
        cJSON *o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "ssid", x.ssid.c_str());
        cJSON_AddNumberToObject(o, "rssi", x.rssi);
        cJSON_AddBoolToObject(o, "lock", x.locked);
        cJSON_AddItemToArray(a, o);
    }
    return sendJson(r, j);
}

std::string body(httpd_req_t *r, size_t max) {
    if (r->content_len == 0 || r->content_len > max) return "";
    std::string s(r->content_len, 0);
    size_t got = 0;
    int idle = 0;
    while (got < s.size()) {
        const int n = httpd_req_recv(r, s.data() + got, s.size() - got);
        if (n == HTTPD_SOCK_ERR_TIMEOUT && ++idle < 3) continue;
        if (n <= 0) return "";
        got += n;
    }
    return s;
}

esp_err_t onWifiSet(httpd_req_t *r) {
    if (!mayConfigure(r)) return fail(r, "401 Unauthorized", "Avval PIN kiriting.");
    const std::string b = body(r, 1024);
    cJSON *j = poko::parseJson(b.data(), b.size());
    auto str = [&](const char *k) {
        const cJSON *v = cJSON_GetObjectItemCaseSensitive(j, k);
        return std::string(cJSON_IsString(v) ? v->valuestring : "");
    };
    const std::string ssid = str("ssid"), pass = str("pass"), pin = str("pin");
    cJSON_Delete(j);
    if (ssid.empty() || ssid.size() > 32) return fail(r, HTTPD_400, "Wi-Fi tarmogʻini tanlang.");
    if (!pass.empty() && (pass.size() < 8 || pass.size() > 63)) return fail(r, HTTPD_400, "Wi-Fi paroli 8 tadan 63 tagacha belgi boʻladi.");
    if (!storeHasPin() && (pin.size() < 4 || pin.size() > 8 || pin.find_first_not_of("0123456789") != std::string::npos))
        return fail(r, HTTPD_400, "PIN 4 tadan 8 tagacha raqam boʻlsin.");
    netTry(ssid, pass, storeHasPin() ? "" : pin);
    return sendJson(r, cJSON_CreateObject());
}

esp_err_t onReset(httpd_req_t *r) {
    if (!goodHost(header(r, "Host")) || !goodKey(r)) return fail(r, "401 Unauthorized", "Avval PIN kiriting.");
    storeResetAccess();
    appRestartSoon();
    return sendJson(r, cJSON_CreateObject());
}

esp_err_t onUpdate(httpd_req_t *r) {
    if (!goodHost(header(r, "Host")) || !goodKey(r)) return fail(r, "401 Unauthorized", "Avval PIN kiriting.");
    const esp_partition_t *part = esp_ota_get_next_update_partition(nullptr);
    if (!part || r->content_len < 100 * 1024 || r->content_len > part->size) return fail(r, HTTPD_400, "Bu fayl Poko Dok yangilanishi emas.");
    constexpr size_t kChunk = 4096;
    char *buf = static_cast<char *>(malloc(kChunk));
    if (!buf) return fail(r, HTTPD_500, "Xotira yetmadi, qayta urinib koʻring.");
    esp_ota_handle_t h = 0;
    size_t left = r->content_len;
    const char *why = nullptr;
    int idle = 0;
    while (left && !why) {
        size_t got = 0;
        const size_t want = std::min(left, kChunk);
        while (got < want) {
            const int n = httpd_req_recv(r, buf + got, want - got);
            if (n == HTTPD_SOCK_ERR_TIMEOUT && ++idle < 6) continue;
            if (n <= 0) { why = "Aloqa uzilib qoldi, qayta urinib koʻring."; break; }
            idle = 0;
            got += n;
        }
        if (why) break;
        if (!h) {  // birinchi boʻlak: bu haqiqatan ham shu loyihaning fayli ekanini tekshirish
            const auto *img = reinterpret_cast<const esp_image_header_t *>(buf);
            const auto *app = reinterpret_cast<const esp_app_desc_t *>(buf + sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t));
            if (img->magic != ESP_IMAGE_HEADER_MAGIC || img->chip_id != ESP_CHIP_ID_ESP32S3 || app->magic_word != ESP_APP_DESC_MAGIC_WORD ||
                strncmp(app->project_name, esp_app_get_description()->project_name, sizeof app->project_name))
                why = "Bu fayl toʻgʻri kelmaydi. Nomi «yangilash» bilan tugaydigan faylni tanlang.";
            else if (esp_ota_begin(part, OTA_WITH_SEQUENTIAL_WRITES, &h) != ESP_OK)
                why = "Yozishni boshlab boʻlmadi, qurilmani oʻchirib yoqing.";
        }
        if (!why && esp_ota_write(h, buf, got) != ESP_OK) why = "Xotiraga yozib boʻlmadi.";
        left -= got;
    }
    free(buf);
    if (!why && esp_ota_end(h) != ESP_OK) { why = "Fayl buzilgan, qaytadan yuklab oling."; h = 0; }
    if (!why && esp_ota_set_boot_partition(part) != ESP_OK) why = "Yangi versiyani yoqib boʻlmadi.";
    if (why) {
        if (h) esp_ota_abort(h);
        fail(r, HTTPD_400, why);
        return ESP_FAIL;  // qolgan baytlar oʻqilmaydi, ulanish yopiladi
    }
    appRestartSoon();
    return sendJson(r, cJSON_CreateObject());
}

esp_err_t onMissing(httpd_req_t *r, httpd_err_code_t) {
    if (netInfo().ap) return toPortal(r);
    httpd_resp_set_status(r, HTTPD_404);
    return httpd_resp_sendstr(r, "404");
}

// ---- WebSocket

esp_err_t wsCheck(httpd_req_t *r) {
    if (idToFd.size() >= 8) return ESP_FAIL;  // qolgan joylar sahifani ochish uchun
    const std::string host = header(r, "Host"), origin = header(r, "Origin");
    // Boshqa saytdan ochilgan ulanish rad etiladi. Brauzer boʻlmagan dasturlar (MCP) Origin yubormaydi.
    if (goodHost(host) && (origin.empty() || origin == "http://" + host)) return ESP_OK;
    ESP_LOGW(TAG, "begona ulanish rad etildi: %s", origin.c_str());
    return ESP_FAIL;
}

esp_err_t wsOpened(httpd_req_t *r) {
    const int fd = httpd_req_to_sockfd(r), id = nextId++;
    idToFd[id] = fd;
    fdToId[fd] = id;
    appConnect(id, false);
    return ESP_OK;
}

esp_err_t wsFrame(httpd_req_t *r) {
    httpd_ws_frame_t f = {};
    if (httpd_ws_recv_frame(r, &f, 0) != ESP_OK || f.len > poko::Engine::kMaxMessage) return ESP_FAIL;
    if (!f.len) return ESP_OK;
    uint8_t *b = static_cast<uint8_t *>(malloc(f.len));
    if (!b) return ESP_FAIL;
    f.payload = b;
    const esp_err_t e = httpd_ws_recv_frame(r, &f, f.len);
    const auto it = fdToId.find(httpd_req_to_sockfd(r));
    if (e == ESP_OK && f.type == HTTPD_WS_TYPE_TEXT && it != fdToId.end()) appMessage(it->second, reinterpret_cast<char *>(b), f.len);
    free(b);
    return e;
}

void onClose(httpd_handle_t, int fd) {
    const auto it = fdToId.find(fd);
    if (it != fdToId.end()) {
        appDisconnect(it->second);
        idToFd.erase(it->second);
        fdToId.erase(it);
    }
    close(fd);
}

struct Out { int client; bool close; std::string data; };

void sendWork(void *arg) {
    Out *o = static_cast<Out *>(arg);
    const auto it = idToFd.find(o->client);
    if (it != idToFd.end()) {
        const int fd = it->second;
        bool bad = o->close;
        if (!bad) {
            httpd_ws_frame_t f = {};
            f.type = HTTPD_WS_TYPE_TEXT;
            f.payload = reinterpret_cast<uint8_t *>(o->data.data());
            f.len = o->data.size();
            bad = httpd_ws_send_frame_async(server, fd, &f) != ESP_OK;
            httpd_sess_update_lru_counter(server, fd);  // ishlayotgan telefon joy yetmaganda uzilmasin
        }
        if (bad) httpd_sess_trigger_close(server, fd);
    }
    delete o;
}

void post(Out *o) {
    if (!server || httpd_queue_work(server, sendWork, o) != ESP_OK) delete o;
}
}  // namespace

void webSend(int client, const std::string &json) { post(new Out{client, false, json}); }
void webClose(int client) { post(new Out{client, true, ""}); }

void webStart() {
    httpd_config_t c = HTTPD_DEFAULT_CONFIG();
    c.stack_size = 8192;
    c.max_open_sockets = 12;
    c.max_uri_handlers = 12;
    c.lru_purge_enable = true;
    c.recv_wait_timeout = 5;
    c.send_wait_timeout = 2;
    c.keep_alive_enable = true;
    c.keep_alive_idle = 5;
    c.keep_alive_interval = 3;
    c.keep_alive_count = 3;
    c.close_fn = onClose;
    ESP_ERROR_CHECK(httpd_start(&server, &c));
    auto add = [](const char *uri, httpd_method_t method, esp_err_t (*h)(httpd_req_t *)) {
        httpd_uri_t u = {};
        u.uri = uri;
        u.method = method;
        u.handler = h;
        ESP_ERROR_CHECK(httpd_register_uri_handler(server, &u));
    };
    add("/", HTTP_GET, onPage);
    add("/icon.png", HTTP_GET, onIcon);
    add("/manifest.webmanifest", HTTP_GET, onManifest);
    add("/api/info", HTTP_GET, onInfo);
    add("/api/scan", HTTP_GET, onScan);
    add("/api/wifi", HTTP_POST, onWifiSet);
    add("/api/reset", HTTP_POST, onReset);
    add("/api/update", HTTP_POST, onUpdate);
    httpd_uri_t ws = {};
    ws.uri = "/ws";
    ws.method = HTTP_GET;
    ws.handler = wsFrame;
    ws.is_websocket = true;
    ws.ws_pre_handshake_cb = wsCheck;
    ws.ws_post_handshake_cb = wsOpened;
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &ws));
    httpd_register_err_handler(server, HTTPD_404_NOT_FOUND, onMissing);
}
