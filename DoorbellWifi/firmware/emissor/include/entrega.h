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

// O que aconteceu na última entrega, para o diário (diario.h).
struct DetalhesEntrega {
  uint16_t totalMs;
  uint16_t atalhoMs, zeroMs;  // quanto levou para entrar no Wi-Fi por cada caminho (ou para desistir)
  uint16_t bateriaMinMv;      // menor tensão vista com o rádio ligado
  uint8_t atalhoOk, zeroOk;   // entrou no Wi-Fi?
  uint8_t zeroVezes;          // tentativas do zero
  uint8_t conexoes, abertas;  // conexões tentadas com o receptor e quantas ele atendeu
  uint8_t enviados;           // vezes em que o toque saiu daqui (com ou sem confirmação)
  uint8_t motivoWifi;         // última recusa ou queda do Wi-Fi (wifi_err_reason_t); 0 = nenhuma
  uint8_t nomesAchados;       // vezes em que o receptor respondeu pelo nome
  uint8_t pelaReserva;        // só passou pelo caminho reserva (UDP)
  uint8_t ipMudou;            // o receptor respondeu de outro endereço
  uint8_t canal;
  int8_t sinal;               // dBm
};

// Devolve true só se o receptor confirmou. Pode corrigir o IP (em par) e o atalho, se tiverem mudado.
bool entregarToque(DadosPar &par, Atalho &atalho, uint32_t seq, int bateriaMv, uint32_t limiteMs);
const DetalhesEntrega &detalhesDaEntrega();

// Depois do toque, com calma: pede o endereço de novo ao roteador, para ele não dar o nosso a outro aparelho.
// Desiste se apertarem o botão. Sempre desliga o rádio no fim. Devolve true se o endereço está em dia.
bool renovarEndereco(Atalho &atalho);
void desligarRadio();
