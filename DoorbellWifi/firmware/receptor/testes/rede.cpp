// Receptor — teste da rede: por que a placa responde devagar?
// Fica 30 s em cada fase, mudando o modo do rádio. Enquanto isso, o PC faz ping na placa, e a placa mede o
// roteador. Na 1ª rodada (26/12/2026) ela já era lenta só com o Wi-Fi ligado: não é o anel, o broker nem o som.
// Usa o Wi-Fi já salvo pela página. Não toca som.
// Gravar com: pio run -d firmware/receptor -e teste_rede -t upload

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <PicoMQTT.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "som.h"

constexpr uint32_t FASE_MS = 30000;

Adafruit_NeoPixel anel(LEDS_ANEL, PINO_ANEL, NEO_GRB + NEO_KHZ800);
PicoMQTT::Server broker(1883);

// Com o som desligado, os três fios do amplificador ficariam soltos e ele viraria interferência em ruído.
// Presos em LOW, sem relógio, o MAX98357A fica quieto.
void calarAmplificador() {
  for (const int pino : {PINO_I2S_BCLK, PINO_I2S_LRC, PINO_I2S_DIN}) {
    pinMode(pino, OUTPUT);
    digitalWrite(pino, LOW);
  }
}

// Tempo de ida e volta entre a placa e o roteador, sem passar pelo PC. Recusa também conta: é uma resposta.
uint32_t tempoAteRoteador() {
  NetworkClient cliente;
  const uint32_t desde = micros();
  cliente.connect(WiFi.gatewayIP(), 80, 2000);
  const uint32_t tempo = (micros() - desde) / 1000;
  cliente.stop();
  return tempo;
}

// Fica 30 s fazendo só o que a fase pede e, a cada segundo, mede o tempo até o roteador.
void fase(const char *nome, bool comAnel, bool comBroker) {
  static int numero = 0;
  Serial.printf("[teste] fase %d: %s | sinal %d dBm\n", ++numero, nome, (int)WiFi.RSSI());
  const uint32_t desde = millis();
  uint32_t ultimoAnel = 0, ultimaMedida = 0;
  String tempos;
  while (millis() - desde < FASE_MS) {
    if (comAnel && millis() - ultimoAnel >= 40) {
      ultimoAnel = millis();
      anel.show();
    }
    if (comBroker) broker.loop();
    if (millis() - ultimaMedida >= 1000) {
      ultimaMedida = millis();
      tempos += String(tempoAteRoteador()) + " ";
    }
    delay(2);
  }
  Serial.printf("[teste] ms da placa ao roteador: %s\n", tempos.c_str());
}

void conectar(const String &nome, const String &senha) {
  WiFi.begin(nome.c_str(), senha.c_str());
  while (WiFi.status() != WL_CONNECTED) delay(100);
  WiFi.setSleep(false);
  uint8_t protocolos = 0;
  esp_wifi_get_protocol(WIFI_IF_STA, &protocolos);
  Serial.printf("[teste] conectado, endereço %s, canal %d, protocolos 0x%02x\n", WiFi.localIP().toString().c_str(), (int)WiFi.channel(), protocolos);
}

// Troca o modo do rádio e conecta de novo.
void modo(const char *descricao, uint8_t protocolos, wifi_bandwidth_t largura, const String &nome, const String &senha) {
  WiFi.disconnect();
  delay(1000);
  const esp_err_t p = esp_wifi_set_protocol(WIFI_IF_STA, protocolos), l = esp_wifi_set_bandwidth(WIFI_IF_STA, largura);
  Serial.printf("[teste] modo %s: %s / %s\n", descricao, esp_err_to_name(p), esp_err_to_name(l));
  conectar(nome, senha);
}

void setup() {
  calarAmplificador();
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
  conectar(nome, senha);

  fase("normal (b/g/n)", false, false);
  modo("só b/g", WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G, WIFI_BW_HT20, nome, senha);
  fase("só b/g", false, false);
  modo("b/g/n em 20 MHz", WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N, WIFI_BW_HT20, nome, senha);
  fase("b/g/n em 20 MHz", false, false);
  WiFi.setTxPower(WIFI_POWER_5dBm);
  fase("b/g/n em 20 MHz, potência bem baixa", false, false);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);
  modo("só b/g", WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G, WIFI_BW_HT20, nome, senha);
  broker.begin();
  iniciarSom();
  fase("só b/g com anel, broker e som em silêncio", true, true);
  Serial.println("[teste] fim");
}

void loop() { delay(1000); }
