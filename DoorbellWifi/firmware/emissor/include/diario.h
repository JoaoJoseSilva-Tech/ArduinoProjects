// Diário dos últimos toques, guardado na flash. Na bateria não há Monitor Serial: a placa anota o que aconteceu em cada
// toque e mostra tudo quando é ligada no cabo do PC. Serve para descobrir em que etapa uma entrega falhou.
#pragma once
#include <Arduino.h>
#include "entrega.h"

// dormiuS: segundos desde o toque anterior (0 = a energia foi ligada depois dele). bateriaMv: antes de ligar o rádio.
void diarioAnotar(uint32_t seq, uint32_t dormiuS, int bateriaMv, bool entregue, const DetalhesEntrega &d);

// Ao ligar: se o último toque começou e não foi anotado, a placa reiniciou no meio dele (queda de tensão, por exemplo).
void diarioConferirInterrompido(uint32_t seq);

void diarioApagar();   // num pareamento novo, a contagem de toques recomeça
void diarioMostrar();  // no Monitor Serial
