// Platadagi rangli chiroq.
#pragma once
#include <cstdint>

enum class LedState {
    Setup,       // koʻk miltillaydi: "Poko-Dok" tarmogʻi yoniq, sozlash kutilmoqda
    Connecting,  // sariq miltillaydi: Wi-Fi ga ulanyapti
    NoPhone,     // yashil miltillaydi: Wi-Fi bor, S22 ulanmagan
    Ready,       // yashil yonib turadi
    Holding,     // qizil miltillaydi: BOOT bosib turilibdi
    Reset,       // qizil: sozlamalar oʻchirildi
};

void ledStart();
void ledSet(LedState s, uint32_t tick100ms);
