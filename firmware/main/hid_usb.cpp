#include "hid_usb.h"

#include "sdkconfig.h"

#if CONFIG_POKO_SIM
// Emulyatorda USB yoʻq: har bir hisobot UART ga yoziladi, sinov shuni oʻqiydi.
#include <cstdio>

#include "app.h"
#include "esp_timer.h"

namespace {
template <typename... A>
void ayt(const char *f, A... a) {
    char b[48];
    snprintf(b, sizeof b, f, a...);
    serialSend(b);
}

class LogSink : public poko::HidSink {
  public:
    bool connected() override { return true; }
    bool keyReady() override { return ready(0); }
    bool mouseReady() override { return ready(1); }
    bool touchReady() override { return ready(2); }
    void key(uint8_t m, uint8_t c) override { ayt("HID K %02X %02X", m, c); }
    void media(uint16_t u) override { ayt("HID M %03X", u); }
    void system(uint8_t c) override { ayt("HID S %u", c); }
    void mouse(uint8_t b, int8_t x, int8_t y, int8_t w, int8_t p) override { ayt("HID P %u %d %d %d %d", b, x, y, w, p); }
    void touch(bool d, uint16_t x, uint16_t y) override { ayt("HID T %d %u %u", d, x, y); }

  private:
    int64_t at_[3] = {};
    bool ready(int i) {  // haqiqiy USB kabi: millisekundiga bittadan
        const int64_t n = esp_timer_get_time();
        if (n - at_[i] < 1000) return false;
        at_[i] = n;
        return true;
    }
} sink;
}  // namespace

void hidStart() {}
int hidState() { return 1; }
poko::HidSink &hidSink() { return sink; }

#else

#include <cstring>

#include "class/hid/hid_device.h"
#include "esp_check.h"
#include "esp_timer.h"
#include "tinyusb.h"
#include "tinyusb_default_config.h"

namespace {

enum { ITF_KEYBOARD, ITF_MOUSE, ITF_TOUCH, ITF_COUNT };
enum { RID_MOUSE = 1, RID_MEDIA, RID_SYSTEM };
enum { RID_TOUCH = 1, RID_TOUCH_MAX };

// Klaviatura: hisobot raqamisiz, shuning uchun recovery va yuklagich kabi sodda joylarda ham ishlaydi.
const uint8_t kKeyboard[] = {TUD_HID_REPORT_DESC_KEYBOARD()};

const uint8_t kMouse[] = {
    TUD_HID_REPORT_DESC_MOUSE(HID_REPORT_ID(RID_MOUSE)),
    TUD_HID_REPORT_DESC_CONSUMER(HID_REPORT_ID(RID_MEDIA)),
    TUD_HID_REPORT_DESC_SYSTEM_CONTROL(HID_REPORT_ID(RID_SYSTEM)),
};

// Bitta barmoqli sensorli ekran. Contact ID borligi uchun Linux uni hid-multitouch orqali
// toʻgʻridan-toʻgʻri ekranga bogʻlaydi, Android esa tashqi ekranga (televizorga) yoʻnaltiradi.
const uint8_t kTouch[] = {
    0x05, 0x0D,                    // Usage Page (Digitizers)
    0x09, 0x04,                    // Usage (Touch Screen)
    0xA1, 0x01,                    // Collection (Application)
    0x85, RID_TOUCH,               //   Report ID
    0x09, 0x22,                    //   Usage (Finger)
    0xA1, 0x02,                    //   Collection (Logical)
    0x09, 0x42,                    //     Usage (Tip Switch)
    0x15, 0x00, 0x25, 0x01,        //     0..1
    0x75, 0x01, 0x95, 0x01,        //     1 bit
    0x81, 0x02,                    //     Input (Data,Var,Abs)
    0x95, 0x07, 0x81, 0x03,        //     7 bit boʻsh joy
    0x09, 0x51,                    //     Usage (Contact Identifier)
    0x25, 0x01, 0x75, 0x08, 0x95, 0x01, 0x81, 0x02,
    0x05, 0x01,                    //     Usage Page (Generic Desktop)
    0x26, 0xFF, 0x7F,              //     0..32767
    0x75, 0x10,                    //     16 bit
    0x09, 0x30, 0x81, 0x02,        //     X
    0x09, 0x31, 0x81, 0x02,        //     Y
    0xC0,                          //   End Collection
    0x05, 0x0D,                    //   Usage Page (Digitizers)
    0x09, 0x54,                    //   Usage (Contact Count)
    0x25, 0x01, 0x75, 0x08, 0x95, 0x01, 0x81, 0x02,
    0x85, RID_TOUCH_MAX,           //   Report ID
    0x09, 0x55,                    //   Usage (Contact Count Maximum)
    0xB1, 0x02,                    //   Feature (Data,Var,Abs)
    0xC0,                          // End Collection
};

struct __attribute__((packed)) TouchReport {
    uint8_t tip, id;
    uint16_t x, y;
    uint8_t count;
};

const tusb_desc_device_t kDevice = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = 0,
    .bDeviceSubClass = 0,
    .bDeviceProtocol = 0,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = 0x303A,   // Espressif, TinyUSB uchun ajratilgan umumiy raqam
    .idProduct = 0x4004,
    .bcdDevice = 0x0100,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1,
};

const char *kStrings[] = {(const char[]){0x09, 0x04}, "Poko Dok", "Poko Dok Remote", "1"};

constexpr int kConfigLen = TUD_CONFIG_DESC_LEN + ITF_COUNT * TUD_HID_DESC_LEN;
// 100 mA deb eʼlon qilinadi: koʻproq soʻralsa, baʼzi hublarda Android qurilmani rad etadi.
const uint8_t kConfig[] = {
    TUD_CONFIG_DESCRIPTOR(1, ITF_COUNT, 0, kConfigLen, TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP, 100),
    TUD_HID_DESCRIPTOR(ITF_KEYBOARD, 0, HID_ITF_PROTOCOL_KEYBOARD, sizeof(kKeyboard), 0x81, 8, 2),
    TUD_HID_DESCRIPTOR(ITF_MOUSE, 0, HID_ITF_PROTOCOL_NONE, sizeof(kMouse), 0x82, 16, 1),
    TUD_HID_DESCRIPTOR(ITF_TOUCH, 0, HID_ITF_PROTOCOL_NONE, sizeof(kTouch), 0x83, 16, 1),
};

class UsbSink : public poko::HidSink {
  public:
    bool connected() override { return tud_mounted(); }
    bool keyReady() override { return awake() && tud_hid_n_ready(ITF_KEYBOARD); }
    bool mouseReady() override { return awake() && tud_hid_n_ready(ITF_MOUSE); }
    bool touchReady() override { return awake() && tud_hid_n_ready(ITF_TOUCH); }
    void key(uint8_t m, uint8_t c) override {
        uint8_t k[6] = {c};
        tud_hid_n_keyboard_report(ITF_KEYBOARD, 0, m, k);
    }
    void media(uint16_t u) override { tud_hid_n_report(ITF_MOUSE, RID_MEDIA, &u, 2); }
    void system(uint8_t c) override { tud_hid_n_report(ITF_MOUSE, RID_SYSTEM, &c, 1); }
    void mouse(uint8_t b, int8_t x, int8_t y, int8_t w, int8_t p) override { tud_hid_n_mouse_report(ITF_MOUSE, RID_MOUSE, b, x, y, w, p); }
    void touch(bool d, uint16_t x, uint16_t y) override {
        const TouchReport r = {static_cast<uint8_t>(d), 0, x, y, 1};
        tud_hid_n_report(ITF_TOUCH, RID_TOUCH, &r, sizeof r);
    }

  private:
    int64_t wokeAt_ = 0;
    // S22 uxlagan boʻlsa, buyruqdan oldin uygʻotadi
    bool awake() {
        if (!tud_suspended()) return true;
        const int64_t n = esp_timer_get_time();
        if (n - wokeAt_ > 500000) { wokeAt_ = n; tud_remote_wakeup(); }
        return false;
    }
} sink;

}  // namespace

extern "C" uint8_t const *tud_hid_descriptor_report_cb(uint8_t itf) {
    return itf == ITF_KEYBOARD ? kKeyboard : itf == ITF_MOUSE ? kMouse : kTouch;
}

extern "C" uint16_t tud_hid_get_report_cb(uint8_t itf, uint8_t id, hid_report_type_t type, uint8_t *buf, uint16_t len) {
    if (itf == ITF_TOUCH && type == HID_REPORT_TYPE_FEATURE && id == RID_TOUCH_MAX && len) {
        buf[0] = 1;
        return 1;
    }
    return 0;
}

extern "C" void tud_hid_set_report_cb(uint8_t, uint8_t, hid_report_type_t, uint8_t const *, uint16_t) {}  // Caps Lock chirogʻi kerak emas

void hidStart() {
    tinyusb_config_t c = TINYUSB_DEFAULT_CONFIG();
    c.descriptor.device = &kDevice;
    c.descriptor.string = kStrings;
    c.descriptor.string_count = sizeof kStrings / sizeof *kStrings;
    c.descriptor.full_speed_config = kConfig;
    ESP_ERROR_CHECK(tinyusb_driver_install(&c));
}

int hidState() { return !tud_mounted() ? 0 : tud_suspended() ? 2 : 1; }
poko::HidSink &hidSink() { return sink; }

#endif
