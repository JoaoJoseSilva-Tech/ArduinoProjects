// Emissor (portão) — SKETCH DE TESTE DE BANCADA
// Serve para conferir a montagem da protoboard antes do firmware de verdade:
//   - ao ligar: pisca o LED e dá 1 bipe
//   - a cada 2 s: mostra no monitor serial a leitura da bateria (divisor 100k/100k)
//   - ao apertar o botão: acende o LED e dá 2 bipes rápidos
// Firmware final (a fazer): deep sleep, acorda pelo botão, Wi-Fi rápido, MQTT local com nuvem de reserva.

#include <Arduino.h>
#include "campainha_config.h"

// ------------------------------------------------------------------ Pinos (ESP32-C3 SuperMini)
constexpr int PINO_BOTAO   = 4;  // botão entre GPIO4 e GND (pull-up interno); também acorda do deep sleep
constexpr int PINO_LED     = 3;  // LED + 330 Ω (saiu do GPIO8, que é pino de boot e já tem LED na placa)
constexpr int PINO_BUZZER  = 5;  // sinal do módulo buzzer ativo
constexpr int PINO_BATERIA = 1;  // meio do divisor 100k/100k (ADC1)

// Muitos módulos de buzzer apitam com o pino em LOW. Se o seu apitar invertido, troque para LOW.
constexpr int BUZZER_LIGA = HIGH;

void buzzer(bool ligado) { digitalWrite(PINO_BUZZER, ligado ? BUZZER_LIGA : !BUZZER_LIGA); }

void bipe(int vezes, int duracaoMs = 80, int pausaMs = 80) {
  for (int i = 0; i < vezes; i++) {
    buzzer(true);
    delay(duracaoMs);
    buzzer(false);
    delay(pausaMs);
  }
}

int lerBateriaMv() {
  // O divisor corta a tensão pela metade; analogReadMilliVolts já aplica a calibração do ADC.
  uint32_t soma = 0;
  for (int i = 0; i < 16; i++) soma += analogReadMilliVolts(PINO_BATERIA);
  return (soma / 16) * 2;
}

void setup() {
  Serial.begin(115200);
  pinMode(PINO_BOTAO, INPUT_PULLUP);
  pinMode(PINO_LED, OUTPUT);
  pinMode(PINO_BUZZER, OUTPUT);
  buzzer(false);
  analogSetAttenuation(ADC_11db);

  delay(1500);  // tempo para o monitor serial conectar pela USB nativa
  Serial.println("\n[emissor] teste de bancada");

  for (int i = 0; i < 3; i++) {
    digitalWrite(PINO_LED, HIGH); delay(150);
    digitalWrite(PINO_LED, LOW);  delay(150);
  }
  bipe(1);
}

void loop() {
  static uint32_t ultimaLeitura = 0;
  static bool estavaApertado = false;

  bool apertado = digitalRead(PINO_BOTAO) == LOW;
  if (apertado && !estavaApertado) {
    Serial.println("[emissor] botão apertado");
    digitalWrite(PINO_LED, HIGH);
    bipe(2);
  } else if (!apertado && estavaApertado) {
    digitalWrite(PINO_LED, LOW);
  }
  estavaApertado = apertado;

  if (millis() - ultimaLeitura > 2000) {
    ultimaLeitura = millis();
    int mv = lerBateriaMv();
    Serial.printf("[emissor] bateria: %d mV%s\n", mv, mv < BATERIA_ALERTA_MV ? "  (abaixo do alerta)" : "");
  }
  delay(20);
}
