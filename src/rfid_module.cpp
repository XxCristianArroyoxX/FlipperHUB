
// ════════════════════════════════════════════
// rfid_module.cpp
// ════════════════════════════════════════════
#include "rfid_module.h"
#include "display.h"
#include "config.h"
#include "sd_module.h"
#include <Wire.h>
#include <Adafruit_PN532.h>
#include <ArduinoJson.h>

// I2C: pasa -1 en IRQ y RESET para que use Wire automáticamente
#define PN532_IRQ   -1
#define PN532_RESET -1
static Adafruit_PN532 nfc(PN532_IRQ, PN532_RESET);

void rfidModuleInit() {
  // Wire.begin() ya fue llamado en setup() — no repetir
  nfc.begin();
  uint32_t ver = nfc.getFirmwareVersion();
  if (!ver) {
    Serial.println("[RFID] PN532 no encontrado — verifica conexion I2C");
    return;
  }
  Serial.printf("[RFID] PN532 firmware v%d.%d\n",
    (ver >> 16) & 0xFF, (ver >> 8) & 0xFF);
  nfc.SAMConfig();
  Serial.println("[RFID] PN532 listo");
}

// ── Módulo: Leer tarjeta RFID/NFC ────────────
void rfidRead() {
  displayMsg("Acerca tarjeta", "o llavero RFID", "Joystick: salir");

  uint8_t uid[7];
  uint8_t uidLen;
  unsigned long start = millis();

  while (digitalRead(PIN_JOY_SW) == HIGH) {
    // Timeout
    if (millis() - start > RFID_TIMEOUT_MS) {
      displayMsg("Timeout", "Sin tarjeta", "detectada");
      delay(1500);
      return;
    }

    if (!nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLen, 300))
      continue;

    // Formatear UID como HEX
    String uidStr = "";
    for (int i = 0; i < uidLen; i++) {
      if (uid[i] < 0x10) uidStr += "0";
      uidStr += String(uid[i], HEX);
      if (i < uidLen - 1) uidStr += ":";
    }
    uidStr.toUpperCase();

    // Determinar tipo por longitud de UID
    String tipo = (uidLen == 4) ? "Mifare Classic" :
                  (uidLen == 7) ? "Mifare Ultralight / NFC" : "Desconocido";

    // Mostrar en OLED
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);  display.println("Tarjeta detectada!");
    display.setCursor(0, 14); display.println("UID:");
    display.setCursor(0, 24); display.println(uidStr);
    display.setCursor(0, 38); display.println(tipo);
    display.display();

    Serial.printf("[RFID] UID: %s | Tipo: %s\n", uidStr.c_str(), tipo.c_str());

    // Guardar en SD
    JsonDocument doc;
    doc["uid"]  = uidStr;
    doc["type"] = tipo;
    String json;
    serializeJson(doc, json);
    sdSave("rfid", json);

    delay(3000);
    return;
  }
}