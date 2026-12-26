// Emissor: pinos da placa, buzzer e leitura da bateria, usados pelo programa principal e pelo teste.
#pragma once
#include <Arduino.h>

// ------------------------------------------------------------------ Pinos (ESP32-C3 SuperMini)
constexpr int PINO_BOTAO   = 4;  // botão entre GPIO4 e GND (pull-up interno); também acorda do deep sleep
constexpr int PINO_LED     = 3;  // LED + 330 Ω (saiu do GPIO8, que é pino de boot e já tem LED na placa)
constexpr int PINO_BUZZER  = 5;  // sinal do módulo buzzer ativo
constexpr int PINO_BATERIA = 1;  // meio do divisor 100k/100k (ADC1)

// O módulo comprado (MH-FMD, "低电平触发" na placa) apita com o pino em LOW e fica quieto em HIGH.
// Se trocar por um módulo que apita em HIGH, mude aqui.
constexpr int BUZZER_LIGA = LOW;

inline void buzzer(bool ligado) { digitalWrite(PINO_BUZZER, ligado ? BUZZER_LIGA : !BUZZER_LIGA); }

inline void bipe(int vezes, int duracaoMs = 80, int pausaMs = 80) {
  for (int i = 0; i < vezes; i++) {
    buzzer(true);
    delay(duracaoMs);
    buzzer(false);
    delay(pausaMs);
  }
}

inline int lerBateriaMv() {
  // O divisor corta a tensão pela metade; analogReadMilliVolts já aplica a calibração do ADC.
  uint32_t soma = 0;
  for (int i = 0; i < 16; i++) soma += analogReadMilliVolts(PINO_BATERIA);
  return (soma / 16) * 2;
}

inline bool botaoApertado() { return digitalRead(PINO_BOTAO) == LOW; }

inline void iniciarPlaca() {
  // Primeiro de tudo, deixa o buzzer em repouso: o pull-up segura o pino em HIGH e o nível é
  // definido antes de virar saída, para não sair um bipe falso ao ligar.
  pinMode(PINO_BUZZER, INPUT_PULLUP);
  buzzer(false);
  pinMode(PINO_BUZZER, OUTPUT);
  buzzer(false);
  pinMode(PINO_BOTAO, INPUT_PULLUP);
  pinMode(PINO_LED, OUTPUT);
  analogSetAttenuation(ADC_11db);
}
