
// ════════════════════════════════════════════
// ir_module.cpp
// ════════════════════════════════════════════
#include "ir_module.h"
#include "display.h"
#include "config.h"
#include "sd_module.h"
#include <IRremote.hpp>
#include <ArduinoJson.h>

static bool irActive = false;

void irModuleInit() {
  IrReceiver.begin(PIN_IR_RX, DISABLE_LED_FEEDBACK);
  Serial.println("[IR] Receptor listo en GPIO " + String(PIN_IR_RX));
}

// Guarda señal IR en SD
static void saveIR(String proto, String hex, int bits) {
  JsonDocument doc;
  doc["protocol"] = proto;
  doc["hex"]      = "0x" + hex;
  doc["bits"]     = bits;
  String json;
  serializeJson(doc, json);
  sdSave("ir", json);
  Serial.printf("[IR] %s 0x%s (%d bits)\n", proto.c_str(), hex.c_str(), bits);
}

// ── Módulo: IR Captura (activo, desde menú) ──
void irCapture() {
  irActive = true;
  displayMsg("IR: Esperando", "Apunta el control", "Joystick: salir");

  while (digitalRead(PIN_JOY_SW) == HIGH) {
    if (!IrReceiver.decode()) { delay(40); continue; }

    String proto = String(IrReceiver.decodedIRData.protocol);
    String hex   = String(IrReceiver.decodedIRData.decodedRawData, HEX);
    int bits     = IrReceiver.decodedIRData.numberOfBits;
    hex.toUpperCase();

    // Mostrar en OLED
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);  display.println("Senal capturada!");
    display.setCursor(0, 14); display.print("Proto: "); display.println(proto);
    display.setCursor(0, 26); display.print("Hex:   0x"); display.println(hex);
    display.setCursor(0, 38); display.print("Bits:  "); display.println(bits);
    display.display();

    saveIR(proto, hex, bits);
    IrReceiver.resume();
    delay(800);
  }

  irActive = false;
  IrReceiver.resume();
}

// ── Background: captura pasiva desde loop() ──
// Captura señales IR aunque no estés en el módulo
void irBackground() {
  if (irActive) return; // Ya está manejado por irCapture()
  if (!IrReceiver.decode()) return;

  String proto = String(IrReceiver.decodedIRData.protocol);
  String hex   = String(IrReceiver.decodedIRData.decodedRawData, HEX);
  int bits     = IrReceiver.decodedIRData.numberOfBits;
  hex.toUpperCase();

  if (hex != "0" && proto != "UNKNOWN") {
    saveIR(proto, hex, bits);
  }

  IrReceiver.resume();
}