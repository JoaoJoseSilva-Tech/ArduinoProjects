// Receptor (casa) — TESTE SÓ DO ANEL WS2812
// Para separar problema de fiação de problema de programa quando o anel não acende.
// Os 12 LEDs acendem juntos: vermelho, verde, azul e apagado, 2 s cada. Sem som.
// Corrente: cerca de 40 mA com o brilho abaixo, tranquilo para a USB do PC.
// Gravar: py -m platformio run -d firmware/receptor -e teste_anel -t upload

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

constexpr int PINO_ANEL = 27;  // DI do anel, via 330 Ω
constexpr int LEDS_ANEL = 12;
constexpr int BRILHO    = 40;  // de 0 a 255

Adafruit_NeoPixel anel(LEDS_ANEL, PINO_ANEL, NEO_GRB + NEO_KHZ800);

void mostrar(const char *nome, uint32_t cor) {
  Serial.printf("[anel] %s\n", nome);
  anel.fill(cor);
  anel.show();
  delay(2000);
}

void setup() {
  Serial.begin(115200);
  anel.begin();
  anel.setBrightness(BRILHO);
  Serial.println("\n[anel] teste do anel no GPIO 27");
}

void loop() {
  mostrar("vermelho", anel.Color(255, 0, 0));
  mostrar("verde", anel.Color(0, 255, 0));
  mostrar("azul", anel.Color(0, 0, 255));
  mostrar("apagado", 0);
}
