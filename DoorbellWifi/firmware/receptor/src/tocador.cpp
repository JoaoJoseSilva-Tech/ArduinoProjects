#include "tocador.h"
#include <Arduino.h>
#include "som.h"

namespace {

struct Pedido {
  const Toque *toque;
  int vezes;
};

float minimo = 0;
QueueHandle_t fila = nullptr;  // cabe um só pedido: o mais novo substitui o anterior
Pedido atual = {nullptr, 0};   // usado só pela tarefa do som
const Toque *volatile tocandoAgora = nullptr;

bool pediramOutro() {
  Pedido novo;
  return xQueuePeek(fila, &novo, 0) == pdTRUE && novo.toque != atual.toque;
}

void tarefaDoSom(void *) {
  for (;;) {
    xQueueReceive(fila, &atual, portMAX_DELAY);  // dorme até alguém pedir um toque
    int faltam = atual.vezes;
    while (faltam > 0) {
      tocandoAgora = atual.toque;
      Serial.printf("[som] \"%s\", faltam %d, botão de volume em %d%%\n", atual.toque->nome, faltam, (int)(lerVolume() * 100));
      tocar(*atual.toque, minimo, pediramOutro);
      faltam--;
      if (xQueueReceive(fila, &atual, 0) == pdTRUE) faltam = atual.vezes;
      if (faltam > 0) pausar(PAUSA_ENTRE_VEZES_MS);
    }
    tocandoAgora = nullptr;
  }
}

}  // namespace

void tocadorIniciar(float volumeMinimo) {
  minimo = volumeMinimo;
  fila = xQueueCreate(1, sizeof(Pedido));
  // Prioridade maior que a do loop(): o som não engasga se a página ou a rede estiverem ocupadas.
  if (!fila || xTaskCreatePinnedToCore(tarefaDoSom, "som", 6144, nullptr, 2, nullptr, 1) != pdPASS) {
    Serial.println("[som] ERRO ao iniciar o tocador");
  }
}

void tocadorTocar(const Toque &toque, int vezes) {
  const Pedido pedido = {&toque, vezes};
  xQueueOverwrite(fila, &pedido);
}

const Toque *tocadorAtual() {
  Pedido esperando;
  if (tocandoAgora) return tocandoAgora;
  return fila && xQueuePeek(fila, &esperando, 0) == pdTRUE ? esperando.toque : nullptr;
}
