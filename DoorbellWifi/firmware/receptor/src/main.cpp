// Receptor (casa) — firmware principal, em construção.
// Já faz: página de configuração (Wi-Fi, escolha do toque e pareamento), recebe os toques do portão pelo Wi-Fi,
// botão de volume e anel mostrando a situação.
// Som alto só com a fonte de 5 V/2 A. Na USB do PC, deixe o botão no mínimo.
// Falta: aviso falado, alerta de bateria no anel.
//
// Como ler: o setup() roda uma vez ao ligar; o loop() repete sem parar e só chama cada parte.

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "campainha_config.h"
#include "cifra.h"
#include "diario.h"
#include "pagina.h"
#include "pareamento.h"
#include "placa_receptor.h"  // pinos e botão de volume
#include "rede.h"
#include "som.h"
#include "tocador.h"
#include "toque_escolhido.h"
#include "toque_remoto.h"
#include "vigia.h"

constexpr int BRILHO_ANEL = 40;       // de 0 a 255
constexpr float VOLUME_MINIMO = 0.10f; // campainha nunca fica muda: com o botão no fim, ainda toca baixinho
constexpr uint32_t MOSTRAR_VERDE_MS = 5000;

Adafruit_NeoPixel anel(LEDS_ANEL, PINO_ANEL, NEO_GRB + NEO_KHZ800);

bool alertando = false;  // tocaram: o anel continua piscando depois do som
uint32_t alertaDesde = 0;

// Anel: branco girando = conectando | amarelo respirando = rede própria aberta, esperando configurar
//       verde por 5 s = conectou ou pareou | azul piscando = janela de pareamento aberta | apagado = tudo certo
//       aceso na cor do toque = tocando | piscando nessa cor por 15 s, depois do som = tocaram a campainha
void atualizarAnel() {
  static uint32_t ultimo = 0, verdeDesde = 0;
  static bool estavaConectado = false, estavaPareado = false;
  static int passo = 0;
  if (millis() - ultimo < 40) return;
  ultimo = millis();
  passo++;

  const EstadoRede estado = redeEstado();
  const bool conectado = estado == EstadoRede::CONECTADO;
  const bool pareou = pareamentoEstado() == Pareamento::DEU_CERTO;
  if ((conectado && !estavaConectado) || (pareou && !estavaPareado)) verdeDesde = millis();
  estavaConectado = conectado;
  estavaPareado = pareou;
  const Toque *tocando = tocadorAtual();
  if (tocando) alertaDesde = millis();  // os 15 s contam a partir do fim do som
  if (alertando && millis() - alertaDesde > DURACAO_ALERTA_LUZ_MS) alertando = false;
  const bool aceso = (passo / 10) % 2 == 0;  // pisca: 0,4 s aceso, 0,4 s apagado

  anel.clear();
  if (tocando) {
    anel.fill(anel.Color(tocando->r, tocando->g, tocando->b));
  } else if (alertando) {
    const Toque &toque = toqueEscolhido();
    if (aceso) anel.fill(anel.Color(toque.r, toque.g, toque.b));
  } else if (pareamentoAberto()) {
    if (aceso) anel.fill(anel.Color(0, 0, 255));
  } else if (conectado) {
    if (millis() - verdeDesde < MOSTRAR_VERDE_MS) anel.fill(anel.Color(0, 255, 0));
  } else if (estado == EstadoRede::CONECTANDO) {
    anel.setPixelColor((passo / 2) % LEDS_ANEL, anel.Color(255, 255, 255));
  } else if (redePropriaAberta()) {
    const int forca = 60 + (int)(60 * sinf(passo * 0.1f));
    anel.fill(anel.Color(forca * 2, forca, 0));
  }
  anel.show();
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n[receptor] iniciando");
  iniciarVolume();
  anel.begin();
  anel.setBrightness(BRILHO_ANEL);
  anel.show();
  if (!iniciarSom()) Serial.println("[receptor] ERRO ao iniciar o som");
  tocadorIniciar(VOLUME_MINIMO);
  if (!cifraIniciar()) Serial.println("[receptor] ERRO ao iniciar a criptografia");
  toqueCarregar();
  diarioIniciar();
  redeIniciar();
  toqueRemotoIniciar();
  paginaIniciar();
  vigiaIniciar();
}

void loop() {
  vigiaEtapa("rede");
  redeAtualizar();
  vigiaEtapa("broker");
  toqueRemotoAtualizar();
  vigiaEtapa("tocar");
  if (toqueRemotoChegou()) {
    const bool teste = pareamentoAberto();  // toque de teste do pareamento: uma vez só, e depois o anel fica verde
    tocadorTocar(toqueEscolhido(), teste ? 1 : VEZES_POR_APERTO);
    alertando = !teste;
    alertaDesde = millis();
  }
  vigiaEtapa("pareamento");
  pareamentoAtualizar();
  vigiaEtapa("página");
  paginaAtualizar();
  vigiaEtapa("diário");
  diarioAtualizar();
  vigiaEtapa("anel");
  atualizarAnel();
  if (const Toque *toque = paginaPediuToque()) tocadorTocar(*toque);  // igual ao de verdade, para avaliar
  vigiaEtapa("pausa");
  delay(2);
}
