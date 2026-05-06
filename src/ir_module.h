// ════════════════════════════════════════════
// ir_module.h
// ════════════════════════════════════════════
#pragma once
#include <Arduino.h>

void irModuleInit();
void irCapture();
void irBackground(); // Se llama en loop() para captura pasiva
