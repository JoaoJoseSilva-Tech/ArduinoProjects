// Toques que chegam do portão: broker MQTT, conferência da assinatura e confirmação de volta.
#pragma once
#include <Arduino.h>

void toqueRemotoIniciar();
void toqueRemotoAtualizar();  // chamar sempre no loop()
bool toqueRemotoChegou();     // tocaram? Responde "sim" uma vez por toque

bool emissorPareado();
uint32_t toquesPelaReserva(); // quantos toques não vieram pelo broker, desde a primeira vez: sinal de falha na rede
int emissorBateriaMv();       // do último toque; 0 se ainda não tocaram desde que a placa ligou
long emissorSegundos();       // há quantos segundos foi o último toque; -1 se nenhum

// Pareamento: a chave nova fica em experiência. Só substitui a antiga quando chega um toque assinado com ela.
void parExperimentar(const uint8_t *chave);
void parDesistir();
bool parFuncionou();          // a última chave experimentada já entregou um toque?
