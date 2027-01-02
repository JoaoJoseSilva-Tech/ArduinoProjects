#include "pagina.h"
#include <WebServer.h>
#include <WiFi.h>
#include "diario.h"
#include "pagina_html.h"
#include "pareamento.h"
#include "rede.h"
#include "toque_escolhido.h"
#include "toque_remoto.h"

namespace {

constexpr char USUARIO[] = "campainha";

WebServer servidor(80);
const Toque *pedido = nullptr;  // toque que alguém quer ouvir
bool pediuRede = false;
uint32_t pediuRedeEm = 0;
String nomePedido, senhaPedida;

// O pedido chegou pela rede própria do receptor? Quem está nela já digitou a senha da etiqueta.
bool veioDaRedePropria() {
  if (!redePropriaAberta()) return false;
  const IPAddress local = servidor.client().localIP(), remoto = servidor.client().remoteIP(), propria = WiFi.softAPIP();
  return local == propria && remoto[0] == propria[0] && remoto[1] == propria[1] && remoto[2] == propria[2];
}

// Pela rede da casa, a página pede usuário "campainha" e a senha da rede própria.
bool autorizado() {
  if (veioDaRedePropria() || servidor.authenticate(USUARIO, redeSenhaPropria().c_str())) return true;
  servidor.requestAuthentication(DIGEST_AUTH, "Campainha", "Precisa da senha da campainha.");
  return false;
}

// Comandos só valem se vierem da nossa página: outro site aberto no celular não consegue mandar este cabeçalho.
bool comandoValido() {
  if (!autorizado()) return false;
  if (servidor.header("X-Campainha") == "1") return true;
  servidor.send(403, "text/plain; charset=utf-8", "Pedido recusado");
  return false;
}

// Deixa um texto seguro dentro do JSON (o nome de uma rede pode ter qualquer caractere).
String json(const String &texto) {
  String s = "\"";
  for (const char c : texto) {
    if (c == '"' || c == '\\') { s += '\\'; s += c; }
    else if ((uint8_t)c < 0x20) { char u[8]; snprintf(u, sizeof(u), "\\u%04x", c); s += u; }
    else s += c;
  }
  return s + "\"";
}

void responderJson(const String &corpo) {
  servidor.sendHeader("Cache-Control", "no-store");
  servidor.send(200, "application/json", corpo);
}

void enviarPagina() {
  if (!autorizado()) return;
  servidor.sendHeader("Cache-Control", "no-store");
  servidor.sendHeader("X-Frame-Options", "DENY");
  servidor.send_P(200, "text/html; charset=utf-8", PAGINA_HTML);
}

void enviarEstado() {
  if (!autorizado()) return;
  static const char *ESTADOS[] = {"configurar", "conectando", "conectado", "sem_rede"};
  static const char *TESTES[] = {"nenhum", "andamento", "deu_certo", "falhou"};
  // Enquanto o pedido não começou, já conta como em andamento.
  const Teste teste = pediuRede ? Teste::ANDAMENTO : redeTeste();
  String s = "{\"estado\":\"" + String(ESTADOS[(int)redeEstado()]) + "\"";
  s += ",\"teste\":\"" + String(TESTES[(int)teste]) + "\"";
  s += ",\"motivo\":" + json(redeMotivoFalha());
  s += ",\"rede\":" + json(redeNome());
  s += ",\"ip\":" + json(redeIp());
  // Botão do portão
  static const char *PAREAMENTO[] = {"fechado", "procurando", "achado", "enviando", "deu_certo", "falhou"};
  s += ",\"pareado\":" + String(emissorPareado() ? "true" : "false");
  s += ",\"bateria\":" + String(emissorBateriaMv()) + ",\"tocou_ha\":" + String(emissorSegundos());
  s += ",\"reservas\":" + String(toquesPelaReserva());
  s += ",\"parear\":\"" + String(PAREAMENTO[(int)pareamentoEstado()]) + "\",\"restante\":" + String(pareamentoRestante());
  s += ",\"parear_motivo\":" + json(pareamentoMotivo()) + "}";
  responderJson(s);  // a senha salva nunca sai daqui
}

void enviarDiario() {
  if (!autorizado()) return;
  servidor.sendHeader("Cache-Control", "no-store");
  servidor.send(200, "text/plain; charset=utf-8", diarioTexto());
}

// A busca leva uns segundos. A página pergunta de novo até a lista ficar pronta.
void enviarRedes() {
  if (!autorizado()) return;
  if (pareamentoAberto()) {  // procurar redes muda de canal, e o receptor perderia as mensagens do emissor
    responderJson("{\"pronto\":false}");
    return;
  }
  const int achadas = WiFi.scanComplete();
  if (achadas < 0) {
    if (achadas != WIFI_SCAN_RUNNING) WiFi.scanNetworks(true);
    responderJson("{\"pronto\":false}");
    return;
  }
  String s = "{\"pronto\":true,\"redes\":[";
  bool primeira = true;
  for (int i = 0; i < achadas; i++) {  // vêm da mais forte para a mais fraca
    const String nome = WiFi.SSID(i);
    bool repetida = nome.isEmpty();
    for (int j = 0; j < i && !repetida; j++) repetida = WiFi.SSID(j) == nome;
    if (repetida) continue;
    if (!primeira) s += ',';
    primeira = false;
    s += "{\"nome\":" + json(nome) + ",\"sinal\":" + String(WiFi.RSSI(i));
    s += ",\"aberta\":" + String(WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "true" : "false") + "}";
  }
  WiFi.scanDelete();
  responderJson(s + "]}");
}

void receberRede() {
  if (!comandoValido()) return;
  const String nome = servidor.arg("nome"), senha = servidor.arg("senha");
  if (nome.isEmpty() || nome.length() > 32) {
    servidor.send(400, "text/plain; charset=utf-8", "Escolha uma rede.");
    return;
  }
  if (!senha.isEmpty() && (senha.length() < 8 || senha.length() > 63)) {
    servidor.send(400, "text/plain; charset=utf-8", "A senha do Wi-Fi tem de 8 a 63 caracteres.");
    return;
  }
  // Responde antes de trocar de rede: a troca pode derrubar o celular.
  nomePedido = nome;
  senhaPedida = senha;
  pediuRede = true;
  pediuRedeEm = millis();
  responderJson("{}");
}

void enviarToques() {
  if (!autorizado()) return;
  String s = "{\"escolhido\":" + json(toqueEscolhido().id) + ",\"toques\":[";
  for (const Toque &toque : TOQUES) {
    if (&toque != TOQUES) s += ',';
    s += "{\"id\":" + json(toque.id) + ",\"nome\":" + json(toque.nome) + "}";
  }
  responderJson(s + "]}");
}

// Lê qual toque veio no pedido. Se não existir, responde com erro e devolve nullptr.
const Toque *toqueDoPedido() {
  if (!comandoValido()) return nullptr;
  const Toque *toque = toqueProcurar(servidor.arg("id").c_str());
  if (!toque) servidor.send(400, "text/plain; charset=utf-8", "Escolha um toque.");
  return toque;
}

// Só toca, sem mudar a escolha. Quem toca é o main.cpp, depois que a resposta já saiu.
void receberOuvir() {
  const Toque *toque = toqueDoPedido();
  if (!toque) return;
  pedido = toque;
  responderJson("{}");
}

void receberToque() {
  const Toque *toque = toqueDoPedido();
  if (!toque) return;
  toqueSalvar(*toque);
  responderJson("{}");
}

void receberParear() {
  if (!comandoValido()) return;
  const String acao = servidor.arg("acao");
  if (acao == "abrir") {
    if (!pareamentoAbrir()) {
      servidor.send(409, "text/plain; charset=utf-8", "Primeiro conecte a campainha ao Wi-Fi da casa.");
      return;
    }
  } else if (acao == "confirmar") {
    pareamentoConfirmar();
  } else {
    pareamentoCancelar();
  }
  responderJson("{}");
}

// O celular testa um endereço qualquer ao entrar no Wi-Fi. Mandar para a nossa página faz ela abrir sozinha.
void outroEndereco() {
  if (!veioDaRedePropria()) {
    servidor.send(404, "text/plain; charset=utf-8", "Página não encontrada");
    return;
  }
  servidor.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
  servidor.send(302, "text/plain", "");
}

}  // namespace

void paginaIniciar() {
  static const char *CABECALHOS[] = {"X-Campainha"};
  servidor.collectHeaders(CABECALHOS, 1);
  servidor.on("/", HTTP_GET, enviarPagina);
  servidor.on("/api/estado", HTTP_GET, enviarEstado);
  servidor.on("/api/diario", HTTP_GET, enviarDiario);
  servidor.on("/api/redes", HTTP_GET, enviarRedes);
  servidor.on("/api/rede", HTTP_POST, receberRede);
  servidor.on("/api/toques", HTTP_GET, enviarToques);
  servidor.on("/api/ouvir", HTTP_POST, receberOuvir);
  servidor.on("/api/toque", HTTP_POST, receberToque);
  servidor.on("/api/parear", HTTP_POST, receberParear);
  servidor.onNotFound(outroEndereco);
  servidor.begin();
}

void paginaAtualizar() {
  servidor.handleClient();
  if (pediuRede && millis() - pediuRedeEm > 500) {
    pediuRede = false;
    pareamentoCancelar();  // a rede vai mudar: não pode ir a antiga para o emissor
    redeExperimentar(nomePedido, senhaPedida);
    senhaPedida = "";
  }
}

const Toque *paginaPediuToque() {
  const Toque *toque = pedido;
  pedido = nullptr;
  return toque;
}
