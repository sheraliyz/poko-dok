#include "led.h"

#include "sdkconfig.h"

#if CONFIG_POKO_BOARD_DEVKIT && !CONFIG_POKO_SIM
#include "led_strip.h"

namespace {
// DevKitC-1 ning 1.0 versiyasida chiroq GPIO48 da, 1.1 versiyasida GPIO38 da. Ikkalasiga ham yuboriladi.
constexpr int kPins[] = {48, 38};
led_strip_handle_t strip[2];
uint32_t shown = 0xFFFFFFFF;
}  // namespace

void ledStart() {
    for (int i = 0; i < 2; ++i) {
        led_strip_config_t c = {};
        c.strip_gpio_num = kPins[i];
        c.max_leds = 1;
        c.led_model = LED_MODEL_WS2812;
        c.color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB;
        led_strip_rmt_config_t r = {};
        r.resolution_hz = 10 * 1000 * 1000;
        if (led_strip_new_rmt_device(&c, &r, &strip[i]) != ESP_OK) strip[i] = nullptr;
    }
}

void ledSet(LedState s, uint32_t t) {
    const bool on = t % 10 < 5;
    uint32_t rgb = 0;
    switch (s) {
        case LedState::Setup: rgb = on ? 0x000018 : 0; break;
        case LedState::Connecting: rgb = on ? 0x100800 : 0; break;
        case LedState::NoPhone: rgb = on ? 0x000C00 : 0; break;
        case LedState::Ready: rgb = 0x020800; break;
        case LedState::Holding: rgb = t % 2 ? 0x180000 : 0; break;
        case LedState::Reset: rgb = 0x300000; break;
    }
    if (rgb == shown) return;
    shown = rgb;
    for (led_strip_handle_t h : strip)
        if (h && led_strip_set_pixel(h, 0, rgb >> 16, rgb >> 8 & 255, rgb & 255) == ESP_OK) led_strip_refresh(h);
}

#else
void ledStart() {}
void ledSet(LedState, uint32_t) {}
#endif
