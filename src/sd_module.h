
// ════════════════════════════════════════════
// sd_module.h
// ════════════════════════════════════════════
#pragma once
#include <Arduino.h>
#include <functional>

// Inicialización
bool sdInit();
bool sdReady();

// Guardar datos
bool sdSave(String prefix, String jsonContent);

// Leer archivos
int  sdCountFiles();
void sdListFiles();

// Borrar
bool sdDeleteFile(String path);
void sdClearAll();

// Leer y procesar archivos para sync
// Llama callback(endpoint, body, filename) por cada .json encontrado
void sdProcessFiles(std::function<bool(String, String, String)> callback);

// Info
uint64_t sdTotalBytes();
uint64_t sdUsedBytes();
