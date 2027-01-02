#include "diario.h"
#include <NetworkClient.h>
#include <NetworkUdp.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_netif.h>
#include <esp_netif_net_stack.h>
#include <esp_system.h>
#include <lwip/netif.h>
#include <lwip/pbuf.h>
#include <time.h>
#include "campainha_config.h"
#include "rede.h"
#include "tocador.h"

namespace {

constexpr uint32_t FORMATO = 1;  // somar 1 sempre que Linha ou os eventos mudarem
constexpr int TOTAL = 60;
constexpr uint32_t FOTO_MS = 10 * 60 * 1000;         // de quanto em quanto tempo os contadores vão para a flash
constexpr uint32_t TESTAR_MS = 5 * 60 * 1000;         // de quanto em quanto tempo confere se o roteador responde
constexpr uint32_t TESTAR_FALHANDO_MS = 30 * 1000;    // enquanto ele não responde, para anotar a hora da volta
constexpr uint32_t GUARDAR_DEPOIS_MS = 3000;  // junta anotações próximas numa gravação só e não atrapalha o som

struct Linha {
  uint32_t hora;     // segundos desde 1970; 0 = ainda não sabia a hora
  uint32_t ligadoS;  // há quanto tempo a placa estava ligada
  uint32_t valor;    // TOQUE*: número do toque | WIFI_ENTROU: endereço IP
  uint16_t detalhe;  // TOQUE*: bateria em mV | WIFI_CAIU: motivo | LIGOU: esp_reset_reason()
  int8_t sinal;      // dBm
  uint8_t evento;
};

struct Diario {
  uint32_t formato;
  uint32_t proxima;
  Linha linhas[TOTAL];
} diario;

Preferences flash;
bool mudou = false;
uint32_t mudouEm = 0;

// ------------------------------------------------------------------ Contadores da rede
// Ficam entre o Wi-Fi e o programa de rede: dizem se um pedido de conexão (SYN) chegou à placa e se ela respondeu.
struct Contadores {
  uint32_t pedidos, respostas;  // conexões: SYN que chegou, SYN+ACK que saiu
  uint32_t recusas;             // RST que saiu
  uint32_t tcp, icmp;           // tudo o que chegou de cada tipo
  uint32_t udpDireto, udpTodos; // só para esta placa | para todos da rede: na falha de 01/01/2027, só o segundo passava
  uint32_t descartados;         // chegaram, mas o programa de rede não aceitou
};
volatile Contadores conta = {};

// Cópia dos contadores guardada na flash: sobrevive se a placa for desligada durante uma falha.
struct Foto {
  uint32_t hora, ligadoS;
  Contadores conta;
};
Foto fotoAnterior = {};  // a última de antes de ligar

volatile bool roteadorMudo = false;
netif_input_fn entradaOriginal = nullptr;
netif_linkoutput_fn saidaOriginal = nullptr;

// Aponta para o cabeçalho IP dentro do pacote Ethernet; nullptr se não for IPv4 inteiro no primeiro pedaço.
const uint8_t *cabecalhoIp(const pbuf *p) {
  const uint8_t *b = (const uint8_t *)p->payload;
  if (p->len < 14 + 20 || b[12] != 0x08 || b[13] != 0x00) return nullptr;
  return b + 14;
}

// Os sinais de uma mensagem TCP (SYN = 0x02, RST = 0x04, ACK = 0x10).
uint8_t sinaisTcp(const pbuf *p, const uint8_t *ip) {
  const int inicio = (ip[0] & 0x0F) * 4;
  return p->len < 14 + inicio + 14 ? 0 : ip[inicio + 13];
}

err_t aoEntrar(pbuf *p, netif *n) {
  if (const uint8_t *ip = cabecalhoIp(p)) {
    if (ip[9] == 6) {
      conta.tcp = conta.tcp + 1;
      if ((sinaisTcp(p, ip) & 0x12) == 0x02) conta.pedidos = conta.pedidos + 1;
    } else if (ip[9] == 17) {
      const uint32_t destino = (uint32_t)ip[16] | (uint32_t)ip[17] << 8 | (uint32_t)ip[18] << 16 | (uint32_t)ip[19] << 24;
      if (destino == ip4_addr_get_u32(netif_ip4_addr(n))) conta.udpDireto = conta.udpDireto + 1;
      else                                                conta.udpTodos = conta.udpTodos + 1;
    } else if (ip[9] == 1) {
      conta.icmp = conta.icmp + 1;
    }
  }
  const err_t resultado = entradaOriginal(p, n);
  if (resultado != ERR_OK) conta.descartados = conta.descartados + 1;
  return resultado;
}

err_t aoSair(netif *n, pbuf *p) {
  const uint8_t *ip = cabecalhoIp(p);
  if (ip && ip[9] == 6) {
    const uint8_t sinais = sinaisTcp(p, ip);
    if ((sinais & 0x12) == 0x12) conta.respostas = conta.respostas + 1;
    if (sinais & 0x04) conta.recusas = conta.recusas + 1;
  }
  return saidaOriginal(n, p);
}

// Trocar os ponteiros é feito dentro da tarefa da rede (aoEntrar roda na do Wi-Fi). Ao reconectar, o sistema pode refazer a ligação: conferir sempre.
esp_err_t ligarContadores(void *) {
  netif *n = (netif *)esp_netif_get_netif_impl(WiFi.STA.netif());
  if (!n || !n->input || !n->linkoutput) return ESP_OK;
  if (n->input != aoEntrar) {
    entradaOriginal = n->input;
    n->input = aoEntrar;
  }
  if (n->linkoutput != aoSair) {
    saidaOriginal = n->linkoutput;
    n->linkoutput = aoSair;
  }
  return ESP_OK;
}

// Abre uma conexão com o roteador e fecha. Aceita ou recusada, tanto faz: importa se chegou alguma resposta TCP.
// Roda à parte, porque esperar a resposta pararia a campainha.
void testarRoteador(void *) {
  for (;;) {
    delay(roteadorMudo ? TESTAR_FALHANDO_MS : TESTAR_MS);
    if (redeEstado() != EstadoRede::CONECTADO) continue;
    bool respondeu = false;
    for (int vez = 0; vez < 3 && !respondeu; vez++) {
      const uint32_t antes = conta.tcp;
      NetworkClient cliente;
      cliente.connect(WiFi.gatewayIP(), 80, 2000);
      cliente.stop();
      respondeu = conta.tcp != antes;
    }
    if (redeEstado() == EstadoRede::CONECTADO) roteadorMudo = !respondeu;
  }
}

// ------------------------------------------------------------------ Texto
const char *nomeDoReinicio(uint16_t motivo) {
  switch (motivo) {
    case ESP_RST_POWERON:  return "energia ligada";
    case ESP_RST_BROWNOUT: return "QUEDA DE TENSÃO";
    case ESP_RST_PANIC:    return "ERRO no programa";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "programa travado";
    case ESP_RST_SW:       return "pedido do programa (a vigia, por exemplo)";
    case ESP_RST_EXT:      return "botão RESET ou cabo do PC";
    default:               return "outro motivo";
  }
}

void escreverHora(uint32_t hora, char *saida, size_t cabe) {
  const time_t t = hora;
  tm partes;
  localtime_r(&t, &partes);
  if (hora) strftime(saida, cabe, "%d/%m %H:%M:%S", &partes);
  else      strlcpy(saida, "sem hora", cabe);
}

String descrever(const Linha &l) {
  char quando[24], texto[180];
  escreverHora(l.hora, quando, sizeof(quando));
  const int n = snprintf(texto, sizeof(texto), "%s (ligado há %lu s) ", quando, (unsigned long)l.ligadoS);
  char *resto = texto + n;
  const size_t cabe = sizeof(texto) - n;
  const unsigned long valor = l.valor;
  switch ((Evento)l.evento) {
    case Evento::LIGOU:          snprintf(resto, cabe, "LIGOU: %s", nomeDoReinicio(l.detalhe)); break;
    case Evento::WIFI_ENTROU:    snprintf(resto, cabe, "entrou no Wi-Fi: endereço %s, sinal %d dBm", IPAddress(l.valor).toString().c_str(), l.sinal); break;
    case Evento::WIFI_CAIU:      snprintf(resto, cabe, "CAIU do Wi-Fi: motivo %u", l.detalhe); break;
    case Evento::TOQUE:          snprintf(resto, cabe, "toque %lu recebido, bateria %u mV", valor, l.detalhe); break;
    case Evento::TOQUE_RECUSADO: snprintf(resto, cabe, "toque RECUSADO: %s", l.detalhe ? "número repetido" : "não é do emissor pareado"); break;
    case Evento::ENDERECO_MUDOU:  snprintf(resto, cabe, "endereço mudou para %s", IPAddress(l.valor).toString().c_str()); break;
    case Evento::ROTEADOR_MUDO:   snprintf(resto, cabe, "ROTEADOR NÃO RESPONDE às conexões desta placa, sinal %d dBm", l.sinal); break;
    case Evento::ROTEADOR_VOLTOU: snprintf(resto, cabe, "roteador voltou a responder, sinal %d dBm", l.sinal); break;
    case Evento::PAREOU:         snprintf(resto, cabe, "emissor pareado"); break;
    default:                     snprintf(resto, cabe, "?"); break;
  }
  return texto;
}

String descreverContadores(const Contadores &c) {
  char texto[260];
  snprintf(texto, sizeof(texto),
           "%lu pedidos de conexão chegaram, %lu respondidos, %lu recusas enviadas | chegaram: TCP %lu, UDP direto %lu, UDP para todos %lu, "
           "ping e afins %lu | descartados %lu\n",
           (unsigned long)c.pedidos, (unsigned long)c.respostas, (unsigned long)c.recusas, (unsigned long)c.tcp, (unsigned long)c.udpDireto,
           (unsigned long)c.udpTodos, (unsigned long)c.icmp, (unsigned long)c.descartados);
  return texto;
}

Foto tirarFoto() {
  Foto f = {};
  const time_t agora = time(nullptr);
  f.hora = agora > 1700000000 ? (uint32_t)agora : 0;
  f.ligadoS = millis() / 1000;
  f.conta.pedidos = conta.pedidos;
  f.conta.respostas = conta.respostas;
  f.conta.recusas = conta.recusas;
  f.conta.tcp = conta.tcp;
  f.conta.icmp = conta.icmp;
  f.conta.udpDireto = conta.udpDireto;
  f.conta.udpTodos = conta.udpTodos;
  f.conta.descartados = conta.descartados;
  return f;
}

String resumo() {
  char texto[240], quando[24];
  const Foto f = tirarFoto();
  escreverHora(f.hora, quando, sizeof(quando));
  snprintf(texto, sizeof(texto), "AGORA %s: ligado há %lu s | endereço %s | sinal %d dBm | roteador %s | memória livre %lu, mínimo %lu\n", quando,
           (unsigned long)f.ligadoS, redeIp().c_str(), (int)WiFi.RSSI(), roteadorMudo ? "NÃO RESPONDE" : "ok", (unsigned long)ESP.getFreeHeap(),
           (unsigned long)ESP.getMinFreeHeap());
  String s = texto + descreverContadores(f.conta);
  if (fotoAnterior.ligadoS > 0) {
    escreverHora(fotoAnterior.hora, quando, sizeof(quando));
    s += "Antes de ligar de novo, às " + String(quando) + ": " + descreverContadores(fotoAnterior.conta);
  }
  return s;
}

const Linha &linha(int i) { return diario.linhas[(diario.proxima + i) % TOTAL]; }  // 0 = a mais velha

#ifdef DIARIO_UDP
NetworkUDP udp;
bool udpAberto = false;

// Quem mandar "resumo" ou "diario" recebe o texto de volta. Sem senha: por isso só na bancada.
void atenderUdp() {
  if (redeEstado() != EstadoRede::CONECTADO) {
    if (udpAberto) udp.stop();
    udpAberto = false;
    return;
  }
  if (!udpAberto) udpAberto = udp.begin(PORTA_DIARIO);
  if (!udpAberto || udp.parsePacket() <= 0) return;
  char pedido[12] = {};
  const IPAddress quem = udp.remoteIP();
  const uint16_t porta = udp.remotePort();
  udp.read(pedido, sizeof(pedido) - 1);
  udp.clear();
  const bool tudo = strncmp(pedido, "diario", 6) == 0;
  if (!tudo && strncmp(pedido, "resumo", 6) != 0) return;
  String parte = resumo();
  const auto mandar = [&]() {
    // Para quem pediu e para todos da rede: na falha de 01/01/2027, os pacotes diretos não passavam, mas os "para todos" sim.
    for (const IPAddress &destino : {quem, WiFi.broadcastIP()}) {
      if (!udp.beginPacket(destino, porta)) continue;
      udp.print(parte);
      udp.endPacket();
    }
    parte = "";
  };
  for (int i = 0; tudo && i < TOTAL; i++) {
    if (linha(i).evento == (uint8_t)Evento::VAZIO) continue;
    parte += descrever(linha(i)) + "\n";
    if (parte.length() > 1000) mandar();  // cabe num pacote só
  }
  if (parte.length() > 0) mandar();
}
#endif

}  // namespace

void diarioIniciar() {
  flash.begin("diario", false);
  // Tamanho ou formato diferente = primeira vez ou versão antiga: começa vazio.
  if (flash.getBytes("linhas", &diario, sizeof(diario)) != sizeof(diario) || diario.formato != FORMATO || diario.proxima >= TOTAL) {
    memset(&diario, 0, sizeof(diario));
    diario.formato = FORMATO;
  }
  if (flash.getBytes("foto", &fotoAnterior, sizeof(fotoAnterior)) != sizeof(fotoAnterior)) fotoAnterior = {};
  xTaskCreate(testarRoteador, "roteador", 4096, nullptr, 1, nullptr);
  diarioAnotar(Evento::LIGOU, 0, (uint16_t)esp_reset_reason());
}

void diarioAnotar(Evento evento, uint32_t valor, uint16_t detalhe) {
  Linha l = {};
  const time_t agora = time(nullptr);
  l.hora = agora > 1700000000 ? (uint32_t)agora : 0;
  l.ligadoS = millis() / 1000;
  l.valor = valor;
  l.detalhe = detalhe;
  l.sinal = redeEstado() == EstadoRede::CONECTADO ? WiFi.RSSI() : 0;
  l.evento = (uint8_t)evento;
  diario.linhas[diario.proxima] = l;
  diario.proxima = (diario.proxima + 1) % TOTAL;
  mudou = true;
  mudouEm = millis();
  Serial.printf("[diario] %s\n", descrever(l).c_str());
}

void diarioAtualizar() {
  static bool pediuHora = false;
  if (!pediuHora && redeEstado() == EstadoRede::CONECTADO) {  // só depois que a rede existe
    pediuHora = true;
    configTzTime("<-03>3", "pool.ntp.org", "time.google.com");  // vem da internet, quando houver; horário de Brasília
  }
  static uint32_t fotoEm = 0;
  if (millis() - fotoEm > FOTO_MS && !tocadorAtual()) {
    fotoEm = millis();
    const Foto f = tirarFoto();
    flash.putBytes("foto", &f, sizeof(f));
  }
  static bool estavaMudo = false;
  if (roteadorMudo != estavaMudo) {
    estavaMudo = roteadorMudo;
    diarioAnotar(estavaMudo ? Evento::ROTEADOR_MUDO : Evento::ROTEADOR_VOLTOU);
    fotoEm = millis() - FOTO_MS;  // fotografar já os contadores desta hora
  }
  static uint32_t conferiuEm = 0, enderecoAntes = 0;
  if (millis() - conferiuEm > 1000) {
    conferiuEm = millis();
    esp_netif_tcpip_exec(ligarContadores, nullptr);
    if (redeEstado() == EstadoRede::CONECTADO) {
      const uint32_t endereco = (uint32_t)WiFi.localIP();
      if (endereco != enderecoAntes && enderecoAntes != 0 && endereco != 0) diarioAnotar(Evento::ENDERECO_MUDOU, endereco);
      if (endereco != 0) enderecoAntes = endereco;
    }
  }
  if (mudou && millis() - mudouEm > GUARDAR_DEPOIS_MS && !tocadorAtual()) {
    mudou = false;
    flash.putBytes("linhas", &diario, sizeof(diario));
  }
#ifdef DIARIO_UDP
  atenderUdp();
#endif
}

String diarioTexto() {
  String s = resumo();
  s.reserve(6000);
  for (int i = TOTAL - 1; i >= 0; i--) {  // na página, o mais novo primeiro
    if (linha(i).evento != (uint8_t)Evento::VAZIO) s += descrever(linha(i)) + "\n";
  }
  return s;
}
