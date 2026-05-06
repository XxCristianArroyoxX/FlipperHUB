
// ════════════════════════════════════════════
// wifi_module.cpp
// ════════════════════════════════════════════
#include "wifi_module.h"
#include "display.h"
#include "config.h"
#include "sd_module.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <functional>

void wifiModuleInit() {
  WiFi.mode(WIFI_OFF);
}

// ── Conectar al WiFi ──────────────────────────
bool wifiConnect() {
  displayMsg("Conectando WiFi...", String(WIFI_SSID));
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start > WIFI_TIMEOUT_MS) {
      displayMsg("WiFi: Error", "Verifica SSID", "y contrasena");
      delay(2000);
      return false;
    }
    delay(300);
  }
  Serial.println("WiFi OK: " + WiFi.localIP().toString());
  return true;
}

void wifiOff() {
  WiFi.disconnect();
  WiFi.mode(WIFI_OFF);
}

// ── POST a la API ─────────────────────────────
bool postToAPI(String endpoint, String body) {
  if (WiFi.status() != WL_CONNECTED) return false;
  HTTPClient http;
  http.begin(String(API_URL) + endpoint);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(body);
  String resp = http.getString();
  http.end();
  Serial.printf("[API] %s → HTTP %d\n", endpoint.c_str(), code);
  return (code == 200 || code == 201);
}

// ── Módulo: WiFi Scan ─────────────────────────
void wifiScan() {
  displayMsg("Escaneando WiFi...", "Por favor espera");
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);

  int n = WiFi.scanNetworks();
  if (n == 0) {
    displayMsg("Sin redes", "encontradas");
    delay(2000);
    return;
  }

  // Mostrar en OLED
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.printf("WiFi: %d redes", n);
  for (int i = 0; i < min(n, 5); i++) {
    display.setCursor(0, 12 + i * 10);
    String ssid = WiFi.SSID(i);
    if (ssid.length() > 15) ssid = ssid.substring(0, 13) + "..";
    display.printf("%s %ddBm", ssid.c_str(), WiFi.RSSI(i));
  }
  display.display();

  // Armar JSON
  JsonDocument doc;
  JsonArray nets = doc["networks"].to<JsonArray>();
  for (int i = 0; i < n; i++) {
    JsonObject net  = nets.add<JsonObject>();
    net["ssid"]     = WiFi.SSID(i);
    net["rssi"]     = WiFi.RSSI(i);
    net["channel"]  = WiFi.channel(i);
  }

  // Guardar en SD
  String json;
  serializeJson(doc, json);
  sdSave("wifi", json);

  WiFi.scanDelete();
  WiFi.mode(WIFI_OFF);
  delay(2500);
}

// ── Módulo: WiFi Sync ─────────────────────────
void wifiSync() {
  if (!wifiConnect()) return;

  displayMsg("Sincronizando...", "Enviando archivos");

  // Status del dispositivo
  JsonDocument status;
  status["ip"]            = WiFi.localIP().toString();
  status["firmware"]      = FW_VERSION;
  status["active_module"] = "WiFi Sync";
  status["battery"]       = 100;
  long secs = millis() / 1000;
  status["uptime"] = String(secs / 3600) + "h " + String((secs%3600)/60) + "m";
  String statusJson;
  serializeJson(status, statusJson);
  postToAPI("/status", statusJson);

  // Enviar archivos de la SD usando sdProcessFiles
  int sent = 0, errors = 0;
  sdProcessFiles([&](String ep, String body, String fname) -> bool {
    if (postToAPI(ep, body)) {
      sent++;
      return true;  // borra el archivo
    } else {
      errors++;
      return false; // lo deja para reintentar
    }
  });

  displayMsg("Sync completo",
    "Enviados: " + String(sent),
    "Errores:  " + String(errors));
  delay(2500);
  wifiOff();
}