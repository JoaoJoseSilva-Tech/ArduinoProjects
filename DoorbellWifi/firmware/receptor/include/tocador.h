// Tocador: repete o toque algumas vezes sem parar o resto do programa.
// Roda numa tarefa separada, então a placa confirma o emissor e responde à página enquanto o som sai.
#pragma once
#include "toques.h"

constexpr int VEZES_POR_APERTO = 3;     // a cada aperto, a melodia toca este número de vezes
constexpr int PAUSA_ENTRE_VEZES_MS = 400;

void tocadorIniciar(float volumeMinimo);  // depois de iniciarSom()

// Mesmo toque ainda tocando: recomeça a contagem, sem acumular fila. Outro toque: troca na próxima nota.
void tocadorTocar(const Toque &toque, int vezes = VEZES_POR_APERTO);
const Toque *tocadorAtual();              // o que está tocando agora; nullptr se está quieto
