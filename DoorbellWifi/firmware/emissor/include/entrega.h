// Entrega de um toque: entra no Wi-Fi da casa, fala com o receptor e espera a confirmação dele.
#pragma once
#include <Arduino.h>
#include "mensagens.h"

// Onde o roteador estava da última vez. Com isso a conexão dispensa a procura pelos canais.
struct Atalho {
  uint8_t canal;  // 0 = ainda não sei
  uint8_t bssid[6];
};

// Devolve true só se o receptor confirmou. Pode corrigir o IP (em par) e o atalho, se tiverem mudado.
bool entregarToque(DadosPar &par, Atalho &atalho, uint32_t seq, int bateriaMv, uint32_t limiteMs);
