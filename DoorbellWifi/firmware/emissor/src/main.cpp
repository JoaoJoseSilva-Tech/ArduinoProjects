// Emissor (portão) — firmware principal, em construção.
// Já faz: ao apertar, avisa o receptor pelo Wi-Fi da casa e espera a confirmação; segurando 10 s, pareia.
// Entre os toques, dorme (sono.cpp). No cabo do PC, fica acordado.
// Falta: a nuvem de reserva.
//
// Bipes: 1 curto = apertou | 2 curtos = entregue | 1 longo = não entregou (ou não pareou) | 3 curtos = começou a parear
// O teste da montagem (LED, buzzer, bateria) ficou em testes/bancada.cpp.

#include <Arduino.h>
#include <Preferences.h>
#include "campainha_config.h"
#include "diario.h"
#include "entrega.h"
#include "pareamento.h"
#include "placa_emissor.h"
#include "sono.h"

Preferences flash;  // área da memória que não se apaga ao desligar
DadosPar par;       // Wi-Fi da casa, endereço do receptor e chave
Atalho atalho = {};
bool pareado = false;
uint32_t seq = 0;   // contador de toques

// Estas sobrevivem ao sono, mas não à falta de energia. 0 = ainda não aconteceu desde que a pilha foi colocada.
RTC_DATA_ATTR uint64_t ultimoToque = 0;
RTC_DATA_ATTR uint64_t ultimaRenovacao = 0;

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
  const int bateriaMv = lerBateriaMv();
  const bool entregue = entregarToque(par, atalho, seq, bateriaMv, TEMPO_ENTREGA_MS);
  if (entregue) bipe(2);
  else          bipeErro();
  diarioToque(seq, bateriaMv, entregue, detalhesDaEntrega());  // só depois do aviso: não atrasa a visita
  if (entregue) {
    // Renovar deixa o rádio ligado mais uns 3 s: de vez em quando basta, e poupa a pilha.
    if (ultimaRenovacao == 0 || relogioMs() - ultimaRenovacao > RENOVAR_ENDERECO_MS) {
      if (renovarEndereco(atalho)) ultimaRenovacao = relogioMs();
    } else {
      desligarRadio();
    }
    guardarSeMudou(parAntes, atalhoAntes);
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
  desligarRadio();
  ultimaRenovacao = relogioMs();  // este endereço acabou de vir do roteador
  par = novo;
  atalho = novoAtalho;
  seq = 1;
  pareado = true;
  flash.putBytes("dados", &par, sizeof(par));
  flash.putBytes("atalho", &atalho, sizeof(atalho));
  flash.putUInt("seq", seq);
  diarioApagar();
  Serial.println("[parear] pronto");
  bipe(2);
}

// Anotar leva um instante: se apertarem o botão nele, volta sem dormir, para atender. Travado, dorme assim mesmo.
void irDormir(bool travado) {
  diarioDormir();
  if (travado || !botaoApertado()) dormir();
}

// Cuida de um aperto do botão, do começo ao fim.
void atenderBotao() {
  const uint32_t apertouEm = millis();
  if (ultimoToque == 0 || relogioMs() - ultimoToque > ANTI_REPIQUE_MS) {
    digitalWrite(PINO_LED, HIGH);
    bipe(1);
    tocarCampainha();
    digitalWrite(PINO_LED, LOW);
    ultimoToque = relogioMs();
  }
  // O toque já foi. Se continuarem segurando até completar 10 s, tenta parear.
  while (botaoApertado() && millis() - apertouEm < SEGURAR_PAREAR_MS) delay(10);
  if (botaoApertado()) parear();
  // Espera soltar, mas não para sempre: um botão travado não pode deixar a placa acordada.
  const uint32_t desde = millis();
  while (botaoApertado() && millis() - desde < ESPERAR_SOLTAR_MS) delay(10);
  delay(50);
}

void setup() {
  const Acordou motivo = sonoMotivo();
  iniciarPlaca();
  sonoLiberarPinos();
  if (motivo == Acordou::RELOGIO && botaoApertado()) dormir();  // continua travado

  Serial.setTxBufferSize(2048);  // com o tamanho padrão, as linhas longas do diário chegam cortadas ao PC
  Serial.begin(115200);
  if (!cifraIniciar()) Serial.println("[emissor] ERRO ao iniciar a criptografia");
  flash.begin("par", false);
  pareado = flash.getBytes("dados", &par, sizeof(par)) == sizeof(par);
  flash.getBytes("atalho", &atalho, sizeof(atalho));
  seq = flash.getUInt("seq", 0);
  diarioAcordar(motivo, seq);

  if (motivo == Acordou::BOTAO) {
    atenderBotao();
  } else if (motivo == Acordou::LIGOU) {
    digitalWrite(PINO_LED, HIGH);  // sinal de vida ao colocar a pilha
    delay(2000);                   // tempo para o PC reconhecer a placa, se for ele do outro lado do cabo
    digitalWrite(PINO_LED, LOW);
    Serial.printf("\n[emissor] pronto, %s, bateria %d mV\n", pareado ? "pareado" : "ainda não pareado", lerBateriaMv());
    if (caboDoPc()) diarioMostrar();
  }
}

void loop() {
  if (!caboDoPc()) {
    // Confirma por meio segundo: a USB pode falhar por um instante.
    const uint32_t desde = millis();
    while (!caboDoPc() && !botaoApertado() && millis() - desde < 500) delay(10);
    if (!caboDoPc() && !botaoApertado()) irDormir(false);
  }
  delay(5);
  if (!botaoApertado()) return;
  delay(25);  // o contato treme um pouco ao apertar
  if (botaoApertado()) atenderBotao();
  if (botaoApertado() && !caboDoPc()) irDormir(true);  // travado
}
