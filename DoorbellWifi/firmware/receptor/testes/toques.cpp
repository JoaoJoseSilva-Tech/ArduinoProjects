// Receptor (casa) — ESCOLHA DO TOQUE
// Toca 4 toques em sequência, cada um com uma cor do anel, para escolher o que se ouve melhor.
//   1 azul: dim-dom cheio | 2 verde: bipes | 3 amarelo: dois tons | 4 roxo: telefone
//
// Usar com a fonte de 5 V/2 A. Pela USB do PC, só com o botão no mudo.
// TRAVA: ao ligar, fica em silêncio com um ponto branco girando, até o botão passar pelo mudo.
// Assim ele nunca começa alto (o sentido do botão mudou neste programa).
// Gravar: py -m platformio run -d firmware/receptor -e teste_toques -t upload

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "som.h"

constexpr int BRILHO = 40;
constexpr int PAUSA_MS = 2000;       // entre um toque e outro
constexpr int PAUSA_FINAL_MS = 4000; // antes de recomeçar

Adafruit_NeoPixel anel(LEDS_ANEL, PINO_ANEL, NEO_GRB + NEO_KHZ800);

void pintarAnel(uint32_t cor) {
  anel.fill(cor);
  anel.show();
}

void apresentar(const Toque &toque) {
  Serial.printf("[toques] %s | volume: %d%%\n", toque.nome, (int)(lerVolume() * 100));
  pintarAnel(anel.Color(toque.r, toque.g, toque.b));
  tocar(toque);
  pintarAnel(0);
}

void esperarMudo() {
  Serial.println("[toques] travado: gire o botão até o mudo para começar");
  for (int passo = 0; lerVolume() > 0; passo++) {
    anel.clear();
    anel.setPixelColor(passo % LEDS_ANEL, anel.Color(255, 255, 255));
    anel.show();
    delay(80);
  }
  pintarAnel(0);
  Serial.println("[toques] liberado");
}

void setup() {
  Serial.begin(115200);
  iniciarVolume();
  anel.begin();
  anel.setBrightness(BRILHO);
  pintarAnel(0);
  Serial.println("\n[toques] escolha do toque");
  if (!iniciarSom()) Serial.println("[toques] ERRO ao iniciar o som");
  esperarMudo();
}

void loop() {
  for (const Toque &toque : TOQUES) {
    apresentar(toque);
    delay(PAUSA_MS);
  }
  delay(PAUSA_FINAL_MS);
}
