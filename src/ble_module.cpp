
// ════════════════════════════════════════════
// ble_module.cpp
// ════════════════════════════════════════════
#include "ble_module.h"
#include "display.h"
#include "config.h"
#include "sd_module.h"
#include <ArduinoJson.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertising.h>

static BLEScan* bleScan = nullptr;

void bleModuleInit() {
  BLEDevice::init("FlipperHub");
  bleScan = BLEDevice::getScan();
  bleScan->setActiveScan(true);
  bleScan->setInterval(100);
  bleScan->setWindow(99);
}

// ── Módulo: BLE Radar ─────────────────────────
void bleRadar() {
  displayMsg("Escaneando BLE...", String(BLE_SCAN_SECS) + " segundos");

  BLEScanResults results = bleScan->start(BLE_SCAN_SECS, false);
  int count = results.getCount();

  // Mostrar en OLED
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.printf("BLE: %d dispositivos", count);
  for (int i = 0; i < min(count, 5); i++) {
    BLEAdvertisedDevice dev = results.getDevice(i);
    display.setCursor(0, 12 + i * 10);
    String mac = dev.getAddress().toString().c_str();
    display.printf("%s %d", mac.substring(0,11).c_str(), dev.getRSSI());
  }
  display.display();

  // Armar JSON
  JsonDocument doc;
  JsonArray devs = doc["devices"].to<JsonArray>();
  for (int i = 0; i < count; i++) {
    BLEAdvertisedDevice dev = results.getDevice(i);
    JsonObject d  = devs.add<JsonObject>();
    d["mac"]      = dev.getAddress().toString().c_str();
    d["rssi"]     = dev.getRSSI();
    d["name"]     = dev.haveName() ? dev.getName().c_str() : "";
  }

  // Guardar en SD
  String json;
  serializeJson(doc, json);
  sdSave("ble", json);

  bleScan->clearResults();
  delay(2500);
}

// ── Módulo: BLE Spam ──────────────────────────
// Emite paquetes BLE tipo Apple — solo educativo
void bleSpam() {
  displayMsg("BLE Spam activo", "Joystick: salir");

  BLEAdvertising* adv = BLEDevice::getAdvertising();
  uint8_t payload[] = {
    0x1e, 0xff, 0x4c, 0x00, 0x02, 0x15,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0xc5
  };

  BLEAdvertisementData advData;
  advData.addData(std::string((char*)payload, sizeof(payload)));
  adv->setAdvertisementData(advData);

  int count = 0;
  while (digitalRead(PIN_JOY_SW) == HIGH) {
    adv->start();
    delay(80);
    adv->stop();
    count++;
    if (count % 10 == 0) {
      display.setCursor(0, 40);
      display.setTextColor(SSD1306_WHITE, SSD1306_BLACK);
      display.printf("Paquetes: %d    ", count);
      display.display();
    }
  }

  displayMsg("BLE Spam", "Detenido", "Paq: " + String(count));
  delay(1500);
}