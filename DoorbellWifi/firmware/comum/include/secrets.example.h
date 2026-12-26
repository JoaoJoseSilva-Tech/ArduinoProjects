// MODELO. Copie este arquivo para "secrets.h" (mesma pasta) e preencha.
// Só para testes de desenvolvimento: o firmware final recebe o Wi-Fi pela página do receptor e por
// pareamento (ver docs/configuracao-e-pareamento.md).
// O secrets.h está no .gitignore e nunca vai para o GitHub.
#pragma once

// ------------------------------------------------------------------ Wi-Fi da casa
#define WIFI_SSID        "nome-da-rede"
#define WIFI_SENHA       "senha-da-rede"

// Conexão rápida do emissor (< 600 ms): IP fixo, canal e BSSID do roteador.
// Pegue o canal e o BSSID (MAC do roteador) no app do roteador ou num app de Wi-Fi do celular.
#define WIFI_CANAL       6
#define WIFI_BSSID       {0x00, 0x00, 0x00, 0x00, 0x00, 0x00}

// IPs fixos (fora da faixa de DHCP do roteador)
#define IP_GATEWAY       192, 168, 0, 1
#define IP_MASCARA       255, 255, 255, 0
#define IP_EMISSOR       192, 168, 0, 50
#define IP_BROKER_LOCAL  192, 168, 0, 51   // receptor principal (roda o broker)

// ------------------------------------------------------------------ Broker local (PicoMQTT no receptor)
#define MQTT_LOCAL_USUARIO  "campainha"
#define MQTT_LOCAL_SENHA    "troque-esta-senha"

// ------------------------------------------------------------------ Nuvem de reserva (HiveMQ Cloud)
#define MQTT_NUVEM_HOST     "xxxxxxxx.s1.eu.hivemq.cloud"
#define MQTT_NUVEM_USUARIO  "usuario"
#define MQTT_NUVEM_SENHA    "senha"
