// ════════════════════════════════════════════
// FlipperHub Cloud — main.cpp
// Menú principal + navegación con joystick
// ════════════════════════════════════════════
#include <Arduino.h>
#include "config.h"
#include "display.h"
#include "sd_module.h"
#include "wifi_module.h"
#include "ble_module.h"
#include "rfid_module.h"
#include "ir_module.h"

// ── Forward declarations ──────────────────────
void runModule(int idx);
void showStatus();
int  joyRead(int pin);

// ── Menú ─────────────────────────────────────
const char* MENU[] = {
  "> WiFi Scan",
  "> WiFi Sync",
  "> BLE Radar",
  "> BLE Spam",
  "> RFID/NFC",
  "> IR Captura",
  "> Estado"
};
const int MENU_SIZE = 7;
int  menuIndex  = 0;
bool inSubmenu  = false;
bool btnHeld    = false;

// ── Joystick ──────────────────────────────────
// Lee el joystick promediando 5 muestras para estabilizar el ADC
int joyRead(int pin) {
  long sum = 0;
  for (int i = 0; i < 5; i++) { sum += analogRead(pin); delay(2); }
  return sum / 5;
}

void handleJoystick() {
  if (inSubmenu) return;

  int x  = joyRead(PIN_JOY_X);
  int y  = joyRead(PIN_JOY_Y);
  bool sw = (digitalRead(PIN_JOY_SW) == LOW);

  // Valores típicos H2-504 en ESP32:
  // Reposo: X≈1800-2200, Y≈1800-2200
  // Arriba: Y≈0-400
  // Abajo:  Y≈3600-4095
  // Izq:    X≈0-400
  // Der:    X≈3600-4095
  const int DEAD_LOW  = 500;
  const int DEAD_HIGH = 3500;

  bool moved = false;

  if (y < DEAD_LOW) {
    // Arriba → subir en menú
    menuIndex = (menuIndex - 1 + MENU_SIZE) % MENU_SIZE;
    moved = true;
  } else if (y > DEAD_HIGH) {
    // Abajo → bajar en menú
    menuIndex = (menuIndex + 1) % MENU_SIZE;
    moved = true;
  } else if (x < DEAD_LOW) {
    // Izquierda → subir en menú (igual que arriba)
    menuIndex = (menuIndex - 1 + MENU_SIZE) % MENU_SIZE;
    moved = true;
  } else if (x > DEAD_HIGH) {
    // Derecha → bajar en menú (igual que abajo)
    menuIndex = (menuIndex + 1) % MENU_SIZE;
    moved = true;
  }

  if (moved) {
    displayMenu(MENU, MENU_SIZE, menuIndex);
    delay(250); // anti-rebote
  }

  // Botón central → seleccionar
  if (sw && !btnHeld) {
    btnHeld   = true;
    inSubmenu = true;
    runModule(menuIndex);
    inSubmenu = false;
    displayMenu(MENU, MENU_SIZE, menuIndex);
  }
  if (!sw) btnHeld = false;
}

// ── Ejecutar módulo seleccionado ──────────────
void runModule(int idx) {
  switch (idx) {
    case 0: wifiScan();    break;
    case 1: wifiSync();    break;
    case 2: bleRadar();    break;
    case 3: bleSpam();     break;
    case 4: rfidRead();    break;
    case 5: irCapture();   break;
    case 6: showStatus();  break;
  }
}

// ── Status del dispositivo ────────────────────
void showStatus() {
  long secs    = millis() / 1000;
  String up    = String(secs/3600) + "h " + String((secs%3600)/60) + "m";
  int files    = sdCountFiles();
  uint64_t used  = sdUsedBytes()  / 1024;
  uint64_t total = sdTotalBytes() / (1024*1024);

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,  0); display.println("=== Estado ===");
  display.setCursor(0, 12); display.print("FW: ");    display.println(FW_VERSION);
  display.setCursor(0, 22); display.print("Uptime: "); display.println(up);
  display.setCursor(0, 32); display.print("SD: ");    display.print(files); display.println(" archivos");
  display.setCursor(0, 42); display.print("SD: ");    display.print(used);  display.print("KB / ");
                             display.print(total);    display.println("MB");
  display.display();
  delay(4000);
}

// ═════════════════════════════════════════════
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("=== FlipperHub " + String(FW_VERSION) + " ===");

  // I2C global — se inicia UNA sola vez aquí
  Wire.begin(PIN_SDA, PIN_SCL);
  Serial.println("[I2C] Bus iniciado");

  // Escanear dispositivos I2C conectados
  Serial.println("[I2C] Escaneando dispositivos...");
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("[I2C] Dispositivo en 0x%02X\n", addr);
      found++;
    }
  }
  if (found == 0) Serial.println("[I2C] Ningún dispositivo encontrado — revisa SDA/SCL");
  else Serial.printf("[I2C] %d dispositivo(s) encontrado(s)\n", found);

  pinMode(PIN_JOY_SW, INPUT_PULLUP);
  // D33 puede ser VRy adicional — si el joystick tiene 5 pines
  // el quinto (generalmente D33) es un segundo eje o no se usa

  displayInit();
  displaySplash();

  // SD primero — todos los módulos dependen de ella
  if (!sdInit()) {
    displayMsg("SD: Error", "Verifica tarjeta", "Formato: FAT32");
    delay(3000);
  }

  wifiModuleInit();
  bleModuleInit();
  rfidModuleInit();
  irModuleInit();

  displayMenu(MENU, MENU_SIZE, menuIndex);
  Serial.println("FlipperHub listo.");
}

void loop() {
  handleJoystick();

  // IR escucha en background aunque no estés en el módulo
  irBackground();

  delay(40);
}