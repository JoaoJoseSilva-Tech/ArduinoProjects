// Pareamento, lado do emissor: acha o receptor pelo rádio direto (ESP-NOW) e recebe os dados dele.
#pragma once
#include "mensagens.h"

enum class ResultadoPar { RECEBIDO, NINGUEM, SEM_DADOS, ERRO };

// LED aceso = procurando; piscando rápido = achou o receptor e espera o "Sim" na página.
ResultadoPar receberPareamento(DadosPar &par);
