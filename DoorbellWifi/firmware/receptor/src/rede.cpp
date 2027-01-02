#include "rede.h"
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_mac.h>
#include <esp_wifi.h>
#include "campainha_config.h"
#include "diario.h"

namespace {

constexpr uint32_t TEMPO_TENTATIVA_MS   = 20 * 1000;       // cada tentativa de conexão
constexpr uint32_t ENTRE_TENTATIVAS_MS  = 5 * 1000;
constexpr uint32_t ABRIR_PROPRIA_MS     = 3 * 60 * 1000;   // sem o Wi-Fi da casa por esse tempo: abre a rede própria
constexpr uint32_t ENTRE_TENTATIVAS_PROPRIA_MS = 30 * 1000;      // com a rede própria aberta, tenta menos
constexpr uint32_t ESPERA_COM_CELULAR_MS = 10 * 60 * 1000; // celular na página: não atrapalhar com tentativas
constexpr uint32_t FECHAR_PROPRIA_MS    = 3 * 60 * 1000;   // depois de conectar, dá tempo de ver o resultado no celular
constexpr uint32_t FECHAR_PROPRIA_MAX_MS = 10 * 60 * 1000; // mesmo com alguém conectado nela

struct Rede {
  String nome, senha;
};

Preferences flash;  // área da memória que não se apaga ao desligar
DNSServer dns;
Rede salva, nova;
String senhaPropria;
Teste teste = Teste::NENHUM;
const char *motivoFalha = "";

bool propriaAberta = false;
bool tentando = false;
bool estavaConectado = false;
uint32_t inicioTentativa = 0, fimTentativa = 0, semRedeDesde = 0, conectadoDesde = 0;

// Preenchidos pelo Wi-Fi, que roda em paralelo ao loop().
volatile bool temIp = false;
volatile uint8_t motivoQueda = 0;

void aoMudarWifi(WiFiEvent_t evento, WiFiEventInfo_t info) {
  if (evento == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
    temIp = true;
  } else if (evento == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    temIp = false;
    motivoQueda = info.wifi_sta_disconnected.reason;
  } else if (evento == ARDUINO_EVENT_WIFI_STA_LOST_IP) {
    temIp = false;
  }
}

const char *explicarQueda(uint8_t motivo) {
  switch (motivo) {
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_MIC_FAILURE:
      return "A senha parece errada. Confira maiúsculas e minúsculas.";
    case WIFI_REASON_NO_AP_FOUND:
      return "Rede não encontrada. Ela precisa ser de 2,4 GHz e estar perto.";
    default:
      return "Não consegui conectar. Tente de novo mais perto do roteador.";
  }
}

// Sorteia a senha da rede própria, uma única vez. Sem letras e números que se confundem (l, 1, o, 0, i).
[[maybe_unused]] String sortearSenha() {
  static const char LETRAS[] = "abcdefghjkmnpqrstuvwxyz23456789";
  String s;
  for (int i = 0; i < 10; i++) s += LETRAS[esp_random() % (sizeof(LETRAS) - 1)];
  return s;
}

String nomeProprio() {
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);  // direto do chip: o Wi-Fi só informa esse número depois que a rede já abriu
  char nome[20];
  snprintf(nome, sizeof(nome), "Campainha-%02X%02X", mac[4], mac[5]);
  return nome;
}

void abrirPropria() {
  if (propriaAberta) return;
  WiFi.mode(WIFI_AP_STA);  // rede própria e Wi-Fi da casa ao mesmo tempo
  propriaAberta = WiFi.softAP(nomeProprio().c_str(), senhaPropria.c_str());
  if (!propriaAberta) {
    Serial.println("[rede] ERRO ao abrir a rede própria");
    return;
  }
  // Qualquer endereço digitado leva ao receptor: é o que faz o celular abrir a página sozinho.
  dns.start(53, "*", WiFi.softAPIP());
  Serial.printf("[rede] rede própria aberta: %s | senha: %s | página: http://%s\n", nomeProprio().c_str(),
                senhaPropria.c_str(), WiFi.softAPIP().toString().c_str());
}

void fecharPropria() {
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  propriaAberta = false;
  Serial.println("[rede] rede própria fechada");
}

void tentar(const Rede &rede) {
  WiFi.disconnect();
  delay(100);  // espera o aviso da desconexão, para não confundir com a tentativa nova
  temIp = false;
  motivoQueda = 0;
  tentando = true;
  inicioTentativa = millis();
  Serial.printf("[rede] conectando em \"%s\"\n", rede.nome.c_str());
  // Canal de 20 MHz. No padrão (40 MHz) a placa levava uns 300 ms para responder; assim, uns 8 ms (medido em 26/12/2026).
  if (esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW20) != ESP_OK) Serial.println("[rede] ERRO ao escolher 20 MHz");
  WiFi.begin(rede.nome.c_str(), rede.senha.c_str());
}

void pararTentativa() {
  WiFi.disconnect();  // sem isso, a busca de redes da página não funciona
  tentando = false;
  fimTentativa = millis();
}

void aoConectar() {
  tentando = false;
  conectadoDesde = millis();
  diarioAnotar(Evento::WIFI_ENTROU, (uint32_t)WiFi.localIP());
  Serial.printf("[rede] conectado em \"%s\", endereço %s\n", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
  WiFi.setSleep(false);  // de novo, já conectado: com economia de energia, toque e página demoram a responder
  Serial.printf("[rede] sinal %d dBm, economia de energia %s\n", (int)WiFi.RSSI(), WiFi.getSleep() == WIFI_PS_NONE ? "desligada" : "LIGADA");
  if (MDNS.begin(NOME_NA_REDE)) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("[rede] página: http://%s.local\n", NOME_NA_REDE);
  }
}

void salvar(const Rede &rede) {
  salva = rede;
  flash.putString("nome", rede.nome);
  flash.putString("senha", rede.senha);
}

// Passou do tempo, ou o roteador já recusou?
bool tentativaAcabou() {
  const uint32_t tempo = millis() - inicioTentativa;
  return tempo > TEMPO_TENTATIVA_MS || (motivoQueda != 0 && tempo > 8000);
}

}  // namespace

void redeIniciar() {
  WiFi.persistent(false);        // quem guarda a rede somos nós, só depois de ela funcionar
  WiFi.setAutoReconnect(false);  // as tentativas são controladas aqui
  WiFi.onEvent(aoMudarWifi);
  WiFi.setHostname(NOME_NA_REDE);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);          // o receptor fica na tomada: rádio sempre atento

  flash.begin("rede", false);
  salva.nome = flash.getString("nome", "");
  salva.senha = flash.getString("senha", "");
#ifdef SENHA_PROPRIA_TESTE
  senhaPropria = SENHA_PROPRIA_TESTE;  // só na bancada; não vai para a flash, então sai junto com a opção do platformio.ini
  Serial.println("[rede] ATENÇÃO: usando a senha de teste. Não instalar assim.");
#else
  senhaPropria = flash.getString("propria", "");
  if (senhaPropria.length() < 8) {
    senhaPropria = sortearSenha();
    flash.putString("propria", senhaPropria);
  }
#endif

  semRedeDesde = millis();
  if (salva.nome.isEmpty()) abrirPropria();
  else                      tentar(salva);
}

void redeAtualizar() {
  if (propriaAberta) dns.processNextRequest();
  const bool conectado = temIp;
  const uint32_t agora = millis();

  if (conectado && !estavaConectado) aoConectar();
  if (!conectado && estavaConectado) {
    semRedeDesde = agora;
    fimTentativa = agora;
    MDNS.end();
    Serial.println("[rede] caiu do Wi-Fi da casa");
    diarioAnotar(Evento::WIFI_CAIU, 0, motivoQueda);
  }
  estavaConectado = conectado;

  // 1) Experimentando a rede digitada na página
  if (teste == Teste::ANDAMENTO) {
    if (conectado) {
      salvar(nova);
      teste = Teste::DEU_CERTO;
    } else if (tentativaAcabou()) {
      motivoFalha = explicarQueda(motivoQueda);
      Serial.printf("[rede] não conectou (motivo %u)\n", motivoQueda);
      teste = Teste::FALHOU;
      semRedeDesde = agora;
      if (salva.nome.isEmpty()) pararTentativa();
      else                      tentar(salva);
    }
    return;
  }

  // 2) Conectado: a rede própria não é mais necessária
  if (conectado) {
    if (propriaAberta) {
      const uint32_t tempo = agora - conectadoDesde;
      const bool vazia = WiFi.softAPgetStationNum() == 0;
      if ((tempo > FECHAR_PROPRIA_MS && vazia) || tempo > FECHAR_PROPRIA_MAX_MS) fecharPropria();
    }
    return;
  }

  // 3) Sem rede salva: só espera alguém usar a página
  if (salva.nome.isEmpty()) {
    abrirPropria();
    return;
  }

  // 4) Tem rede salva, mas está fora: abre a página depois de um tempo e continua tentando
  if (tentando) {
    if (tentativaAcabou()) pararTentativa();
    return;
  }
  if (agora - semRedeDesde > ABRIR_PROPRIA_MS) abrirPropria();
  uint32_t espera = ENTRE_TENTATIVAS_MS;
  if (propriaAberta) espera = WiFi.softAPgetStationNum() > 0 ? ESPERA_COM_CELULAR_MS : ENTRE_TENTATIVAS_PROPRIA_MS;
  if (agora - fimTentativa > espera) tentar(salva);
}

EstadoRede redeEstado() {
  if (temIp) return EstadoRede::CONECTADO;
  if (tentando) return EstadoRede::CONECTANDO;
  return salva.nome.isEmpty() ? EstadoRede::CONFIGURAR : EstadoRede::SEM_REDE;
}

bool redePropriaAberta() { return propriaAberta; }
String redeNome() { return salva.nome; }
const String &redeSenhaDaCasa() { return salva.senha; }
String redeIp() { return temIp ? WiFi.localIP().toString() : String(); }
const String &redeSenhaPropria() { return senhaPropria; }

void redeExperimentar(const String &nome, const String &senha) {
  nova = {nome, senha};
  teste = Teste::ANDAMENTO;
  motivoFalha = "";
  estavaConectado = false;
  MDNS.end();
  tentar(nova);
}

Teste redeTeste() { return teste; }
const char *redeMotivoFalha() { return motivoFalha; }
