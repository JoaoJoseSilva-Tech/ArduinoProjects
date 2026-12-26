// Emissor (portão) — firmware principal, em construção.
// Já faz: ao apertar, avisa o receptor pelo Wi-Fi da casa e espera a confirmação; segurando 10 s, pareia.
// Falta: dormir entre os toques (deep sleep, com a bateria) e a nuvem de reserva.
//
// Bipes: 1 curto = apertou | 2 curtos = entregue | 1 longo = não entregou (ou não pareou) | 3 curtos = começou a parear
// O teste da montagem (LED, buzzer, bateria) ficou em testes/bancada.cpp.

#include <Arduino.h>
#include <Preferences.h>
#include "campainha_config.h"
#include "entrega.h"
#include "pareamento.h"
#include "placa_emissor.h"

Preferences flash;  // área da memória que não se apaga ao desligar
DadosPar par;       // Wi-Fi da casa, endereço do receptor e chave
Atalho atalho = {};
bool pareado = false;
uint32_t seq = 0;   // contador de toques

void bipeErro() { bipe(1, 700); }

// Só grava o que mudou: a flash tem um número limitado de gravações.
void guardarSeMudou(const DadosPar &parAntes, const Atalho &atalhoAntes) {
  if (memcmp(&parAntes, &par, sizeof(par)) != 0) flash.putBytes("dados", &par, sizeof(par));
  if (memcmp(&atalhoAntes, &atalho, sizeof(atalho)) != 0) flash.putBytes("atalho", &atalho, sizeof(atalho));
}

void tocarCampainha() {
  if (!pareado) {
    Serial.println("[emissor] ainda não pareado: segure o botão por 10 s com a janela aberta na página");
    bipeErro();
    return;
  }
  const DadosPar parAntes = par;
  const Atalho atalhoAntes = atalho;
  flash.putUInt("seq", ++seq);  // antes de mandar: um número nunca pode ser usado em dois toques
  if (entregarToque(par, atalho, seq, lerBateriaMv(), TEMPO_ENTREGA_MS)) {
    bipe(2);
    renovarEndereco(atalho);
    guardarSeMudou(parAntes, atalhoAntes);
  } else {
    bipeErro();
  }
}

void parear() {
  Serial.println("[parear] procurando o receptor");
  bipe(3);
  DadosPar novo = {};
  const ResultadoPar resultado = receberPareamento(novo);
  if (resultado != ResultadoPar::RECEBIDO) {
    Serial.println(resultado == ResultadoPar::NINGUEM     ? "[parear] nenhum receptor com a janela aberta"
                   : resultado == ResultadoPar::SEM_DADOS ? "[parear] ninguém confirmou na página"
                                                          : "[parear] ERRO no rádio ou na criptografia");
    bipeErro();
    return;
  }
  // Toque de teste com os dados novos. Só se ele chegar é que o pareamento antigo é trocado.
  Serial.println("[parear] dados recebidos; testando pelo Wi-Fi da casa");
  Atalho novoAtalho = {};
  if (!entregarToque(novo, novoAtalho, 1, lerBateriaMv(), PAREAR_TESTE_MS)) {
    Serial.println("[parear] o teste falhou; nada foi trocado");
    bipeErro();
    return;
  }
  renovarEndereco(novoAtalho);
  par = novo;
  atalho = novoAtalho;
  seq = 1;
  pareado = true;
  flash.putBytes("dados", &par, sizeof(par));
  flash.putBytes("atalho", &atalho, sizeof(atalho));
  flash.putUInt("seq", seq);
  Serial.println("[parear] pronto");
  bipe(2);
}

void setup() {
  iniciarPlaca();
  Serial.begin(115200);
  delay(1500);  // tempo para o monitor serial conectar pela USB nativa
  if (!cifraIniciar()) Serial.println("[emissor] ERRO ao iniciar a criptografia");

  flash.begin("par", false);
  pareado = flash.getBytes("dados", &par, sizeof(par)) == sizeof(par);
  flash.getBytes("atalho", &atalho, sizeof(atalho));
  seq = flash.getUInt("seq", 0);
  Serial.printf("\n[emissor] pronto, %s, bateria %d mV\n", pareado ? "pareado" : "ainda não pareado", lerBateriaMv());
}

void loop() {
  static uint32_t ultimoToque = 0;
  delay(5);
  if (!botaoApertado()) return;
  delay(25);  // o contato treme um pouco ao apertar
  if (!botaoApertado()) return;

  const uint32_t apertouEm = millis();
  if (ultimoToque == 0 || apertouEm - ultimoToque > ANTI_REPIQUE_MS) {
    digitalWrite(PINO_LED, HIGH);
    bipe(1);
    tocarCampainha();
    digitalWrite(PINO_LED, LOW);
    ultimoToque = millis();
  }
  // O toque já foi. Se continuarem segurando até completar 10 s, tenta parear.
  while (botaoApertado() && millis() - apertouEm < SEGURAR_PAREAR_MS) delay(10);
  if (botaoApertado()) parear();
  while (botaoApertado()) delay(10);
  delay(50);
}
