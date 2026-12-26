#include "toque_escolhido.h"
#include <Preferences.h>
#include <string.h>

namespace {

constexpr char PADRAO[] = "telefone";

Preferences flash;
const Toque *escolhido = &TOQUES[0];

}  // namespace

const Toque *toqueProcurar(const char *id) {
  for (const Toque &toque : TOQUES) {
    if (strcmp(toque.id, id) == 0) return &toque;
  }
  return nullptr;
}

void toqueCarregar() {
  flash.begin("som", false);
  const Toque *salvo = toqueProcurar(flash.getString("toque", PADRAO).c_str());
  if (!salvo) salvo = toqueProcurar(PADRAO);  // o toque salvo pode ter saído da lista numa versão nova
  if (salvo) escolhido = salvo;
}

const Toque &toqueEscolhido() { return *escolhido; }

void toqueSalvar(const Toque &toque) {
  escolhido = &toque;
  flash.putString("toque", toque.id);
}
