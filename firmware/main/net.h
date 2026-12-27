// Tarmoq: uy Wi-Fi siga ulanish, birinchi sozlash uchun oʻz tarmogʻi va pokodok.local nomi.
#pragma once
#include <string>
#include <vector>

#include "wifi.h"

using poko::NetInfo;
using poko::Phase;

struct NetAp {
    std::string ssid;
    int rssi = 0;
    bool locked = false;
};

void netStart();
NetInfo netInfo();
std::vector<NetAp> netScan();
// Sozlash sahifasidan: yangi tarmoqqa ulanib koʻradi, faqat ulansa saqlaydi. pin boʻsh boʻlsa eskisi qoladi.
void netTry(const std::string &ssid, const std::string &pass, const std::string &pin);
