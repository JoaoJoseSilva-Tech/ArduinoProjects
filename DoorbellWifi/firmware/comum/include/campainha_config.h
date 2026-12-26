// Configuração compartilhada entre o emissor (portão) e os receptores (casa).
// Tudo que os dois lados precisam combinar fica aqui: tópicos MQTT, broker e tempos.
// Pinos de cada placa ficam no main.cpp de cada firmware.
#pragma once

// ------------------------------------------------------------------ MQTT
// O broker principal roda DENTRO do receptor principal (PicoMQTT), achado na rede por mDNS.
// A nuvem (HiveMQ Cloud) é só reserva, usada pelo emissor se o local não responder.
#define MQTT_PORTA_LOCAL        1883
#define MQTT_PORTA_NUVEM        8883   // TLS

// Tópicos
#define TOPICO_TOQUE            "campainha/toque"            // emissor publica; receptores tocam
#define TOPICO_BATERIA          "campainha/emissor/bateria"  // mV da LiFePO4, retido
#define TOPICO_STATUS_RECEPTOR  "campainha/receptor/%s/status" // %s = nome do receptor; LWT "offline"
#define TOPICO_ALERTA           "campainha/alerta"           // avisos para o anel de LEDs (ex.: bateria baixa)

// Payload do toque (JSON): {"id":"portao","seq":123,"bat_mv":3280}

// ------------------------------------------------------------------ Emissor
#define BATERIA_ALERTA_MV       3050   // abaixo disso, pedir recarga (LiFePO4 é plana até o fim: alerta chega tarde)
#define TEMPO_MAX_ACORDADO_MS   8000   // se não entregar nesse tempo, desiste e volta a dormir
#define ANTI_REPIQUE_MS         3000   // ignora toques repetidos nesse intervalo

// ------------------------------------------------------------------ Receptor
#define DURACAO_ALERTA_LUZ_MS   15000  // anel pisca por esse tempo após o toque
