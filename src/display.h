// ════════════════════════════════════════════
// display.h — Declaraciones
// ════════════════════════════════════════════
#pragma once
#include <Adafruit_SSD1306.h>
#include "config.h"

extern Adafruit_SSD1306 display;

void displayInit();
void displaySplash();
void displayMsg(String line1, String line2 = "", String line3 = "");
void displayMenu(const char* items[], int count, int selected);
void displayClear();
