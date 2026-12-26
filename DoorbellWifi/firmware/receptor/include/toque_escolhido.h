// Qual dos toques (toques.h) a campainha usa. A escolha é feita na página e fica guardada na flash.
#pragma once
#include "toques.h"

void toqueCarregar();                    // lê a escolha salva; se não houver, usa o telefone, que é o mais forte
const Toque &toqueEscolhido();
const Toque *toqueProcurar(const char *id);  // nullptr se não existir
void toqueSalvar(const Toque &toque);
