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
#include <ESP_I2S.h>
#include "placa_receptor.h"
#include "toques.h"

constexpr int BRILHO = 40;
constexpr int PAUSA_MS = 2000;       // entre um toque e outro
constexpr int PAUSA_FINAL_MS = 4000; // antes de recomeçar

Adafruit_NeoPixel anel(LEDS_ANEL, PINO_ANEL, NEO_GRB + NEO_KHZ800);
I2SClass i2s;
Sintetizador sintetizador(TAXA_AUDIO);

void pintarAnel(uint32_t cor) {
  anel.fill(cor);
  anel.show();
}

void tocarNota(const Timbre &timbre, const Nota &nota, float volume) {
  constexpr int BLOCO = 100;
  int16_t bloco[BLOCO * 2];
  const int total = TAXA_AUDIO * nota.duracaoMs / 1000;
  for (int n = 0; n < total; n += BLOCO) {
    const int qtd = min(BLOCO, total - n);
    for (int i = 0; i < qtd; i++) {
      float forca = Sintetizador::envelope(nota, n + i, total) * volume;
      int16_t s = (int16_t)sintetizador.proxima(timbre, nota, forca);
      bloco[2 * i] = s;
      bloco[2 * i + 1] = s;
    }
    i2s.write((const uint8_t *)bloco, qtd * 2 * sizeof(int16_t));
  }
}

void tocar(const Toque &toque) {
  static Timbre timbre;
  timbre.montar(toque.harmonicos, toque.quantosHarmonicos);
  Serial.printf("[toques] %s | volume: %d%%\n", toque.nome, (int)(lerVolume() * 100));
  pintarAnel(anel.Color(toque.r, toque.g, toque.b));
  for (int rep = 0; rep < toque.repeticoes; rep++) {
    for (int i = 0; i < toque.quantasNotas; i++) tocarNota(timbre, toque.notas[i], lerVolume());
  }
  tocarNota(timbre, {0, 200, 1}, 0);  // termina em silêncio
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
  i2s.setPins(PINO_I2S_BCLK, PINO_I2S_LRC, PINO_I2S_DIN);
  if (!i2s.begin(I2S_MODE_STD, TAXA_AUDIO, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    Serial.println("[toques] ERRO ao iniciar o I2S");
  }
  esperarMudo();
}

void loop() {
  for (const Toque &toque : TOQUES) {
    tocar(toque);
    delay(PAUSA_MS);
  }
  delay(PAUSA_FINAL_MS);
}
