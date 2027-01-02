// Diário do receptor: o que aconteceu (ligou, entrou ou caiu do Wi-Fi, endereço, toques, pareamento), guardado na flash,
// e contadores do que chega pela rede. Serve para achar a falha em que ele responde ao ping, mas não aceita conexões.
// Dá para ler na página (/api/diario), no Monitor Serial e, só na bancada, por UDP (DIARIO_UDP), que funciona mesmo sem conexões.
// Nunca anotar aqui nome de rede, senha ou chave.
#pragma once
#include <Arduino.h>

enum class Evento : uint8_t { VAZIO, LIGOU, WIFI_ENTROU, WIFI_CAIU, TOQUE, TOQUE_RECUSADO, PAREOU, ENDERECO_MUDOU, ROTEADOR_MUDO, ROTEADOR_VOLTOU };

void diarioIniciar();    // antes das outras partes
void diarioAtualizar();  // chamar sempre no loop()
void diarioAnotar(Evento evento, uint32_t valor = 0, uint16_t detalhe = 0);  // o significado de cada um está em diario.cpp
String diarioTexto();
