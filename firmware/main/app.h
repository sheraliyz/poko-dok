// Modullar orasidagi umumiy bogʻlanish.
#pragma once
#include <string>

constexpr int kSerialClient = 0;  // kompyuterga ulangan sim; telefonlar 1 dan boshlanadi

void appConnect(int client, bool trusted);
void appDisconnect(int client);
bool appMessage(int client, const char *data, size_t len);
void appRestartSoon();
std::string appName();

void webStart();
void webSend(int client, const std::string &json);
void webClose(int client);

void serialStart();
void serialSend(const std::string &json);
