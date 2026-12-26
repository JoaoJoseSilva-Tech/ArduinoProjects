// Sono profundo (deep sleep): entre um toque e outro, a placa desliga quase tudo e gasta muito pouco.
// Ao acordar, o programa começa de novo do setup(). Só sobrevive o que está na flash e nas variáveis RTC_DATA_ATTR.
#pragma once
#include <Arduino.h>

enum class Acordou { LIGOU, BOTAO, RELOGIO };  // LIGOU = pilha colocada, cabo ligado ou RESET

Acordou sonoMotivo();
void sonoLiberarPinos();  // depois de iniciarPlaca(): solta o buzzer, que ficou travado em silêncio
bool caboDoPc();          // no cabo do PC a placa não dorme, para dar para gravar e ver as mensagens
void dormir();            // não volta: a placa acorda no setup()

// Relógio que continua contando durante o sono (zera se faltar energia).
uint64_t relogioMs();
