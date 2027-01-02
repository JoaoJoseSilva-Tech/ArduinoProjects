#include "diario.h"
#include <Preferences.h>
#include <esp_system.h>
#include "placa_emissor.h"

namespace {

constexpr uint32_t FORMATO = 2;  // somar 1 sempre que Linha ou DetalhesEntrega mudar: senão, as linhas antigas seriam lidas trocadas
constexpr int TOTAL = 30;  // linhas guardadas; depois disso, a mais nova entra no lugar da mais velha

enum Evento : uint8_t { VAZIA = 0, TOQUE, INTERROMPIDO, LIGOU, SEM_TOQUE };

struct Linha {
  uint32_t seq;         // número do toque
  uint32_t dormiuS;     // quanto dormiu antes de acordar
  uint32_t acordadaMs;  // quanto ficou acordada até voltar a dormir; 0 = não chegou a dormir
  DetalhesEntrega d;
  uint16_t bateriaMv;
  uint8_t evento;
  uint8_t entregue;
  uint8_t reinicio;     // esp_reset_reason(): por que a placa começou de novo
};

struct Diario {
  uint32_t formato;
  uint32_t proxima;
  uint32_t ultimoSeq;  // até que toque o diário está em dia
  Linha linhas[TOTAL];
} diario;

RTC_DATA_ATTR uint64_t dormiuEm = 0;  // sobrevive ao sono; 0 = ainda não dormiu desde que a energia foi ligada
uint32_t dormiuS = 0;
bool anotouAlgo = false;  // desde que acordou

void salvar() {
  Preferences flash;
  flash.begin("diario", false);
  flash.putBytes("linhas", &diario, sizeof(diario));
  flash.end();
}

void guardar(Linha linha) {
  linha.dormiuS = anotouAlgo ? 0 : dormiuS;  // só o primeiro toque depois de acordar vem do sono
  diario.linhas[diario.proxima] = linha;
  diario.proxima = (diario.proxima + 1) % TOTAL;
  anotouAlgo = true;
  salvar();
}

const char *nomeDoReinicio(uint8_t motivo) {
  switch (motivo) {
    case ESP_RST_POWERON:  return "energia ligada";
    case ESP_RST_BROWNOUT: return "QUEDA DE TENSÃO";
    case ESP_RST_PANIC:    return "ERRO no programa";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "programa travado";
    case ESP_RST_SW:       return "pedido do programa";
    case ESP_RST_USB:      return "cabo do PC";
    case ESP_RST_EXT:      return "botão RST";
    default:               return "outro motivo";
  }
}

void mostrarToque(const Linha &l) {
  const DetalhesEntrega &d = l.d;
  Serial.printf("toque %lu %s em %u ms | dormiu antes: %lu s | atalho: %s %u ms | do zero: %s %u ms, %u vez(es) | "
                "motivo do Wi-Fi %u | conexões %u, abertas %u, toques enviados %u, pelo nome %u%s | sinal %d dBm canal %u | bateria %u mV, mínimo %u mV",
                (unsigned long)l.seq, !l.entregue ? "FALHOU" : d.pelaReserva ? "ENTREGUE PELA RESERVA" : "ENTREGUE", d.totalMs, (unsigned long)l.dormiuS,
                d.atalhoOk ? "ok" : "não entrou", d.atalhoMs, d.zeroVezes == 0 ? "não precisou" : d.zeroOk ? "ok" : "não entrou",
                d.zeroMs, d.zeroVezes, d.motivoWifi, d.conexoes, d.abertas, d.enviados, d.nomesAchados, d.ipMudou ? " (receptor mudou de endereço)" : "", d.sinal,
                d.canal, l.bateriaMv, d.bateriaMinMv);
}

}  // namespace

void diarioAcordar(Acordou motivo, uint32_t seq) {
  Preferences flash;
  flash.begin("diario", false);
  // Tamanho ou formato diferente = primeira vez ou versão antiga: começa vazio, contando a partir do toque atual.
  if (flash.getBytes("linhas", &diario, sizeof(diario)) != sizeof(diario) || diario.formato != FORMATO || diario.proxima >= TOTAL) {
    memset(&diario, 0, sizeof(diario));
    diario.formato = FORMATO;
    diario.ultimoSeq = seq;
  }
  flash.end();
  dormiuS = motivo == Acordou::LIGOU || dormiuEm == 0 ? 0 : (relogioMs() - dormiuEm) / 1000;
  if (motivo != Acordou::LIGOU) return;

  Linha linha = {};
  linha.seq = seq;
  linha.reinicio = (uint8_t)esp_reset_reason();
  linha.bateriaMv = lerBateriaMv();
  linha.evento = seq > diario.ultimoSeq ? INTERROMPIDO : LIGOU;
  diario.ultimoSeq = seq;
  guardar(linha);
}

void diarioToque(uint32_t seq, int bateriaMv, bool entregue, const DetalhesEntrega &d) {
  Linha linha = {};
  linha.seq = seq;
  linha.d = d;
  linha.bateriaMv = bateriaMv;
  linha.entregue = entregue;
  linha.evento = TOQUE;
  diario.ultimoSeq = seq;
  guardar(linha);
}

void diarioDormir() {
  if (!anotouAlgo) {  // acordou, mas não tocou: contato rápido demais ou aperto repetido em menos de 3 s
    Linha linha = {};
    linha.evento = SEM_TOQUE;
    linha.acordadaMs = millis();
    guardar(linha);
  } else {
    diario.linhas[(diario.proxima + TOTAL - 1) % TOTAL].acordadaMs = millis();
    salvar();
  }
  dormiuEm = relogioMs();
}

void diarioApagar() {
  memset(&diario, 0, sizeof(diario));
  diario.formato = FORMATO;
  diario.ultimoSeq = 1;  // o toque de teste do pareamento
  salvar();
}

void diarioMostrar() {
  Serial.println("[diario] do mais velho ao mais novo:");
  for (int i = 0; i < TOTAL; i++) {
    const Linha &l = diario.linhas[(diario.proxima + i) % TOTAL];
    if (l.evento == VAZIA) continue;
    Serial.print("[diario] ");
    if (l.evento == TOQUE) mostrarToque(l);
    else if (l.evento == INTERROMPIDO) Serial.printf("toque %lu INTERROMPIDO, a placa recomeçou: %s | bateria %u mV", (unsigned long)l.seq, nomeDoReinicio(l.reinicio), l.bateriaMv);
    else if (l.evento == LIGOU) Serial.printf("ligou: %s | bateria %u mV", nomeDoReinicio(l.reinicio), l.bateriaMv);
    else Serial.printf("acordou sem tocar | dormiu antes: %lu s", (unsigned long)l.dormiuS);
    if (l.acordadaMs > 0) Serial.printf(" | acordada %lu ms e dormiu", (unsigned long)l.acordadaMs);
    Serial.println();
    Serial.flush();  // pela USB da placa, muita coisa de uma vez chega cortada no PC
    delay(20);
  }
  Serial.println("[diario] fim");
}
