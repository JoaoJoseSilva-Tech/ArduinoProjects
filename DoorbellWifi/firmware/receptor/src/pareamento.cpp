#include "pareamento.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "campainha_config.h"
#include "mensagens.h"
#include "rede.h"
#include "toque_remoto.h"

namespace {

constexpr uint8_t TODOS[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};  // endereço de "quem estiver ouvindo"
constexpr uint32_t REENVIAR_MS = 400;

struct PedidoRecebido {
  uint8_t mac[6];
  uint8_t publica[TAM_CHAVE];
};

Pareamento estado = Pareamento::FECHADO;
const char *motivo = "";
uint32_t prazo = 0, ultimoEnvio = 0;

ChavePsa minhaPrivada;
uint8_t minhaPublica[TAM_CHAVE];
PedidoRecebido emissor;
uint8_t chaveConversa[TAM_CHAVE];
MsgDados dados;

// O rádio entrega as mensagens fora do loop(). Elas passam por esta fila, e o loop() cuida delas com calma.
QueueHandle_t fila = nullptr;

void aoReceber(const esp_now_recv_info_t *info, const uint8_t *bytes, int tamanho) {
  const MsgPedido *m = lerMensagem<MsgPedido>(bytes, tamanho, PEDIDO);
  if (!m) return;
  PedidoRecebido p;
  memcpy(p.mac, info->src_addr, 6);
  memcpy(p.publica, m->publicaEmissor, TAM_CHAVE);
  xQueueSend(fila, &p, 0);
}

void enviarOferta() {
  MsgOferta m;
  memcpy(m.marca, MARCA, sizeof(MARCA));
  m.tipo = OFERTA;
  memcpy(m.para, emissor.publica, sizeof(m.para));
  uint8_t canal = 0;
  wifi_second_chan_t segundo;
  esp_wifi_get_channel(&canal, &segundo);
  m.canal = canal;
  memcpy(m.publicaReceptor, minhaPublica, TAM_CHAVE);
  esp_now_send(TODOS, (const uint8_t *)&m, sizeof(m));
}

void enviarDados() {
  esp_now_send(TODOS, (const uint8_t *)&dados, sizeof(dados));
  ultimoEnvio = millis();
}

// Desliga o rádio direto e apaga as chaves da conversa.
void encerrar(Pareamento fim, const char *porque = "") {
  esp_now_deinit();
  psa_destroy_key(minhaPrivada);
  memset(chaveConversa, 0, TAM_CHAVE);
  if (fim != Pareamento::DEU_CERTO) parDesistir();
  estado = fim;
  motivo = porque;
  Serial.printf("[parear] fim: %s\n", fim == Pareamento::DEU_CERTO ? "deu certo" : fim == Pareamento::FALHOU ? porque : "cancelado");
}

void tratarPedido(const PedidoRecebido &p) {
  if (estado != Pareamento::PROCURANDO) {
    if (memcmp(p.mac, emissor.mac, 6) != 0) {
      encerrar(Pareamento::FALHOU, "Dois botões tentaram parear ao mesmo tempo. Tente de novo com um só.");
      return;
    }
    if (memcmp(p.publica, emissor.publica, TAM_CHAVE) == 0) {
      enviarOferta();  // ele não ouviu a primeira resposta
      return;
    }
    parDesistir();  // o mesmo emissor recomeçou: vale a tentativa nova, e a página pergunta de novo
  }
  emissor = p;
  enviarOferta();
  if (!cifraCombinar(minhaPrivada, emissor.publica, emissor.publica, minhaPublica, chaveConversa)) {
    encerrar(Pareamento::FALHOU, "Não consegui combinar a chave. Tente de novo.");
    return;
  }
  estado = Pareamento::ACHADO;
  Serial.println("[parear] emissor achado; esperando a confirmação na página");
}

}  // namespace

bool pareamentoAbrir() {
  if (pareamentoAberto()) return true;
  if (redeEstado() != EstadoRede::CONECTADO) return false;
  if (!fila) fila = xQueueCreate(6, sizeof(PedidoRecebido));
  xQueueReset(fila);
  if (!cifraCriarPar(minhaPrivada, minhaPublica)) return false;

  esp_now_peer_info_t todos = {};
  memcpy(todos.peer_addr, TODOS, 6);
  todos.channel = 0;  // o canal em que o Wi-Fi já está
  todos.ifidx = WIFI_IF_STA;
  if (esp_now_init() != ESP_OK || esp_now_register_recv_cb(aoReceber) != ESP_OK || esp_now_add_peer(&todos) != ESP_OK) {
    encerrar(Pareamento::FALHOU, "O rádio não ligou. Desligue e ligue a campainha.");
    return false;
  }
  estado = Pareamento::PROCURANDO;
  motivo = "";
  prazo = millis() + PAREAR_JANELA_MS;
  Serial.println("[parear] janela aberta por 2 minutos");
  return true;
}

void pareamentoConfirmar() {
  if (estado != Pareamento::ACHADO) return;
  DadosPar d = {};
  strlcpy(d.rede, redeNome().c_str(), sizeof(d.rede));
  strlcpy(d.senha, redeSenhaDaCasa().c_str(), sizeof(d.senha));
  const IPAddress ip = WiFi.localIP();
  for (int i = 0; i < 4; i++) d.ip[i] = ip[i];

  memcpy(dados.marca, MARCA, sizeof(MARCA));
  dados.tipo = DADOS;
  const bool ok = cifraSortear(d.chave, TAM_CHAVE) && cifraSortear(dados.nonce, TAM_NONCE) &&
                  cifraFechar(chaveConversa, dados.nonce, (const uint8_t *)&d, sizeof(d), dados.envelope);
  if (ok) parExperimentar(d.chave);
  memset(&d, 0, sizeof(d));
  if (!ok) {
    encerrar(Pareamento::FALHOU, "Não consegui preparar os dados. Tente de novo.");
    return;
  }
  estado = Pareamento::ENVIANDO;
  prazo = millis() + PAREAR_TESTE_MS + 10000;  // um pouco mais que o emissor, para não desistir antes dele
  enviarDados();
  Serial.println("[parear] dados enviados; esperando o toque de teste pelo Wi-Fi");
}

void pareamentoCancelar() {
  if (pareamentoAberto()) encerrar(Pareamento::FECHADO);
}

void pareamentoAtualizar() {
  if (!pareamentoAberto()) return;

  if (estado == Pareamento::ENVIANDO && parFuncionou()) {
    encerrar(Pareamento::DEU_CERTO);
    return;
  }
  if (redeEstado() != EstadoRede::CONECTADO) {
    encerrar(Pareamento::FALHOU, "A campainha saiu do Wi-Fi da casa.");
    return;
  }
  if ((int32_t)(millis() - prazo) >= 0) {
    encerrar(Pareamento::FALHOU, estado == Pareamento::PROCURANDO ? "Nenhum botão apareceu em 2 minutos."
             : estado == Pareamento::ACHADO                       ? "Faltou a confirmação."
                                                                  : "O botão recebeu os dados, mas não conseguiu tocar pelo Wi-Fi.");
    return;
  }
  PedidoRecebido p;
  while (pareamentoAberto() && xQueueReceive(fila, &p, 0) == pdTRUE) tratarPedido(p);
  if (estado == Pareamento::ENVIANDO && millis() - ultimoEnvio > REENVIAR_MS) enviarDados();
}

Pareamento pareamentoEstado() { return estado; }
bool pareamentoAberto() {
  return estado == Pareamento::PROCURANDO || estado == Pareamento::ACHADO || estado == Pareamento::ENVIANDO;
}
int pareamentoRestante() { return pareamentoAberto() ? max(0, (int)(prazo - millis()) / 1000) : 0; }
const char *pareamentoMotivo() { return motivo; }
