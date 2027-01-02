#include "diario.h"
#include <Preferences.h>
#include <esp_system.h>

namespace {

constexpr int TOTAL = 20;  // toques guardados; depois disso, o mais novo entra no lugar do mais velho

struct Linha {
  uint32_t seq;  // 0 = vazia
  uint32_t dormiuS;
  DetalhesEntrega d;
  uint16_t bateriaMv;
  uint8_t entregue;
  uint8_t reinicio;  // 0 = toque normal; senão, o motivo do reinício que interrompeu o toque (esp_reset_reason)
};

struct Diario {
  uint32_t proxima;
  uint32_t ultimoSeq;  // até que toque o diário está em dia
  Linha linhas[TOTAL];
} diario;

bool lido = false;

void abrir(Preferences &flash) {
  flash.begin("diario", false);
  if (lido) return;
  // Tamanho diferente = primeira vez ou formato antigo: começa vazio.
  if (flash.getBytes("linhas", &diario, sizeof(diario)) != sizeof(diario) || diario.proxima >= TOTAL) memset(&diario, 0, sizeof(diario));
  lido = true;
}

void guardar(const Linha &linha) {
  Preferences flash;
  abrir(flash);
  diario.linhas[diario.proxima] = linha;
  diario.proxima = (diario.proxima + 1) % TOTAL;
  diario.ultimoSeq = linha.seq;
  flash.putBytes("linhas", &diario, sizeof(diario));
  flash.end();
}

}  // namespace

void diarioAnotar(uint32_t seq, uint32_t dormiuS, int bateriaMv, bool entregue, const DetalhesEntrega &d) {
  Linha linha = {};
  linha.seq = seq;
  linha.dormiuS = dormiuS;
  linha.d = d;
  linha.bateriaMv = bateriaMv;
  linha.entregue = entregue;
  guardar(linha);
}

void diarioConferirInterrompido(uint32_t seq) {
  Preferences flash;
  abrir(flash);
  if (diario.ultimoSeq == 0 && seq > 0) {  // diário novo: começa a contar daqui
    diario.ultimoSeq = seq;
    flash.putBytes("linhas", &diario, sizeof(diario));
  }
  flash.end();
  if (seq <= diario.ultimoSeq) return;
  Linha linha = {};
  linha.seq = seq;
  linha.reinicio = (uint8_t)esp_reset_reason();
  guardar(linha);
}

void diarioApagar() {
  Preferences flash;
  flash.begin("diario", false);
  flash.clear();
  flash.end();
  memset(&diario, 0, sizeof(diario));
  lido = true;
}

void diarioMostrar() {
  Preferences flash;
  abrir(flash);
  flash.end();
  Serial.println("[diario] últimos toques, do mais velho ao mais novo:");
  for (int i = 0; i < TOTAL; i++) {
    const Linha &l = diario.linhas[(diario.proxima + i) % TOTAL];
    if (l.seq == 0) continue;
    if (l.reinicio != 0) {
      Serial.printf("[diario] %lu INTERROMPIDO: a placa reiniciou no meio (motivo %u; %u = queda de tensão, %u = energia retirada e posta)\n", (unsigned long)l.seq,
                    l.reinicio, (unsigned)ESP_RST_BROWNOUT, (unsigned)ESP_RST_POWERON);
      continue;
    }
    Serial.printf("[diario] %lu %s em %u ms | parado %lu s | atalho: Wi-Fi %s %u ms | do zero: %s %u ms | conexões %u, abertas %u, pelo nome %u%s "
                  "| sinal %d dBm canal %u | bateria %u mV, mínimo %u mV\n",
                  (unsigned long)l.seq, l.entregue ? "ENTREGUE" : "FALHOU", l.d.totalMs, (unsigned long)l.dormiuS,
                  l.d.atalhoOk ? "ok" : "não", l.d.atalhoMs, l.d.zeroVezes == 0 ? "não precisou" : l.d.zeroOk ? "ok" : "não", l.d.zeroMs,
                  l.d.conexoes, l.d.abertas, l.d.nomesAchados, l.d.ipMudou ? " (receptor mudou de endereço)" : "", l.d.sinal, l.d.canal,
                  l.bateriaMv, l.d.bateriaMinMv);
  }
  Serial.println("[diario] fim");
}
