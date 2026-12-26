#include "pareamento.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "campainha_config.h"
#include "placa_emissor.h"

namespace {

constexpr uint8_t TODOS[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};  // endereço de "quem estiver ouvindo"
constexpr uint32_t OUVIR_CANAL_MS = 80;  // depois de cada pedido; são 2 pedidos por canal

struct Pacote {
  int tamanho;
  uint8_t bytes[250];
};
QueueHandle_t fila = nullptr;  // o rádio entrega fora do programa principal; a fila faz a ponte

void aoReceber(const esp_now_recv_info_t *, const uint8_t *bytes, int tamanho) {
  if (tamanho > (int)sizeof(Pacote::bytes) || tamanho < 5 || memcmp(bytes, MARCA, sizeof(MARCA)) != 0) return;
  Pacote p;
  p.tamanho = tamanho;
  memcpy(p.bytes, bytes, tamanho);
  xQueueSend(fila, &p, 0);
}

// Passa pelos canais 1 a 13 pedindo resposta, até um receptor com a janela aberta responder.
bool procurarReceptor(const MsgPedido &pedido, uint8_t publicaReceptor[TAM_CHAVE]) {
  Pacote p;
  const uint32_t desde = millis();
  while (millis() - desde < PAREAR_PROCURA_MS) {
    for (uint8_t canal = 1; canal <= 13; canal++) {
      if (esp_wifi_set_channel(canal, WIFI_SECOND_CHAN_NONE) != ESP_OK) continue;
      for (int vez = 0; vez < 2; vez++) {
        esp_now_send(TODOS, (const uint8_t *)&pedido, sizeof(pedido));
        const uint32_t ouvindo = millis();
        while (millis() - ouvindo < OUVIR_CANAL_MS) {
          if (xQueueReceive(fila, &p, pdMS_TO_TICKS(10)) != pdTRUE) continue;
          const MsgOferta *m = lerMensagem<MsgOferta>(p.bytes, p.tamanho, OFERTA);
          if (!m || memcmp(m->para, pedido.publicaEmissor, sizeof(m->para)) != 0) continue;
          memcpy(publicaReceptor, m->publicaReceptor, TAM_CHAVE);
          esp_wifi_set_channel(m->canal, WIFI_SECOND_CHAN_NONE);
          Serial.printf("[parear] receptor achado no canal %u\n", m->canal);
          return true;
        }
      }
    }
  }
  return false;
}

// Espera alguém confirmar na página. Só o receptor que combinou a chave consegue fechar este envelope.
bool esperarDados(const uint8_t chave[TAM_CHAVE], DadosPar &par) {
  Pacote p;
  const uint32_t desde = millis();
  while (millis() - desde < PAREAR_JANELA_MS) {
    digitalWrite(PINO_LED, (millis() / 120) % 2);
    if (xQueueReceive(fila, &p, pdMS_TO_TICKS(20)) != pdTRUE) continue;
    const MsgDados *m = lerMensagem<MsgDados>(p.bytes, p.tamanho, DADOS);
    if (m && cifraAbrir(chave, m->nonce, m->envelope, (uint8_t *)&par, sizeof(par))) {
      par.rede[sizeof(par.rede) - 1] = par.senha[sizeof(par.senha) - 1] = '\0';
      return true;
    }
  }
  return false;
}

}  // namespace

ResultadoPar receberPareamento(DadosPar &par) {
  digitalWrite(PINO_LED, HIGH);
  if (!fila) fila = xQueueCreate(6, sizeof(Pacote));
  xQueueReset(fila);

  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  esp_wifi_set_country_code("BR", true);  // libera os canais 12 e 13

  ChavePsa privada;
  MsgPedido pedido;
  memcpy(pedido.marca, MARCA, sizeof(MARCA));
  pedido.tipo = PEDIDO;
  esp_now_peer_info_t todos = {};
  memcpy(todos.peer_addr, TODOS, 6);
  todos.channel = 0;  // o canal em que o rádio estiver
  todos.ifidx = WIFI_IF_STA;

  ResultadoPar resultado = ResultadoPar::ERRO;
  const bool temPar = cifraCriarPar(privada, pedido.publicaEmissor);
  if (temPar && esp_now_init() == ESP_OK && esp_now_register_recv_cb(aoReceber) == ESP_OK && esp_now_add_peer(&todos) == ESP_OK) {
    uint8_t publicaReceptor[TAM_CHAVE], chave[TAM_CHAVE];
    if (!procurarReceptor(pedido, publicaReceptor)) {
      resultado = ResultadoPar::NINGUEM;
    } else if (cifraCombinar(privada, publicaReceptor, pedido.publicaEmissor, publicaReceptor, chave)) {
      resultado = esperarDados(chave, par) ? ResultadoPar::RECEBIDO : ResultadoPar::SEM_DADOS;
      memset(chave, 0, sizeof(chave));
    }
  }
  if (temPar) psa_destroy_key(privada);
  esp_now_deinit();
  WiFi.mode(WIFI_OFF);
  digitalWrite(PINO_LED, LOW);
  return resultado;
}
