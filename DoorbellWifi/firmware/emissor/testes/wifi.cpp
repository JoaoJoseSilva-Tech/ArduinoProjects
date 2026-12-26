// Emissor — teste do tempo de entrar no Wi-Fi da casa. Não toca a campainha.
// Usa os dados do pareamento já guardados na placa. Compara a potência máxima do rádio com uma mais baixa
// (algumas C3 SuperMini conectam mal na máxima, por causa da antena), com e sem o atalho (canal e roteador guardados).
// Gravar com: pio run -d firmware/emissor -e teste_wifi -t upload

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "campainha_config.h"
#include "entrega.h"
#include "placa_emissor.h"

constexpr int RODADAS = 6;
constexpr uint32_t LIMITE_MS = 10000;

DadosPar par;
Atalho atalho = {};
volatile uint32_t inicio = 0, associou = 0, ganhouIp = 0;
volatile int quedas = 0, motivo = 0;

void aoMudar(WiFiEvent_t evento, WiFiEventInfo_t info) {
  if (evento == ARDUINO_EVENT_WIFI_STA_CONNECTED) associou = millis() - inicio;
  if (evento == ARDUINO_EVENT_WIFI_STA_GOT_IP) ganhouIp = millis() - inicio;
  if (evento == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    quedas = quedas + 1;
    motivo = info.wifi_sta_disconnected.reason;
  }
}

void medir(bool potenciaBaixa, bool comAtalho) {
  WiFi.mode(WIFI_STA);
  esp_wifi_set_country_code("BR", true);
  WiFi.setSleep(false);
  WiFi.setTxPower(potenciaBaixa ? WIFI_POWER_8_5dBm : WIFI_POWER_19_5dBm);
  associou = 0;
  ganhouIp = 0;
  quedas = 0;
  motivo = 0;
  inicio = millis();
  if (comAtalho) WiFi.begin(par.rede, par.senha, atalho.canal, atalho.bssid);
  else           WiFi.begin(par.rede, par.senha);
  uint32_t ultimaTentativa = millis();
  int quedasVistas = 0;
  while (!ganhouIp && millis() - inicio < LIMITE_MS) {
    // Caiu: tenta de novo logo, em vez de esperar o tempo acabar
    if (quedas != quedasVistas && millis() - ultimaTentativa > 300) {
      quedasVistas = quedas;
      ultimaTentativa = millis();
      esp_wifi_connect();
    }
    delay(2);
  }
  uint32_t tcp = 0;
  bool falou = false;
  if (ganhouIp) {
    NetworkClient cliente;
    const uint32_t desde = millis();
    falou = cliente.connect(IPAddress(par.ip[0], par.ip[1], par.ip[2], par.ip[3]), MQTT_PORTA_LOCAL, 3000);
    tcp = millis() - desde;
    cliente.stop();
  }
  Serial.printf("[wifi] potência %-5s atalho %s | associou %5lu ms | IP %5lu ms | quedas %d (motivo %d) | sinal %d dBm | receptor %s %lu ms\n",
                potenciaBaixa ? "baixa" : "máx.", comAtalho ? "sim" : "não", (unsigned long)associou, (unsigned long)ganhouIp, quedas,
                motivo, ganhouIp ? (int)WiFi.RSSI() : 0, falou ? "ok" : "FALHOU", (unsigned long)tcp);
  WiFi.disconnect(true);
  delay(700);
}

void setup() {
  iniciarPlaca();
  Serial.begin(115200);
  delay(3000);
  Preferences flash;
  flash.begin("par", true);
  const bool pareado = flash.getBytes("dados", &par, sizeof(par)) == sizeof(par);
  flash.getBytes("atalho", &atalho, sizeof(atalho));
  flash.end();
  if (!pareado || atalho.canal == 0) {
    Serial.println("[wifi] pareie a placa antes, com o programa principal");
    return;
  }
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.onEvent(aoMudar);
  Serial.printf("[wifi] começou, canal guardado %u\n", atalho.canal);
  // Intercala as opções, para uma mudança na rede no meio do teste pesar igual em todas.
  for (int i = 0; i < RODADAS; i++) {
    medir(false, true);
    medir(true, true);
    medir(false, false);
    medir(true, false);
  }
  Serial.println("[wifi] fim");
}

void loop() { delay(1000); }
