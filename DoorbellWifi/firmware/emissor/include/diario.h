// Diário do emissor, guardado na flash. Na bateria não há Monitor Serial: a placa anota quando acordou, o que aconteceu em cada
// toque e quando voltou a dormir, e mostra tudo ao ser ligada no cabo do PC. Serve para descobrir em que etapa uma entrega falhou.
#pragma once
#include <Arduino.h>
#include "entrega.h"
#include "sono.h"

// No começo de tudo, com o número do último toque começado. Se ele não foi anotado, a placa reiniciou no meio dele.
void diarioAcordar(Acordou motivo, uint32_t seq);

void diarioToque(uint32_t seq, int bateriaMv, bool entregue, const DetalhesEntrega &d);  // bateriaMv: antes de ligar o rádio
void diarioDormir();   // logo antes de dormir
void diarioApagar();   // num pareamento novo, a contagem de toques recomeça
void diarioMostrar();  // no Monitor Serial
