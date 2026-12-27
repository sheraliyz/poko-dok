// Doimiy xotira: Wi-Fi, PIN, kirish kaliti va tugmalar.
#pragma once
#include <string>

void storeInit();
void storeWifi(std::string &ssid, std::string &pass);
void storeSetWifi(const std::string &ssid, const std::string &pass);
bool storeHasPin();
bool storePinOk(const std::string &pin);
void storeSetPin(const std::string &pin);  // kirish kalitini ham yangilaydi
std::string storeKey();
std::string storeConfig();
void storeSetConfig(const std::string &json);
void storeResetAccess();  // Wi-Fi, PIN va kalit oʻchadi, tugmalar qoladi
