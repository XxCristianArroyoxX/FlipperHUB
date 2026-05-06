#pragma once

// ═══════════════════════════════════════════
// FlipperHub Cloud — Configuración global
// Cambia aquí tus datos antes de compilar
// ═══════════════════════════════════════════

// ── WiFi y API ───────────────────────────────
#define WIFI_SSID      "TU_WIFI"
#define WIFI_PASSWORD  "TU_PASSWORD"
#define API_URL        "http://192.168.1.XX:8000"

// ── Versión ──────────────────────────────────
#define FW_VERSION     "v1.0.0"

// ── Pines I2C (OLED + PN532) ─────────────────
#define PIN_SDA        21
#define PIN_SCL        22

// ── Pines SPI (MicroSD) ───────────────────────
#define PIN_SD_CS      5
#define PIN_SPI_SCK    18
#define PIN_SPI_MISO   19
#define PIN_SPI_MOSI   23

// ── Pines IR ─────────────────────────────────
#define PIN_IR_TX      25
#define PIN_IR_RX      26

// ── Pines Joystick ───────────────────────────
#define PIN_JOY_SW     32   // Botón central
#define PIN_JOY_X      34   // Eje X (VRx)
#define PIN_JOY_Y      35   // Eje Y (VRy)
// Nota: si X e Y están invertidos intercambia 34 y 35

// ── Display ───────────────────────────────────
#define OLED_ADDR      0x3C
#define OLED_WIDTH     128
#define OLED_HEIGHT    64
#define DISPLAY_WHITE  SSD1306_WHITE
#define DISPLAY_BLACK  SSD1306_BLACK

// ── Timeouts ─────────────────────────────────
#define WIFI_TIMEOUT_MS    10000   // 10 segundos
#define RFID_TIMEOUT_MS    10000   // 10 segundos para leer tarjeta
#define BLE_SCAN_SECS      5       // segundos de escaneo BLES