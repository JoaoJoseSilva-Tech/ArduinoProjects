// Entrega de um toque: entra no Wi-Fi da casa, fala com o receptor e espera a confirmação dele.
#pragma once
#include <Arduino.h>
#include "mensagens.h"

// Como foi a última conexão. Repetir tudo igual dispensa procurar a rede e, principalmente, pedir um endereço
// ao roteador (DHCP): só esse pedido leva mais de 3 segundos, porque a placa confere se ninguém usa o endereço.
struct Atalho {
  uint8_t canal;  // 0 = ainda não sei
  uint8_t bssid[6];
  uint8_t ip[4], roteador[4], mascara[4];  // tudo 0 = ainda não sei
};

// Devolve true só se o receptor confirmou. Pode corrigir o IP (em par) e o atalho, se tiverem mudado.
bool entregarToque(DadosPar &par, Atalho &atalho, uint32_t seq, int bateriaMv, uint32_t limiteMs);

// Depois do toque, com calma: pede o endereço de novo ao roteador, para ele não dar o nosso a outro aparelho.
// Desiste se apertarem o botão. Sempre desliga o rádio no fim. Devolve true se o endereço está em dia.
bool renovarEndereco(Atalho &atalho);
void desligarRadio();
