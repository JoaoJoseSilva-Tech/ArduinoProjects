// Receptor (casa) — firmware principal, em construção.
// Já faz: página de Wi-Fi (rede.cpp e pagina.cpp), botão de volume, anel mostrando a situação e toque de teste.
// Falta: pareamento do emissor, broker local (PicoMQTT), aviso falado, alerta de bateria.
//
// Como ler: o setup() roda uma vez ao ligar; o loop() repete sem parar e só chama cada parte.

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "pagina.h"
#include "placa_receptor.h"  // pinos e botão de volume
#include "rede.h"
#include "som.h"

constexpr int BRILHO_ANEL = 40;       // de 0 a 255
constexpr float LIMITE_USB = 0.46f;   // segura o volume enquanto a placa é usada na USB do PC; 1.0 com a fonte de 5 V/2 A
constexpr uint32_t MOSTRAR_CONECTADO_MS = 5000;

Adafruit_NeoPixel anel(LEDS_ANEL, PINO_ANEL, NEO_GRB + NEO_KHZ800);

// Anel: branco girando = conectando | amarelo respirando = rede própria aberta, esperando configurar
//       verde por 5 s = conectou     | apagado = tudo certo
void atualizarAnel() {
  static uint32_t ultimo = 0, conectadoEm = 0;
  static bool estavaConectado = false;
  static int passo = 0;
  if (millis() - ultimo < 40) return;
  ultimo = millis();
  passo++;

  const EstadoRede estado = redeEstado();
  const bool conectado = estado == EstadoRede::CONECTADO;
  if (conectado && !estavaConectado) conectadoEm = millis();
  estavaConectado = conectado;

  anel.clear();
  if (conectado) {
    if (millis() - conectadoEm < MOSTRAR_CONECTADO_MS) anel.fill(anel.Color(0, 255, 0));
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
  redeIniciar();
  paginaIniciar();
}

void loop() {
  redeAtualizar();
  paginaAtualizar();
  atualizarAnel();
  if (paginaPediuToque()) {
    Serial.printf("[receptor] toque de teste, volume %d%%\n", (int)(lerVolume() * 100));
    tocar(TOQUES[0], LIMITE_USB);
  }
  delay(2);
}
