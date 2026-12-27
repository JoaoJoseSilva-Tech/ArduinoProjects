#include "vigia.h"
#include <Arduino.h>
#ifdef VIGIA_DETALHADO
#include <esp_netif.h>
#include <lwip/priv/tcp_priv.h>
#endif

namespace {

constexpr uint32_t LIMITE_MS = 20000;  // nenhuma etapa normal chega perto disso

const char *volatile etapa = "início";
volatile uint32_t mudouEm = 0, avisos = 0;

#ifdef VIGIA_DETALHADO
// Lista quem está conectado na placa e em que estado. Roda dentro da tarefa da rede, a única que pode olhar essas listas.
esp_err_t listarConexoes(void *) {
  int esperando = 0;
  for (tcp_pcb *c = tcp_tw_pcbs; c; c = c->next) esperando++;  // já fechadas, em quarentena
  int ativas = 0;
  for (tcp_pcb *c = tcp_active_pcbs; c; c = c->next) {
    ativas++;
    Serial.printf("[vigia]   porta %u <- %s:%u %s\n", c->local_port, ipaddr_ntoa(&c->remote_ip), c->remote_port, tcp_debug_state_str(c->state));
  }
  Serial.printf("[vigia] conexões: %d ativas, %d em quarentena\n", ativas, esperando);
  return ESP_OK;
}
#endif

// Roda à parte e com prioridade maior: continua viva mesmo se o loop() parar.
void tarefa(void *) {
  for (;;) {
    delay(1000);
    // Nesta ordem: se o loop() avisar entre as duas leituras, a conta dá um tempo pequeno, e não um número negativo (que vira gigante e reiniciaria a placa).
    const uint32_t desde = mudouEm;
    const uint32_t parado = millis() - desde;
#ifdef VIGIA_DETALHADO
    static uint32_t antes = 0;
    const uint32_t agora = avisos;
    Serial.printf("[vigia] etapa %s há %lu ms, %lu etapas/s, memória livre %lu (mínimo %lu)\n", etapa, (unsigned long)parado,
                  (unsigned long)(agora - antes), (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMinFreeHeap());
    antes = agora;
    static int volta = 0;
    if (++volta % 3 == 0) esp_netif_tcpip_exec(listarConexoes, nullptr);
#else
    if (parado > LIMITE_MS) {
      Serial.printf("[vigia] ERRO: travou em %s; reiniciando\n", etapa);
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
