#include "vigia.h"
#include <Arduino.h>

namespace {

constexpr uint32_t LIMITE_MS = 20000;  // nenhuma etapa normal chega perto disso

const char *volatile etapa = "início";
volatile uint32_t mudouEm = 0, avisos = 0;

// Roda à parte e com prioridade maior: continua viva mesmo se o loop() parar.
void tarefa(void *) {
  for (;;) {
    delay(1000);
    const uint32_t parado = millis() - mudouEm;
#ifdef VIGIA_DETALHADO
    static uint32_t antes = 0;
    const uint32_t agora = avisos;
    Serial.printf("[vigia] etapa \"%s\" há %lu ms, %lu etapas/s, memória livre %lu (mínimo %lu)\n", etapa, (unsigned long)parado,
                  (unsigned long)(agora - antes), (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMinFreeHeap());
    antes = agora;
#else
    if (parado > LIMITE_MS) {
      Serial.printf("[vigia] ERRO: travou em \"%s\"; reiniciando\n", etapa);
      Serial.flush();
      ESP.restart();
    }
#endif
  }
}

}  // namespace

void vigiaIniciar() {
  mudouEm = millis();
  xTaskCreatePinnedToCore(tarefa, "vigia", 4096, nullptr, 3, nullptr, 0);
}

void vigiaEtapa(const char *nome) {
  etapa = nome;
  mudouEm = millis();
  avisos = avisos + 1;
}
