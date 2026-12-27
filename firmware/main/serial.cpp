// Kompyuterga ulangan sim (UART porti): har bir qator bitta JSON buyruq. MCP server shu yoʻldan ham ishlaydi.
#include <cstring>

#include "app.h"
#include "driver/uart.h"
#include "driver/uart_vfs.h"
#include "engine.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {
constexpr uart_port_t kPort = UART_NUM_0;

void rxTask(void *) {
    std::string line;
    bool skip = false, joined = false;
    char b[128];
    for (;;) {
        const int n = uart_read_bytes(kPort, b, sizeof b, pdMS_TO_TICKS(20));
        for (int i = 0; i < n; ++i) {
            if (b[i] == '\n' || b[i] == '\r') {
                if (!skip && !line.empty() && line[0] == '{') {
                    if (!joined) { appConnect(kSerialClient, true); joined = true; }
                    appMessage(kSerialClient, line.data(), line.size());
                }
                if (line.capacity() > 1024) std::string().swap(line);  // katta qatordan qolgan joy qaytariladi
                line.clear();
                skip = false;
            } else if (line.size() >= poko::Engine::kMaxMessage) {
                std::string().swap(line);
                skip = true;  // haddan uzun qator oxirigacha tashlanadi
            } else if (!skip) {
                line += b[i];
            }
        }
    }
}
}  // namespace

// Xabar bitta chaqiruvda, yangi qatordan yoziladi: yonma-yon chiqayotgan log yozuvi uni boʻlib yubormaydi
void serialSend(const std::string &json) {
    const std::string s = "\n" + json + "\n";
    uart_write_bytes(kPort, s.data(), s.size());
}

void serialStart() {
    ESP_ERROR_CHECK(uart_driver_install(kPort, 4096, 8192, 0, nullptr, 0));
    uart_vfs_dev_use_driver(kPort);
    xTaskCreate(rxTask, "serial", 4096, nullptr, 5, nullptr);
}
