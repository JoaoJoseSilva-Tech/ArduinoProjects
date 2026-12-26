// Receptor: pinos da placa e leitura do botão de volume, usados pelo programa principal e pelos testes.
#pragma once
#include <Arduino.h>
#include <math.h>

// ------------------------------------------------------------------ Pinos (ESP32 DevKit V1, 30 pinos)
constexpr int PINO_I2S_BCLK = 26;  // MAX98357A BCLK
constexpr int PINO_I2S_LRC  = 25;  // MAX98357A LRC (WS)
constexpr int PINO_I2S_DIN  = 33;  // MAX98357A DIN
constexpr int PINO_ANEL     = 27;  // DI do anel WS2812 (via 330 Ω)
constexpr int PINO_VOLUME   = 34;  // cursor do potenciômetro 10k (só entrada, ADC1)
constexpr int PINO_VOLUME_ALIM = 32;  // fica sempre em HIGH: alimenta o potenciômetro com 3,3 V (0,33 mA)
// Todos os pinos usados estão do mesmo lado da DevKit: na protoboard só sobra furo livre de um lado.

constexpr int LEDS_ANEL     = 12;
constexpr int TAXA_AUDIO    = 16000;

inline void iniciarVolume() {
  pinMode(PINO_VOLUME_ALIM, OUTPUT);
  digitalWrite(PINO_VOLUME_ALIM, HIGH);
  analogSetAttenuation(ADC_11db);
}

// Devolve o volume de 0.0 a 1.0, com o botão girando no sentido certo.
// Como está ligado, o pot lê ao contrário e fora de proporção: 100% num extremo, 19% no meio e 0% no outro.
// O expoente desfaz a curva (0,5^2,4 = 0,19) e devolve a posição do botão, já invertida.
// O ADC do ESP32 não enxerga abaixo de uns 4%, que cairia no lado alto: esse ponto já vale volume cheio.
// Se um fio do pot soltar, a leitura vai a 0 e o volume fica CHEIO: numa campainha é melhor do que ficar muda.
inline float lerVolume() {
  constexpr int AMOSTRAS = 16;
  constexpr float EXPOENTE = 1.0f / 2.4f;
  constexpr float LEITURA_CHEIO = 0.04f;

  uint32_t soma = 0;
  for (int i = 0; i < AMOSTRAS; i++) soma += analogRead(PINO_VOLUME);
  float leitura = soma / (4095.0f * AMOSTRAS);

  float posicao = (1.0f - powf(leitura, EXPOENTE)) / (1.0f - powf(LEITURA_CHEIO, EXPOENTE));
  posicao = constrain(posicao, 0.0f, 1.0f);
  if (posicao < 0.02f) return 0.0f;  // garante o mudo no fim do curso
  return posicao * posicao;          // o ouvido percebe melhor o volume subindo ao quadrado
}
