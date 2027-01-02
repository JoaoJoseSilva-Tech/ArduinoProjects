#include "toque_remoto.h"
#include <PicoMQTT.h>
#include <Preferences.h>
#include "campainha_config.h"
#include "diario.h"
#include "mensagens.h"

namespace {

Preferences flash;
PicoMQTT::Server broker(MQTT_PORTA_LOCAL);

uint8_t chaveAtual[TAM_CHAVE], chaveNova[TAM_CHAVE];
bool temAtual = false, temNova = false, novaFuncionou = false;
uint32_t ultimoSeq = 0;  // contador do último toque aceito

bool chegou = false;
int bateriaMv = 0;
uint32_t chegouEm = 0;
bool jaTocou = false;

bool responder = false;
uint32_t responderSeq = 0;

// No máximo um por minuto: quem insistir não enche o diário nem gasta a flash.
void anotarRecusado(bool repetido) {
  static uint32_t ultimo = 0;
  if (ultimo != 0 && millis() - ultimo < 60000) return;
  ultimo = millis();
  diarioAnotar(Evento::TOQUE_RECUSADO, 0, repetido);
}

void aoReceber(char *, char *mensagem) {
  Recebido r;
  if (!lerToque(mensagem, r)) return;

  if (temNova && toqueVerdadeiro(chaveNova, r)) {
    // O emissor recém-pareado conseguiu chegar aqui pelo Wi-Fi da casa: agora sim a chave nova vale.
    memcpy(chaveAtual, chaveNova, TAM_CHAVE);
    flash.putBytes("chave", chaveAtual, TAM_CHAVE);
    temAtual = true;
    temNova = false;
    novaFuncionou = true;
    diarioAnotar(Evento::PAREOU);
    ultimoSeq = 0;
  } else if (!temAtual || !toqueVerdadeiro(chaveAtual, r)) {
    Serial.println("[toque] recusado: não é do emissor pareado");
    anotarRecusado(false);
    return;
  }

  if (r.seq < ultimoSeq) {
    Serial.println("[toque] recusado: repetido");
    anotarRecusado(true);
    return;
  }
  responder = true;
  responderSeq = r.seq;
  if (r.seq == ultimoSeq) return;  // o emissor não ouviu a confirmação e insistiu: confirma, mas não toca de novo

  ultimoSeq = r.seq;
  flash.putUInt("seq", ultimoSeq);
  bateriaMv = r.bateriaMv;
  chegouEm = millis();
  jaTocou = true;
  chegou = true;
  diarioAnotar(Evento::TOQUE, r.seq, r.bateriaMv);
  Serial.printf("[toque] recebido: número %lu, bateria %d mV\n", (unsigned long)r.seq, r.bateriaMv);
}

}  // namespace

void toqueRemotoIniciar() {
  flash.begin("par", false);
  temAtual = flash.getBytes("chave", chaveAtual, TAM_CHAVE) == TAM_CHAVE;
  ultimoSeq = flash.getUInt("seq", 0);
  broker.subscribe(TOPICO_TOQUE, aoReceber);
  broker.begin();
  Serial.printf("[toque] broker ligado; emissor %s\n", temAtual ? "pareado" : "ainda não pareado");
}

void toqueRemotoAtualizar() {
  broker.loop();
  if (!responder) return;
  responder = false;
  char texto[TAM_TEXTO];
  if (escreverEntregue(chaveAtual, responderSeq, texto)) broker.publish(TOPICO_ENTREGUE, (const char *)texto);
}

bool toqueRemotoChegou() {
  const bool sim = chegou;
  chegou = false;
  return sim;
}

bool emissorPareado() { return temAtual; }
int emissorBateriaMv() { return bateriaMv; }
long emissorSegundos() { return jaTocou ? (long)((millis() - chegouEm) / 1000) : -1; }

void parExperimentar(const uint8_t *chave) {
  memcpy(chaveNova, chave, TAM_CHAVE);
  temNova = true;
  novaFuncionou = false;
}

void parDesistir() {
  temNova = false;
  memset(chaveNova, 0, TAM_CHAVE);
}

bool parFuncionou() { return novaFuncionou; }
