
// ════════════════════════════════════════════
// display.cpp — Implementación
// ════════════════════════════════════════════
#include "display.h"

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

void displayInit() {
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("[OLED] ERROR: No se encontró display en 0x3C");
    Serial.println("[OLED] Verifica: VCC=3.3V, GND, SDA=GPIO21, SCL=GPIO22");
    return;
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.display();
  Serial.println("[OLED] SSD1306 iniciado OK");
}

void displaySplash() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(15, 8);  display.println("FlipperHub Cloud");
  display.setCursor(45, 22); display.println(FW_VERSION);
  display.drawRect(0, 0, OLED_WIDTH, OLED_HEIGHT, SSD1306_WHITE);
  display.setCursor(28, 45); display.println("Iniciando...");
  display.display();
  delay(2000);
}

void displayMsg(String l1, String l2, String l3) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 10); display.println(l1);
  if (l2 != "") { display.setCursor(0, 24); display.println(l2); }
  if (l3 != "") { display.setCursor(0, 38); display.println(l3); }
  display.display();
}

void displayMenu(const char* items[], int count, int selected) {
  display.clearDisplay();
  // Header
  display.fillRect(0, 0, OLED_WIDTH, 11, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(2, 2); display.print("FlipperHub");
  display.setTextColor(SSD1306_WHITE);
  // Items
  for (int i = 0; i < count; i++) {
    int y = 14 + i * 9;
    if (i == selected) {
      display.fillRect(0, y - 1, OLED_WIDTH, 9, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    } else {
      display.setTextColor(SSD1306_WHITE);
    }
    display.setCursor(4, y);
    display.print(items[i]);
  }
  display.display();
}

void displayClear() {
  display.clearDisplay();
  display.display();
}