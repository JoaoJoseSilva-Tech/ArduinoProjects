// O que o emissor e o receptor dizem um ao outro. As duas placas usam este mesmo arquivo.
#pragma once
#include <Arduino.h>
#include "cifra.h"

// ------------------------------------------------------------------ Pareamento (ESP-NOW, rádio direto entre as placas)
//   emissor  -> PEDIDO : "quero parear, esta é minha chave pública"
//   receptor -> OFERTA : "ouvi você, esta é a minha chave pública"
//   receptor -> DADOS  : Wi-Fi da casa e chave do par, dentro do envelope (só depois do "Sim" na página)
// Não há quarta mensagem: a prova de que deu certo é o toque de teste chegando pelo Wi-Fi da casa.
constexpr char MARCA[4] = {'C', 'M', 'P', '1'};  // separa as nossas mensagens das de outros aparelhos
enum Tipo : uint8_t { PEDIDO = 1, OFERTA = 2, DADOS = 3 };

struct __attribute__((packed)) MsgPedido {
  char marca[4];
  uint8_t tipo;
  uint8_t publicaEmissor[TAM_CHAVE];
};

struct __attribute__((packed)) MsgOferta {
  char marca[4];
  uint8_t tipo;
  uint8_t para[8];  // começo da chave pública do emissor a quem se responde
  uint8_t canal;    // canal do receptor: o rádio às vezes ouve o canal vizinho
  uint8_t publicaReceptor[TAM_CHAVE];
};

// O que o emissor precisa saber para avisar o receptor. É também o que ele guarda na flash.
struct __attribute__((packed)) DadosPar {
  char rede[33];
  char senha[64];
  uint8_t ip[4];              // endereço do receptor no Wi-Fi da casa
  uint8_t chave[TAM_CHAVE];   // chave do par: assina os toques
};

struct __attribute__((packed)) MsgDados {
  char marca[4];
  uint8_t tipo;
  uint8_t nonce[TAM_NONCE];
  uint8_t envelope[sizeof(DadosPar) + TAM_SELO];
};

static_assert(sizeof(MsgDados) <= 250, "não cabe numa mensagem ESP-NOW");

// Confere se o que chegou é nosso, do tipo e do tamanho esperados.
template <class Msg>
inline const Msg *lerMensagem(const uint8_t *dados, int tamanho, Tipo tipo) {
  const Msg *m = reinterpret_cast<const Msg *>(dados);
  if (tamanho != (int)sizeof(Msg) || memcmp(m->marca, MARCA, sizeof(MARCA)) != 0 || m->tipo != tipo) return nullptr;
  return m;
}

// ------------------------------------------------------------------ Toque e confirmação (MQTT, pelo Wi-Fi da casa)
//   emissor  -> campainha/toque    {"id":"portao","seq":12,"bat_mv":3280,"ass":"..."}
//   receptor -> campainha/entregue {"seq":12,"ass":"..."}
// seq é um contador que só cresce: um toque gravado por alguém e repetido depois é recusado.
constexpr size_t TAM_TEXTO = 128;

inline bool escreverToque(const uint8_t chave[TAM_CHAVE], uint32_t seq, int bateriaMv, char saida[TAM_TEXTO]) {
  char texto[48], ass[TAM_ASSINATURA];
  snprintf(texto, sizeof(texto), "toque|%lu|%d", (unsigned long)seq, bateriaMv);
  if (!cifraAssinar(chave, texto, ass)) return false;
  snprintf(saida, TAM_TEXTO, "{\"id\":\"portao\",\"seq\":%lu,\"bat_mv\":%d,\"ass\":\"%s\"}", (unsigned long)seq, bateriaMv, ass);
  return true;
}

struct Recebido {
  uint32_t seq;
  int bateriaMv;
  char ass[TAM_ASSINATURA];
};

inline bool lerToque(const char *mensagem, Recebido &r) {
  unsigned long seq = 0;
  if (sscanf(mensagem, "{\"id\":\"portao\",\"seq\":%lu,\"bat_mv\":%d,\"ass\":\"%32[0-9a-f]\"}", &seq, &r.bateriaMv, r.ass) != 3) return false;
  r.seq = seq;
  return true;
}

inline bool toqueVerdadeiro(const uint8_t chave[TAM_CHAVE], const Recebido &r) {
  char texto[48];
  snprintf(texto, sizeof(texto), "toque|%lu|%d", (unsigned long)r.seq, r.bateriaMv);
  return cifraConferir(chave, texto, r.ass);
}

inline bool escreverEntregue(const uint8_t chave[TAM_CHAVE], uint32_t seq, char saida[TAM_TEXTO]) {
  char texto[32], ass[TAM_ASSINATURA];
  snprintf(texto, sizeof(texto), "entregue|%lu", (unsigned long)seq);
  if (!cifraAssinar(chave, texto, ass)) return false;
  snprintf(saida, TAM_TEXTO, "{\"seq\":%lu,\"ass\":\"%s\"}", (unsigned long)seq, ass);
  return true;
}
