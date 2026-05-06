// ════════════════════════════════════════════
// wifi_module.h
// ════════════════════════════════════════════
#pragma once
#include <Arduino.h>

void wifiModuleInit();
void wifiScan();
void wifiSync();
bool wifiConnect();
void wifiOff();
bool postToAPI(String endpoint, String body);
