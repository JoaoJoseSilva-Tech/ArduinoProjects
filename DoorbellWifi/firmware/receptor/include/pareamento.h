// Pareamento do emissor, lado do receptor: janela de 2 minutos aberta pela página.
#pragma once
#include <Arduino.h>

enum class Pareamento { FECHADO, PROCURANDO, ACHADO, ENVIANDO, DEU_CERTO, FALHOU };

bool pareamentoAbrir();      // false se não houver Wi-Fi da casa (é ele que vai para o emissor)
void pareamentoConfirmar();  // na página: "Sim, a luz piscou"
void pareamentoCancelar();
void pareamentoAtualizar();  // chamar sempre no loop()

Pareamento pareamentoEstado();
bool pareamentoAberto();     // procurando, achado ou enviando
int pareamentoRestante();    // segundos até a janela fechar
const char *pareamentoMotivo();
