// Configuração compartilhada entre o emissor (portão) e os receptores (casa).
// Tudo que os dois lados precisam combinar fica aqui: tópicos MQTT, broker e tempos.
// O formato das mensagens fica em mensagens.h. Pinos: placa_emissor.h e placa_receptor.h.
#pragma once

// ------------------------------------------------------------------ MQTT
// O broker principal roda DENTRO do receptor principal (PicoMQTT). O emissor usa o último IP conhecido
// e, se mudou, procura pelo nome na rede (mDNS). A nuvem (HiveMQ Cloud) é uma reserva ainda não programada.
// O PicoMQTT não guarda mensagens (retained) nem avisa queda (LWT): quem precisar disso guarda por conta própria.
#define NOME_NA_REDE            "campainha"   // http://campainha.local
#define MQTT_PORTA_LOCAL        1883
#define PORTA_RESERVA           1884          // UDP: caminho reserva do toque, se o broker não atender
#define PORTA_DIARIO            1885          // UDP: lê o diário do receptor, só na bancada (DIARIO_UDP)
#define MQTT_PORTA_NUVEM        8883          // TLS

// Tópicos
#define TOPICO_TOQUE            "campainha/toque"     // emissor publica; receptor toca
#define TOPICO_ENTREGUE         "campainha/entregue"  // receptor confirma que recebeu

// ------------------------------------------------------------------ Emissor
#define BATERIA_ALERTA_MV       3050   // abaixo disso, pedir recarga (LiFePO4 é plana até o fim: alerta chega tarde)
#define TEMPO_ENTREGA_MS        20000  // o normal é bem menos; melhor tocar tarde do que não tocar. Se não entregar nesse tempo, desiste e dá o bipe de erro
#define ANTI_REPIQUE_MS         3000   // ignora toques repetidos nesse intervalo
#define RENOVAR_ENDERECO_MS     (12UL * 60 * 60 * 1000)  // pede o endereço de novo ao roteador, no máximo, a cada 12 h
#define ESPERAR_SOLTAR_MS       30000  // botão preso por mais que isso: dorme e confere de minuto em minuto
#define SEGURAR_PAREAR_MS       10000  // botão segurado por esse tempo: tenta parear

// ------------------------------------------------------------------ Pareamento
#define PAREAR_JANELA_MS        120000 // a página abre a janela; ela fecha sozinha
#define PAREAR_PROCURA_MS       15000  // o emissor desiste se nenhum receptor responder
#define PAREAR_TESTE_MS         20000  // depois de receber os dados: tempo para o toque de teste chegar

// ------------------------------------------------------------------ Receptor
#define DURACAO_ALERTA_LUZ_MS   15000  // anel pisca por esse tempo após o toque
