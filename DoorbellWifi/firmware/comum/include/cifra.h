// Criptografia usada pelas duas placas. Usa a biblioteca PSA, que já vem no ESP32.
// Três ferramentas:
//   1) combinar uma chave pelo ar sem que ela passe pelo ar (X25519);
//   2) fechar e abrir um "envelope" (AES-GCM): sem a chave não dá para ler nem alterar;
//   3) assinar um texto (HMAC): prova quem escreveu, sem esconder o conteúdo.
#pragma once
#include <Arduino.h>
#include <psa/crypto.h>
#include <string.h>

constexpr size_t TAM_CHAVE  = 32;
constexpr size_t TAM_NONCE  = 12;  // número usado uma única vez por envelope
constexpr size_t TAM_SELO   = 16;  // prova de que o envelope não foi alterado
constexpr size_t TAM_ASSINATURA = 33;  // 32 letras + fim do texto

using ChavePsa = mbedtls_svc_key_id_t;

inline bool cifraIniciar() { return psa_crypto_init() == PSA_SUCCESS; }

inline bool cifraSortear(uint8_t *saida, size_t tamanho) { return psa_generate_random(saida, tamanho) == PSA_SUCCESS; }

// ------------------------------------------------------------------ 1) Combinar a chave
// Cada placa cria um par: a parte privada nunca sai dela; a pública vai pelo ar.
inline bool cifraCriarPar(ChavePsa &privada, uint8_t publica[TAM_CHAVE]) {
  psa_key_attributes_t tipo = psa_key_attributes_init();
  psa_set_key_type(&tipo, PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_MONTGOMERY));
  psa_set_key_bits(&tipo, 255);
  psa_set_key_usage_flags(&tipo, PSA_KEY_USAGE_DERIVE);
  psa_set_key_algorithm(&tipo, PSA_ALG_ECDH);
  if (psa_generate_key(&tipo, &privada) != PSA_SUCCESS) return false;
  size_t tamanho = 0;
  if (psa_export_public_key(privada, publica, TAM_CHAVE, &tamanho) == PSA_SUCCESS && tamanho == TAM_CHAVE) return true;
  psa_destroy_key(privada);
  return false;
}

// Minha privada + a pública do outro = o mesmo segredo dos dois lados. As duas públicas entram na conta,
// para a chave só valer para esta conversa.
inline bool cifraCombinar(ChavePsa minhaPrivada, const uint8_t publicaDoOutro[TAM_CHAVE], const uint8_t publicaEmissor[TAM_CHAVE],
                          const uint8_t publicaReceptor[TAM_CHAVE], uint8_t chave[TAM_CHAVE]) {
  uint8_t mistura[3 * TAM_CHAVE];
  size_t tamanho = 0;
  bool ok = psa_raw_key_agreement(PSA_ALG_ECDH, minhaPrivada, publicaDoOutro, TAM_CHAVE, mistura, TAM_CHAVE, &tamanho) == PSA_SUCCESS;
  if (ok) {
    memcpy(mistura + TAM_CHAVE, publicaEmissor, TAM_CHAVE);
    memcpy(mistura + 2 * TAM_CHAVE, publicaReceptor, TAM_CHAVE);
    ok = psa_hash_compute(PSA_ALG_SHA_256, mistura, sizeof(mistura), chave, TAM_CHAVE, &tamanho) == PSA_SUCCESS;
  }
  memset(mistura, 0, sizeof(mistura));
  return ok;
}

// ------------------------------------------------------------------ 2) Envelope
inline bool cifraImportar(const uint8_t chave[TAM_CHAVE], psa_key_type_t tipoChave, psa_key_usage_t uso, psa_algorithm_t algoritmo, ChavePsa &id) {
  psa_key_attributes_t tipo = psa_key_attributes_init();
  psa_set_key_type(&tipo, tipoChave);
  psa_set_key_bits(&tipo, TAM_CHAVE * 8);
  psa_set_key_usage_flags(&tipo, uso);
  psa_set_key_algorithm(&tipo, algoritmo);
  return psa_import_key(&tipo, chave, TAM_CHAVE, &id) == PSA_SUCCESS;
}

// O envelope fica TAM_SELO bytes maior que o texto.
inline bool cifraFechar(const uint8_t chave[TAM_CHAVE], const uint8_t nonce[TAM_NONCE], const uint8_t *texto, size_t tamanho, uint8_t *envelope) {
  ChavePsa id;
  if (!cifraImportar(chave, PSA_KEY_TYPE_AES, PSA_KEY_USAGE_ENCRYPT, PSA_ALG_GCM, id)) return false;
  size_t escrito = 0;
  const psa_status_t r = psa_aead_encrypt(id, PSA_ALG_GCM, nonce, TAM_NONCE, nullptr, 0, texto, tamanho, envelope, tamanho + TAM_SELO, &escrito);
  psa_destroy_key(id);
  return r == PSA_SUCCESS && escrito == tamanho + TAM_SELO;
}

// Só abre se a chave for a certa e nada tiver sido alterado.
inline bool cifraAbrir(const uint8_t chave[TAM_CHAVE], const uint8_t nonce[TAM_NONCE], const uint8_t *envelope, uint8_t *texto, size_t tamanho) {
  ChavePsa id;
  if (!cifraImportar(chave, PSA_KEY_TYPE_AES, PSA_KEY_USAGE_DECRYPT, PSA_ALG_GCM, id)) return false;
  size_t escrito = 0;
  const psa_status_t r = psa_aead_decrypt(id, PSA_ALG_GCM, nonce, TAM_NONCE, nullptr, 0, envelope, tamanho + TAM_SELO, texto, tamanho, &escrito);
  psa_destroy_key(id);
  return r == PSA_SUCCESS && escrito == tamanho;
}

// ------------------------------------------------------------------ 3) Assinatura
inline bool cifraAssinar(const uint8_t chave[TAM_CHAVE], const char *texto, char assinatura[TAM_ASSINATURA]) {
  ChavePsa id;
  const psa_algorithm_t algoritmo = PSA_ALG_HMAC(PSA_ALG_SHA_256);
  if (!cifraImportar(chave, PSA_KEY_TYPE_HMAC, PSA_KEY_USAGE_SIGN_MESSAGE, algoritmo, id)) return false;
  uint8_t conta[32];
  size_t tamanho = 0;
  const psa_status_t r = psa_mac_compute(id, algoritmo, (const uint8_t *)texto, strlen(texto), conta, sizeof(conta), &tamanho);
  psa_destroy_key(id);
  if (r != PSA_SUCCESS) return false;
  for (int i = 0; i < 16; i++) snprintf(assinatura + 2 * i, 3, "%02x", conta[i]);
  return true;
}

inline bool cifraConferir(const uint8_t chave[TAM_CHAVE], const char *texto, const char *assinatura) {
  char certa[TAM_ASSINATURA];
  if (strlen(assinatura) != TAM_ASSINATURA - 1 || !cifraAssinar(chave, texto, certa)) return false;
  uint8_t diferenca = 0;  // olha tudo até o fim, para o tempo da resposta não dar pistas
  for (size_t i = 0; i < TAM_ASSINATURA - 1; i++) diferenca |= certa[i] ^ assinatura[i];
  return diferenca == 0;
}
