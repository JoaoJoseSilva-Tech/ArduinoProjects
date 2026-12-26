#include "entrega.h"
#include <ESPmDNS.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "campainha_config.h"

namespace {

constexpr uint32_t ATALHO_MS = 2500;       // se o atalho não servir nesse tempo, procura a rede do zero
constexpr uint32_t NOVA_TENTATIVA_MS = 6000;
constexpr uint32_t ESPERAR_RESPOSTA_MS = 1200;

NetworkClient conexao;
PubSubClient mqtt(conexao);
const DadosPar *parAtual = nullptr;
uint32_t seqAtual = 0;
bool confirmado = false;

uint32_t inicio = 0, limite = 0;
uint32_t gasto() { return millis() - inicio; }
bool acabouTempo() { return gasto() >= limite; }

// O receptor respondeu. Só vale se a resposta for exatamente a que ele, com a chave do par, escreveria.
void aoReceber(char *, uint8_t *dados, unsigned int tamanho) {
  char esperado[TAM_TEXTO];
  if (!escreverEntregue(parAtual->chave, seqAtual, esperado)) return;
  if (tamanho == strlen(esperado) && memcmp(dados, esperado, tamanho) == 0) confirmado = true;
}

bool esperarWifi(uint32_t tempo) {
  const uint32_t desde = millis();
  while (millis() - desde < tempo && !acabouTempo()) {
    if (WiFi.status() == WL_CONNECTED) return true;
    delay(5);
  }
  return WiFi.status() == WL_CONNECTED;
}

bool conectarWifi(const DadosPar &par, Atalho &atalho) {
  WiFi.persistent(false);        // quem guarda a rede somos nós
  WiFi.setAutoReconnect(false);  // as tentativas são controladas aqui
  WiFi.setHostname("campainha-portao");
  WiFi.mode(WIFI_STA);
  esp_wifi_set_country_code("BR", true);  // libera os canais 12 e 13
  WiFi.setSleep(false);          // resposta mais rápida; fica ligado só por poucos segundos

  if (atalho.canal != 0) {
    WiFi.begin(par.rede, par.senha, atalho.canal, atalho.bssid);
    if (esperarWifi(ATALHO_MS)) return true;
    Serial.println("[entrega] atalho não serviu; procurando a rede");
  }
  while (!acabouTempo()) {
    WiFi.disconnect();
    delay(50);
    WiFi.begin(par.rede, par.senha);
    if (esperarWifi(NOVA_TENTATIVA_MS)) return true;
  }
  return false;
}

bool falarCom(IPAddress ip) {
  mqtt.disconnect();
  conexao.stop();
  if (!conexao.connect(ip, MQTT_PORTA_LOCAL, 1500)) return false;
  mqtt.setServer(ip, MQTT_PORTA_LOCAL);
  mqtt.setSocketTimeout(3);
  mqtt.setCallback(aoReceber);
  return mqtt.connect("emissor-portao") && mqtt.subscribe(TOPICO_ENTREGUE);
}

// Manda o toque e espera a confirmação. O mesmo número pode ir de novo: o receptor não toca duas vezes.
bool mandarToque(const char *mensagem) {
  if (!mqtt.publish(TOPICO_TOQUE, mensagem)) return false;
  const uint32_t desde = millis();
  while (!confirmado && millis() - desde < ESPERAR_RESPOSTA_MS && mqtt.loop()) delay(2);
  return confirmado;
}

}  // namespace

bool entregarToque(DadosPar &par, Atalho &atalho, uint32_t seq, int bateriaMv, uint32_t limiteMs) {
  inicio = millis();
  limite = limiteMs;
  parAtual = &par;
  seqAtual = seq;
  confirmado = false;

  char mensagem[TAM_TEXTO];
  if (!escreverToque(par.chave, seq, bateriaMv, mensagem)) return false;
  mqtt.setBufferSize(384);

  if (conectarWifi(par, atalho)) {
    const uint32_t tempoWifi = gasto();
    atalho.canal = WiFi.channel();
    memcpy(atalho.bssid, WiFi.BSSID(), sizeof(atalho.bssid));

    IPAddress ip(par.ip[0], par.ip[1], par.ip[2], par.ip[3]);
    while (!confirmado && !acabouTempo()) {
      if (falarCom(ip) && mandarToque(mensagem)) break;
      // O roteador pode ter dado outro endereço ao receptor: pergunta pelo nome.
      if (MDNS.begin("campainha-portao")) {
        const IPAddress achado = MDNS.queryHost(NOME_NA_REDE, 1000);
        if (achado != IPAddress()) ip = achado;
        MDNS.end();
      }
      delay(100);
    }
    if (confirmado) {
      for (int i = 0; i < 4; i++) par.ip[i] = ip[i];
      Serial.printf("[entrega] entregue: Wi-Fi em %lu ms, total %lu ms\n", (unsigned long)tempoWifi, (unsigned long)gasto());
    } else {
      Serial.println("[entrega] entrei no Wi-Fi, mas o receptor não respondeu");
    }
  } else {
    Serial.println("[entrega] não entrei no Wi-Fi da casa");
  }
  mqtt.disconnect();
  conexao.stop();
  WiFi.disconnect(true);  // desliga o rádio
  return confirmado;
}
