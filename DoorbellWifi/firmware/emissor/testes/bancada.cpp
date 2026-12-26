// Emissor (portão) — SKETCH DE TESTE DE BANCADA
// Serve para conferir a montagem da protoboard antes do firmware de verdade:
//   - ao ligar: pisca o LED e dá 1 bipe
//   - a cada 2 s: mostra no monitor serial a leitura da bateria (divisor 100k/100k)
//   - ao apertar o botão: acende o LED e dá 2 bipes rápidos
// Gravar com: pio run -d firmware/emissor -e teste_bancada -t upload

#include <Arduino.h>
#include "campainha_config.h"
#include "placa_emissor.h"

void setup() {
  iniciarPlaca();
  Serial.begin(115200);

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
