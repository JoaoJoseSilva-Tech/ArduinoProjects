// Página de configuração, servida pelo próprio receptor.
#pragma once
#include "toques.h"

void paginaIniciar();
void paginaAtualizar();       // chamar sempre no loop()
const Toque *paginaPediuToque();  // o toque que alguém pediu para ouvir, uma vez; nullptr se nenhum
