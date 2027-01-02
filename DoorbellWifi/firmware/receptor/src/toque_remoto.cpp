#include "toque_remoto.h"
#include <NetworkUdp.h>
#include <PicoMQTT.h>
#include <Preferences.h>
#include <WiFi.h>
#include "campainha_config.h"
#include "diario.h"
#include "mensagens.h"

namespace {

Preferences flash;
PicoMQTT::Server broker(MQTT_PORTA_LOCAL);
NetworkUDP reserva;      // o mesmo toque em pacotes avulsos, quando o emissor não consegue falar com o broker
uint32_t reservas = 0;   // quantos toques só chegaram por ela; fica na flash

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

// Confere o toque, venha de onde vier, e marca a confirmação a mandar.
void conferir(const char *mensagem, bool pelaReserva) {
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
  diarioAnotar(pelaReserva ? Evento::TOQUE_RESERVA : Evento::TOQUE, r.seq, r.bateriaMv);
  if (pelaReserva) flash.putUInt("reservas", ++reservas);
  Serial.printf("[toque] recebido%s: número %lu, bateria %d mV\n", pelaReserva ? " pelo CAMINHO RESERVA" : "", (unsigned long)r.seq,
                r.bateriaMv);
}

[[maybe_unused]] void aoReceber(char *, char *mensagem) { conferir(mensagem, false); }

void mandarReserva(IPAddress destino, uint16_t porta, const char *texto) {
  if (!reserva.beginPacket(destino, porta)) return;
  reserva.print(texto);
  reserva.endPacket();
}

void lerReserva() {
  if (reserva.parsePacket() <= 0) return;
  char mensagem[TAM_TEXTO + 1];
  const IPAddress quem = reserva.remoteIP();
  const uint16_t porta = reserva.remotePort();
  const int tamanho = reserva.read(mensagem, sizeof(mensagem) - 1);
  reserva.clear();
  if (tamanho <= 0) return;
  mensagem[tamanho] = '\0';
  conferir(mensagem, true);
  if (!responder) return;  // não é um toque do nosso emissor: fica sem resposta
  responder = false;
  char texto[TAM_TEXTO];
  if (!escreverEntregue(chaveAtual, responderSeq, texto)) return;
  mandarReserva(quem, porta, texto);
  mandarReserva(WiFi.broadcastIP(), porta, texto);
}

}  // namespace

void toqueRemotoIniciar() {
  flash.begin("par", false);
  temAtual = flash.getBytes("chave", chaveAtual, TAM_CHAVE) == TAM_CHAVE;
  ultimoSeq = flash.getUInt("seq", 0);
  reservas = flash.getUInt("reservas", 0);
  if (!reserva.begin(PORTA_RESERVA)) Serial.println("[toque] ERRO ao abrir o caminho reserva");
#ifdef SIMULAR_FALHA
  Serial.println("[toque] TESTE: broker desligado de propósito; o toque só chega pela reserva");
#else
  broker.subscribe(TOPICO_TOQUE, aoReceber);
  broker.begin();
#endif
  Serial.printf("[toque] pronto; emissor %s\n", temAtual ? "pareado" : "ainda não pareado");
}

void toqueRemotoAtualizar() {
#ifndef SIMULAR_FALHA
  broker.loop();
  if (responder) {
    responder = false;
    char texto[TAM_TEXTO];
    if (escreverEntregue(chaveAtual, responderSeq, texto)) broker.publish(TOPICO_ENTREGUE, (const char *)texto);
  }
#endif
  lerReserva();
}

bool toqueRemotoChegou() {
  const bool sim = chegou;
  chegou = false;
  return sim;
}

bool emissorPareado() { return temAtual; }
uint32_t toquesPelaReserva() { return reservas; }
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
