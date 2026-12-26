// Receptor (casa) — SKETCH DE TESTE DE BANCADA
// Serve para conferir a montagem da protoboard antes do firmware de verdade:
//   - anel WS2812 gira uma luz azul
//   - a cada 5 s toca um "dim-dom" no alto-falante (MAX98357A por I2S)
//   - o potenciômetro controla o volume; a leitura aparece no monitor serial
// Firmware final (a fazer): Wi-Fi, broker local (PicoMQTT), toque + voz da flash, anel piscando, LWT/heartbeat.

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <ESP_I2S.h>
#include <math.h>
#include "campainha_config.h"

// ------------------------------------------------------------------ Pinos (ESP32 DevKit V1, 30 pinos)
constexpr int PINO_I2S_BCLK = 26;  // MAX98357A BCLK
constexpr int PINO_I2S_LRC  = 25;  // MAX98357A LRC (WS)
constexpr int PINO_I2S_DIN  = 33;  // MAX98357A DIN
constexpr int PINO_ANEL     = 27;  // DIN do anel WS2812 (via 330 Ω)
constexpr int PINO_VOLUME   = 34;  // cursor do potenciômetro 10k (só entrada, ADC1)
constexpr int PINO_VOLUME_ALIM = 32;  // fica sempre em HIGH: alimenta o potenciômetro com 3,3 V (0,33 mA)
// Todos os pinos usados estão do mesmo lado da DevKit: na protoboard só sobra furo livre de um lado.

constexpr int LEDS_ANEL     = 12;
constexpr int TAXA_AUDIO    = 16000;

// Amplitude com o botão em 100% (fundo de escala: 32767).
// 12000 (37%) poupa a USB do PC. O ambiente teste_volume usa 26000 (79%), só com a fonte de 5 V/2 A:
// com o ganho de 9 dB (GAIN solto) dá uns 4 V de pico, cerca de 2 W em 4 Ω, sem ceifar nem passar dos 3 W do falante.
#ifndef AMPLITUDE_MAXIMA
#define AMPLITUDE_MAXIMA 12000
#endif

Adafruit_NeoPixel anel(LEDS_ANEL, PINO_ANEL, NEO_GRB + NEO_KHZ800);
I2SClass i2s;

void iniciarI2S() {
  i2s.setPins(PINO_I2S_BCLK, PINO_I2S_LRC, PINO_I2S_DIN);
  // 16 bits estéreo; o MAX98357A (SD solto) mistura L+R
  if (!i2s.begin(I2S_MODE_STD, TAXA_AUDIO, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    Serial.println("[receptor] ERRO ao iniciar o I2S");
  }
}

// Devolve o volume de 0.0 a 1.0, com o botão girando no sentido certo.
// Como está ligado, o pot lê ao contrário e fora de proporção: 100% num extremo, 19% no meio e 0% no outro.
// O expoente desfaz a curva (0,5^2,4 = 0,19) e devolve a posição do botão, já invertida.
// O ADC do ESP32 não enxerga abaixo de uns 4%, que cairia no lado alto: esse ponto já vale volume cheio.
float lerVolume() {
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

void tocarNota(float freqHz, int duracaoMs, float volume) {
  const int total = TAXA_AUDIO * duracaoMs / 1000;
  int16_t bloco[128 * 2];
  for (int n = 0; n < total; n += 128) {
    for (int i = 0; i < 128; i++) {
      int k = n + i;
      float envelope = 1.0f - (float)k / total;  // decai como um sino
      int16_t s = (int16_t)(sinf(2 * PI * freqHz * k / TAXA_AUDIO) * envelope * volume * AMPLITUDE_MAXIMA);
      bloco[2 * i] = s;
      bloco[2 * i + 1] = s;
    }
    i2s.write((const uint8_t *)bloco, sizeof(bloco));
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PINO_VOLUME_ALIM, OUTPUT);
  digitalWrite(PINO_VOLUME_ALIM, HIGH);
  analogSetAttenuation(ADC_11db);
  anel.begin();
  anel.setBrightness(60);
  anel.show();
  Serial.printf("\n[receptor] teste de bancada (amplitude máxima %d%%)\n", AMPLITUDE_MAXIMA * 100 / 32767);
  iniciarI2S();
}

void loop() {
  static uint32_t ultimoToque = 0;
  static int passo = 0;

  anel.clear();
  anel.setPixelColor(passo % LEDS_ANEL, anel.Color(0, 80, 255));
  anel.show();
  passo++;

  if (millis() - ultimoToque > 5000) {
    ultimoToque = millis();
    float vol = lerVolume();
    Serial.printf("[receptor] volume: %d%%\n", (int)(vol * 100));
    tocarNota(660, 400, vol);  // dim
    tocarNota(520, 700, vol);  // dom
    static const int16_t silencio[256] = {0};
    i2s.write((const uint8_t *)silencio, sizeof(silencio));  // evita estalo no fim
  }
  delay(80);
}
