#include "entrega.h"
#include <ESPmDNS.h>
#include <NetworkUdp.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "campainha_config.h"
#include "placa_emissor.h"

namespace {

constexpr uint32_t ATALHO_MS = 2000;           // sem DHCP, conecta em uns 0,3 s; passou disso, procura a rede do zero
constexpr uint32_t ATALHO_RECEPTOR_MS = 5000;  // conectou pelo atalho, mas o receptor não responde: pede endereço novo
constexpr uint32_t NOVA_TENTATIVA_MS = 9000;   // só o DHCP leva de 3 a 5 s
constexpr uint32_t ESPERAR_RESPOSTA_MS = 1200;
constexpr uint32_t ABRIR_CONEXAO_MS = 500;     // o normal é uns 20 ms; se um pacote se perder, é mais rápido começar outra
constexpr uint32_t ESPERAR_RESERVA_MS = 300;   // tempo de cada rodada pelo caminho reserva
constexpr uint32_t REPETIR_RESERVA_MS = 100;
constexpr int TENTATIVAS_ANTES_DO_NOME = 3;    // procurar o receptor pelo nome leva até 1 s: só se o IP falhar várias vezes

NetworkClient conexao;
PubSubClient mqtt(conexao);
const DadosPar *parAtual = nullptr;
uint32_t seqAtual = 0;
bool confirmado = false;
bool enderecoNovo = false;        // esta conexão pediu o endereço ao roteador (não veio do atalho)
volatile bool temIpNovo = false;  // o Wi-Fi avisa por fora do programa principal
volatile uint8_t motivoWifi = 0;

DetalhesEntrega detalhes = {};

uint32_t inicio = 0, limite = 0;
uint32_t gasto() { return millis() - inicio; }
bool acabouTempo() { return gasto() >= limite; }

void anotarBateria() {
  const int mv = lerBateriaMv();
  if (detalhes.bateriaMinMv == 0 || mv < detalhes.bateriaMinMv) detalhes.bateriaMinMv = mv;
}

void anotarSinal() {
  detalhes.canal = WiFi.channel();
  detalhes.sinal = WiFi.RSSI();
}

// O receptor respondeu. Só vale se a resposta for exatamente a que ele, com a chave do par, escreveria.
void aoReceber(char *, uint8_t *dados, unsigned int tamanho) {
  char esperado[TAM_TEXTO];
  if (!escreverEntregue(parAtual->chave, seqAtual, esperado)) return;
  if (tamanho == strlen(esperado) && memcmp(dados, esperado, tamanho) == 0) confirmado = true;
}

bool esperarWifi(uint32_t tempo) {
  const uint32_t desde = millis();
  uint32_t medidaEm = 0;
  while (millis() - desde < tempo && !acabouTempo()) {
    if (WiFi.status() == WL_CONNECTED) return true;
    if (millis() - medidaEm >= 50) {
      medidaEm = millis();
      anotarBateria();
    }
    delay(5);
  }
  return WiFi.status() == WL_CONNECTED;
}

IPAddress lerIp(const uint8_t b[4]) { return IPAddress(b[0], b[1], b[2], b[3]); }
void guardarIp(uint8_t b[4], IPAddress ip) {
  for (int i = 0; i < 4; i++) b[i] = ip[i];
}

// Volta a pedir endereço ao roteador.
void usarDhcp() { WiFi.config(IPAddress(), IPAddress(), IPAddress()); }

void anotarConexao(Atalho &atalho) {
  atalho.canal = WiFi.channel();
  memcpy(atalho.bssid, WiFi.BSSID(), sizeof(atalho.bssid));
  guardarIp(atalho.ip, WiFi.localIP());
  guardarIp(atalho.roteador, WiFi.gatewayIP());
  guardarIp(atalho.mascara, WiFi.subnetMask());
}

void ligarRadio() {
  WiFi.persistent(false);        // quem guarda a rede somos nós
  WiFi.setAutoReconnect(false);  // as tentativas são controladas aqui
  WiFi.setHostname("campainha-portao");
  WiFi.mode(WIFI_STA);
  esp_wifi_set_country_code("BR", true);  // libera os canais 12 e 13
  esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW20);  // no padrão (40 MHz) a rede responde devagar; ver rede.cpp do receptor
  WiFi.setSleep(false);          // resposta mais rápida; fica ligado só por poucos segundos
}

bool conectarPeloAtalho(const DadosPar &par, const Atalho &atalho) {
  if (atalho.canal == 0 || atalho.ip[0] == 0) return false;
  WiFi.config(lerIp(atalho.ip), lerIp(atalho.roteador), lerIp(atalho.mascara));
  WiFi.begin(par.rede, par.senha, atalho.canal, atalho.bssid);
  const uint32_t desde = millis();
  detalhes.atalhoOk = esperarWifi(ATALHO_MS);
  detalhes.atalhoMs = millis() - desde;
  if (detalhes.atalhoOk) anotarSinal();
  return detalhes.atalhoOk;
}

bool conectarDoZero(const DadosPar &par) {
  usarDhcp();
  enderecoNovo = true;
  const uint32_t comeco = millis();
  while (!acabouTempo()) {
    detalhes.zeroVezes++;
    WiFi.disconnect();
    const uint32_t desde = millis();
    do delay(50); while (WiFi.status() == WL_CONNECTED && millis() - desde < 1000);  // espera soltar de verdade
    WiFi.begin(par.rede, par.senha);
    const bool entrou = esperarWifi(NOVA_TENTATIVA_MS);
    detalhes.zeroMs = millis() - comeco;
    if (!entrou) continue;
    detalhes.zeroOk = true;
    anotarSinal();
    return true;
  }
  return false;
}

bool falarCom(IPAddress ip) {
  mqtt.disconnect();
  conexao.stop();
  anotarBateria();
  if (detalhes.conexoes < 255) detalhes.conexoes++;
  if (!conexao.connect(ip, MQTT_PORTA_LOCAL, ABRIR_CONEXAO_MS)) {
    Serial.printf("[entrega] %lu ms: o receptor não atendeu\n", (unsigned long)gasto());
    return false;
  }
  if (detalhes.abertas < 255) detalhes.abertas++;
  mqtt.setServer(ip, MQTT_PORTA_LOCAL);
  mqtt.setSocketTimeout(3);
  mqtt.setCallback(aoReceber);
  if (mqtt.connect("emissor-portao") && mqtt.subscribe(TOPICO_ENTREGUE)) return true;
  Serial.printf("[entrega] %lu ms: atendeu, mas o broker não respondeu\n", (unsigned long)gasto());
  return false;
}

// Manda o toque e espera a confirmação. O mesmo número pode ir de novo: o receptor não toca duas vezes.
bool mandarToque(const char *mensagem) {
  if (!mqtt.publish(TOPICO_TOQUE, mensagem)) return false;
  if (detalhes.enviados < 255) detalhes.enviados++;
  const uint32_t desde = millis();
  while (!confirmado && millis() - desde < ESPERAR_RESPOSTA_MS && mqtt.loop()) delay(2);
  if (!confirmado) Serial.printf("[entrega] %lu ms: toque enviado, sem confirmação\n", (unsigned long)gasto());
  return confirmado;
}

// Caminho reserva: a mesma mensagem assinada em pacotes avulsos (UDP), que não dependem de abrir uma conexão.
// Vai para o endereço do receptor e também para todos da rede: se um dos jeitos não passar, o outro pode passar.
bool tentarReserva(IPAddress &ip, const char *mensagem) {
  NetworkUDP udp;
  if (!udp.begin(PORTA_RESERVA)) return false;
  const uint32_t desde = millis();
  uint32_t enviadoEm = desde - REPETIR_RESERVA_MS;
  while (!confirmado && millis() - desde < ESPERAR_RESERVA_MS) {
    if (millis() - enviadoEm >= REPETIR_RESERVA_MS) {
      enviadoEm = millis();
      for (const IPAddress &destino : {ip, WiFi.broadcastIP()}) {
        if (!udp.beginPacket(destino, PORTA_RESERVA)) continue;
        udp.print(mensagem);
        udp.endPacket();
      }
    }
    if (udp.parsePacket() > 0) {
      uint8_t resposta[TAM_TEXTO];
      const IPAddress quem = udp.remoteIP();
      const int tamanho = udp.read(resposta, sizeof(resposta));
      udp.clear();
      if (tamanho > 0) aoReceber(nullptr, resposta, tamanho);
      if (confirmado) ip = quem;  // o receptor pode ter mudado de endereço
    }
    delay(2);
  }
  udp.stop();
  if (confirmado) Serial.printf("[entrega] %lu ms: passou pelo caminho reserva\n", (unsigned long)gasto());
  return confirmado;
}

// Insiste com o receptor até ele confirmar ou o tempo acabar. Se confirmar, guarda o endereço dele.
bool falarAteConfirmar(DadosPar &par, const char *mensagem, uint32_t tempo) {
  const uint32_t desde = millis(), tempoWifi = gasto();
  IPAddress ip = lerIp(par.ip);
  for (int tentativa = 1; millis() - desde < tempo && !acabouTempo(); tentativa++) {
    bool reserva = false;
    if ((falarCom(ip) && mandarToque(mensagem)) || (reserva = tentarReserva(ip, mensagem))) {
      detalhes.pelaReserva = reserva;
      detalhes.ipMudou = lerIp(par.ip) != ip;
      guardarIp(par.ip, ip);
      Serial.printf("[entrega] entregue: Wi-Fi em %lu ms, total %lu ms\n", (unsigned long)tempoWifi, (unsigned long)gasto());
      return true;
    }
    delay(100);  // se o receptor estiver ligando, dá tempo de ele ficar pronto
    if (tentativa % TENTATIVAS_ANTES_DO_NOME != 0) continue;
    // O roteador pode ter dado outro endereço ao receptor: pergunta pelo nome.
    if (MDNS.begin("campainha-portao")) {
      const IPAddress achado = MDNS.queryHost(NOME_NA_REDE, 1000);
      if (achado != IPAddress()) {
        ip = achado;
        detalhes.nomesAchados++;
      }
      MDNS.end();
    }
  }
  return false;
}

}  // namespace

bool entregarToque(DadosPar &par, Atalho &atalho, uint32_t seq, int bateriaMv, uint32_t limiteMs) {
  inicio = millis();
  limite = limiteMs;
  parAtual = &par;
  seqAtual = seq;
  confirmado = false;
  enderecoNovo = false;
  detalhes = {};

  char mensagem[TAM_TEXTO];
  if (!escreverToque(par.chave, seq, bateriaMv, mensagem)) return false;
  mqtt.setBufferSize(384);
  static bool avisado = false;
  if (!avisado) {
    WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t) { temIpNovo = true; }, ARDUINO_EVENT_WIFI_STA_GOT_IP);
    WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) {
      const uint8_t motivo = info.wifi_sta_disconnected.reason;
      if (motivo != WIFI_REASON_ASSOC_LEAVE) motivoWifi = motivo;  // ASSOC_LEAVE: fomos nós que saímos
    }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  }
  avisado = true;
  motivoWifi = 0;

  // 1) Pelo atalho; 2) se a rede ou o receptor não responderem, do zero.
  ligarRadio();
  if (conectarPeloAtalho(par, atalho)) falarAteConfirmar(par, mensagem, ATALHO_RECEPTOR_MS);
  if (!confirmado) {
    if (atalho.ip[0] != 0) Serial.println("[entrega] atalho não serviu; procurando a rede");
    if (!conectarDoZero(par))                              Serial.println("[entrega] não entrei no Wi-Fi da casa");
    else if (!falarAteConfirmar(par, mensagem, limite))    Serial.println("[entrega] entrei no Wi-Fi, mas o receptor não respondeu");
  }
  if (confirmado) anotarConexao(atalho);
  detalhes.totalMs = gasto();
  detalhes.motivoWifi = motivoWifi;
  mqtt.disconnect();
  conexao.stop();
  if (!confirmado) WiFi.disconnect(true);  // desliga o rádio; se entregou, quem desliga é renovarEndereco() ou desligarRadio()
  return confirmado;
}

const DetalhesEntrega &detalhesDaEntrega() { return detalhes; }

void desligarRadio() { WiFi.disconnect(true); }

bool renovarEndereco(Atalho &atalho) {
  const uint32_t desde = millis();
  bool renovou = enderecoNovo;  // esta conexão já pediu o endereço ao roteador
  if (!enderecoNovo && !botaoApertado()) {
    temIpNovo = false;
    usarDhcp();
    while (!temIpNovo && millis() - desde < NOVA_TENTATIVA_MS && !botaoApertado()) delay(10);
    if (temIpNovo) {
      renovou = true;
      anotarConexao(atalho);
      Serial.printf("[entrega] endereço renovado em %lu ms\n", (unsigned long)(millis() - desde));
    }
  }
  desligarRadio();
  return renovou;
}
