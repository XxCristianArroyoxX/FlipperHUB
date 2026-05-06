
// ════════════════════════════════════════════
// sd_module.cpp
// ════════════════════════════════════════════
#include "sd_module.h"
#include "display.h"
#include "config.h"
#include <SD.h>
#include <SPI.h>

static bool _sdReady = false;

// ── Inicializar MicroSD ───────────────────────
bool sdInit() {
  // Inicializar bus SPI con los pines del config.h
  SPI.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI, PIN_SD_CS);

  if (!SD.begin(PIN_SD_CS)) {
    Serial.println("[SD] Error: No se pudo iniciar");
    Serial.println("[SD] Verifica: tarjeta insertada, pines y formato FAT32");
    _sdReady = false;
    return false;
  }

  // Info de la tarjeta
  uint64_t total = SD.totalBytes() / (1024 * 1024);
  uint64_t used  = SD.usedBytes()  / (1024 * 1024);
  Serial.printf("[SD] Lista — Total: %llu MB | Usado: %llu MB\n", total, used);
  Serial.printf("[SD] Archivos en /: %d\n", sdCountFiles());

  _sdReady = true;
  return true;
}

bool sdReady() { return _sdReady; }

// ── Guardar archivo JSON ──────────────────────
// prefix: "wifi", "ble", "rfid", "ir"
// Genera nombre único con timestamp
bool sdSave(String prefix, String jsonContent) {
  if (!_sdReady) {
    Serial.println("[SD] No lista — reintentando init");
    if (!sdInit()) return false;
  }

  // Nombre único: /wifi_1234567.json
  String fname = "/" + prefix + "_" + String(millis()) + ".json";

  File f = SD.open(fname, FILE_WRITE);
  if (!f) {
    Serial.println("[SD] Error al crear: " + fname);
    return false;
  }

  f.print(jsonContent);
  f.close();
  Serial.println("[SD] Guardado: " + fname + " (" + String(jsonContent.length()) + " bytes)");
  return true;
}

// ── Contar archivos en raíz ───────────────────
int sdCountFiles() {
  if (!_sdReady) return 0;
  File root = SD.open("/");
  if (!root) return 0;
  int count = 0;
  while (true) {
    File f = root.openNextFile();
    if (!f) break;
    if (!f.isDirectory()) count++;
    f.close();
  }
  root.close();
  return count;
}

// ── Listar archivos por Serial ────────────────
void sdListFiles() {
  if (!_sdReady) { Serial.println("[SD] No lista"); return; }
  File root = SD.open("/");
  if (!root) return;
  Serial.println("[SD] Archivos en tarjeta:");
  while (true) {
    File f = root.openNextFile();
    if (!f) break;
    Serial.printf("  %s — %d bytes\n", f.name(), f.size());
    f.close();
  }
  root.close();
}

// ── Procesar archivos para sync ───────────────
void sdProcessFiles(std::function<bool(String, String, String)> callback) {
  if (!_sdReady) return;
  File root = SD.open("/");
  if (!root) return;

  while (true) {
    File f = root.openNextFile();
    if (!f) break;
    String name = String(f.name());
    if (!name.endsWith(".json")) { f.close(); continue; }

    // Determinar endpoint según prefijo
    String ep = "";
    if      (name.startsWith("wifi")) ep = "/logs/wifi";
    else if (name.startsWith("ble"))  ep = "/logs/ble";
    else if (name.startsWith("rfid")) ep = "/logs/rfid";
    else if (name.startsWith("ir"))   ep = "/logs/ir";
    if (ep == "") { f.close(); continue; }

    // Leer contenido
    String body = "";
    while (f.available()) body += (char)f.read();
    f.close();

    // Llamar callback — si retorna true, borra el archivo
    if (callback(ep, body, name)) {
      sdDeleteFile(name);
    }
  }
  root.close();
}

// ── Borrar archivo específico ─────────────────
bool sdDeleteFile(String path) {
  if (!_sdReady) return false;
  if (!path.startsWith("/")) path = "/" + path;
  bool ok = SD.remove(path);
  Serial.println("[SD] " + String(ok ? "Borrado" : "Error borrando") + ": " + path);
  return ok;
}

// ── Borrar todos los archivos .json ───────────
void sdClearAll() {
  if (!_sdReady) return;
  File root = SD.open("/");
  if (!root) return;
  int count = 0;
  while (true) {
    File f = root.openNextFile();
    if (!f) break;
    String name = "/" + String(f.name());
    f.close();
    if (name.endsWith(".json")) {
      SD.remove(name);
      count++;
    }
  }
  root.close();
  Serial.printf("[SD] Limpiada — %d archivos borrados\n", count);
}

// ── Info de almacenamiento ────────────────────
uint64_t sdTotalBytes() { return _sdReady ? SD.totalBytes() : 0; }
uint64_t sdUsedBytes()  { return _sdReady ? SD.usedBytes()  : 0; }