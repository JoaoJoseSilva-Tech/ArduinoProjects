// Receptor — teste da rede: por que a placa responde devagar?
// Liga uma parte do programa de cada vez e fica 30 s em cada fase. Enquanto isso, o PC faz ping na placa.
// A fase em que o ping piora aponta o culpado. Usa o Wi-Fi já salvo pela página. Não toca som.
// Gravar com: pio run -d firmware/receptor -e teste_rede -t upload

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <PicoMQTT.h>
#include <Preferences.h>
#include <WiFi.h>
#include "som.h"

constexpr uint32_t FASE_MS = 30000;

Adafruit_NeoPixel anel(LEDS_ANEL, PINO_ANEL, NEO_GRB + NEO_KHZ800);
PicoMQTT::Server broker(1883);

// Fica 30 s fazendo só o que a fase pede.
void fase(int numero, const char *nome, bool comAnel, bool comBroker) {
  Serial.printf("[teste] fase %d: %s | sinal %d dBm\n", numero, nome, (int)WiFi.RSSI());
  const uint32_t desde = millis();
  uint32_t ultimoAnel = 0;
  while (millis() - desde < FASE_MS) {
    if (comAnel && millis() - ultimoAnel >= 40) {
      ultimoAnel = millis();
      anel.show();
    }
    if (comBroker) broker.loop();
    delay(2);
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n[teste] iniciando");
  iniciarVolume();
  anel.begin();
  anel.show();

  Preferences flash;
  flash.begin("rede", true);
  const String nome = flash.getString("nome", ""), senha = flash.getString("senha", "");
  flash.end();
  WiFi.persistent(false);
  WiFi.setHostname("campainha");
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(nome.c_str(), senha.c_str());
  while (WiFi.status() != WL_CONNECTED) delay(100);
  WiFi.setSleep(false);
  Serial.printf("[teste] conectado, endereço %s, canal %d\n", WiFi.localIP().toString().c_str(), (int)WiFi.channel());

  fase(1, "só o Wi-Fi", false, false);
  fase(2, "Wi-Fi + anel", true, false);
  broker.begin();
  fase(3, "Wi-Fi + broker", false, true);
  iniciarSom();  // o relógio do som passa a correr sem parar, mesmo em silêncio
  fase(4, "Wi-Fi + som ligado, em silêncio", false, false);
  i2s.end();
  fase(5, "só o Wi-Fi, de novo", false, false);
  WiFi.setTxPower(WIFI_POWER_11dBm);
  fase(6, "só o Wi-Fi, potência menor", false, false);
  iniciarSom();
  fase(7, "tudo junto, potência menor", true, true);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);
  fase(8, "tudo junto, potência máxima", true, true);
  Serial.println("[teste] fim");
}

void loop() { delay(1000); }
