// Som: liga o amplificador (MAX98357A, por I2S) e toca os toques de toques.h.
#pragma once
#include <Arduino.h>
#include <ESP_I2S.h>
#include "placa_receptor.h"
#include "toques.h"

inline I2SClass i2s;
inline Sintetizador sintetizador(TAXA_AUDIO);

inline bool iniciarSom() {
  i2s.setPins(PINO_I2S_BCLK, PINO_I2S_LRC, PINO_I2S_DIN);
  // 16 bits estéreo; o MAX98357A (SD solto) mistura L+R
  return i2s.begin(I2S_MODE_STD, TAXA_AUDIO, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
}

inline void tocarNota(const Timbre &timbre, const Nota &nota, float volume) {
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

inline void pausar(int ms) { tocarNota(Timbre(), {0, ms, 1}, 0); }

// Toca do começo ao fim e só então volta. O botão de volume vale durante o toque.
// volumeMinimo (0 a 1): por mais que se baixe o botão, o som não fica abaixo disso.
// parar: se passada, é consultada a cada nota; quando devolver true, o toque termina ali.
inline void tocar(const Toque &toque, float volumeMinimo = 0.0f, bool (*parar)() = nullptr) {
  static Timbre timbre;
  timbre.montar(toque.harmonicos, toque.quantosHarmonicos);
  const int total = toque.repeticoes * toque.quantasNotas;
  for (int i = 0; i < total && !(parar && parar()); i++) {
    tocarNota(timbre, toque.notas[i % toque.quantasNotas], fmaxf(lerVolume(), volumeMinimo));
  }
  tocarNota(timbre, {0, 200, 1}, 0);  // termina em silêncio
}
