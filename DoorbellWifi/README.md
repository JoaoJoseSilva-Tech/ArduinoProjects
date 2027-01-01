# DoorbellWifi — Campainha inteligente Wi-Fi + MQTT para idosos

Campainha sem fio para uma casa com idosos. Um **botão no portão**, alimentado por bateria, avisa
**vários receptores dentro de casa**, que tocam ao mesmo tempo com **som alto, voz clara e luz piscando**.
Usa o Wi-Fi que a casa já tem, então atravessa várias paredes (o que um rádio 433 MHz ou o ESP-NOW
ponto a ponto não garantem).

> **Situação (31/12/2026): protótipo funcionando, com o emissor na bateria.** Emissor e receptor montados na protoboard, pareados e testados pelo João: o botão toca a
> campainha pelo Wi-Fi em uns 0,3 s, com a melodia repetida 3 vezes, luz no anel e página para configurar. Na bateria, foram 5 de 5 toques;
> **falta o programa que dorme entre os toques**, para ela durar meses. Uma falha de conexão em 26/12 ficou [sem causa confirmada](docs/pareamento-e-toque.md) e está em observação.

## Como funciona

```
 PORTÃO                              CASA
┌──────────────────┐   Wi-Fi    ┌───────────────────────────────┐
│ Emissor          │  MQTT      │ Receptor principal            │
│ ESP32-C3 + 18650 │──────────▶ │ ESP32 + broker local PicoMQTT │──▶ toque + voz + anel de LEDs
│ (deep sleep)     │            └───────────────┬───────────────┘
└────────┬─────────┘                            │ mesmo tópico
         │ reserva: se o broker local           ▼
         │ não responder                 Outros receptores (opcional, 1 por cômodo)
         ▼
   HiveMQ Cloud (nuvem)
```

1. A visita aperta o botão. O ESP32-C3 acorda do deep sleep (o botão no GPIO 4 é o gatilho).
2. O emissor dá **1 bipe curto** e acende o LED na hora, para a visita saber que funcionou.
3. Conecta no Wi-Fi com **canal e BSSID aprendidos na primeira conexão** (meta: menos de 600 ms, a medir) e publica o toque no
   **broker MQTT local**, que roda dentro do receptor principal. Se o local não responder, tenta o
   **HiveMQ Cloud** como reserva.
4. Com a entrega confirmada, dá **2 bipes rápidos** (a visita não precisa apertar de novo) e volta a dormir.
5. Todos os receptores assinam o mesmo tópico e tocam juntos: toque de campainha grave + aviso falado
   ("Visita no portão"), gravados na flash, e o anel de LEDs pisca forte.
6. Junto com o toque vai a **tensão da bateria**. Abaixo de 3,05 V os receptores avisam que é hora de recarregar.

## Decisões de projeto

Revisão feita em 16/12/2026 sobre o [projeto original](docs/projeto-original.pdf):

| Tema | Projeto original | Decisão atual | Por quê |
|---|---|---|---|
| Broker MQTT | Só nuvem (HiveMQ Cloud) | **Local no receptor principal (PicoMQTT)**, nuvem como reserva | Sem internet a campainha continuaria muda; local também tira o handshake TLS e baixa a latência para menos de 1 s |
| Configuração do Wi-Fi | Gravada no código | **Página no receptor + pareamento do emissor** ([fluxo](docs/configuracao-e-pareamento.md)) | Levar para outra casa sem recompilar; a senha é digitada uma vez só |
| Áudio | DAC interno 8 bits (GPIO 25) + PAM8403 estéreo | **MAX98357A (I2S, classe D, 3 W mono)** + 1 falante 4 Ω/3 W | Voz bem mais limpa; o DAC de 8 bits chia |
| Volume | Knob do PAM8403 | **Potenciômetro 10k no ADC (GPIO 34)**, volume por software | O MAX98357A não tem knob |
| Alerta visual | — | **Anel WS2812 de 12 LEDs** em cada receptor | Muitos idosos ouvem mal; o anel também mostra avisos (bateria baixa, broker fora) |
| LED do emissor | GPIO 8 | **GPIO 3** | GPIO 8 é pino de boot (strapping) do C3 e já tem LED na placa |
| Bateria do emissor | LiFePO4 18650 | **Mantida LiFePO4** (IFR18650 3,2 V 1500 mAh), direto no 3V3 | Aguenta o sol na caixa do portão e praticamente não pega fogo; Li-ion daria mais autonomia mas pede LDO e é menos segura no calor |
| Recarga | Carregador externo | **TP5000 dentro da caixa**, com conector USB-C de painel vedado | Recarrega com um power bank no portão, sem abrir a caixa. Só a USB-C do TP5000 carrega; a do C3 não |
| Capacitor do emissor | 1000 µF | **2 × 470 µF em paralelo** (kit EPCOS 35 V) | Mesmo kit serve emissor e receptores |
| Botão | Pulsador IP65/IP67 | **Botão táctil do kit** na bancada; capinha de caixa pronta ou impressa na versão final | Mais barato; a caixa final ainda vai ser escolhida |
| Fonte do receptor | 5 V/1 A micro-USB | **5 V/2 A USB-C** (obrigatória) | O anel de LEDs e o amplificador pedem mais corrente; a placa comprada é USB-C |

**Autonomia esperada:** 12 a 24 meses no papel; contar com uns **12 meses**. A tensão da LiFePO4 é plana até
perto do fim, então o alerta de 3,05 V chega meio em cima da hora.

**Ideias para depois** (não entram no protótipo):
- **Sinric Pro** no receptor: a Alexa/Google Home anuncia a visita e chega notificação no celular de um
  familiar. Nunca no emissor (precisa de conexão permanente). Se a nuvem cair, a campainha local continua.
- **Heartbeat/LWT**: receptores avisam se algum sair do ar; alerta se o emissor ficar dias sem dar sinal.
- Mais receptores conforme a demanda (cerca de R$159 cada).

## Componentes

### Emissor (portão) — 1 conjunto

| Componente | Especificação | Ligação |
|---|---|---|
| Microcontrolador | ESP32-C3 SuperMini (USB-C nativo) | — |
| Bateria | LiFePO4 IFR18650 3,2 V 1500 mAh + suporte 18650 sem circuito | + no **3V3** (nunca no 5V) |
| Carregador interno | Módulo TP5000 USB-C **no modo LiFePO4 (3,6 V)** | Saída na bateria |
| Entrada de carga | Conector USB-C de painel com tampa de borracha | Entrada do TP5000 |
| Liga/desliga | Alavanca mini tipo MTS-101 (rosca M6) com capa de borracha; ainda a comprar | No fio B+, entre a bateria/TP5000 e a placa |
| Chave liga/desliga | Simples, de 2 terminais (modelo a escolher) | Entre o + da bateria (B+) e o 3V3. Desligar para carregar e para gravar pela USB |
| Botão | Pulsador NA | GPIO 4 ↔ GND |
| Buzzer | Módulo buzzer ativo MH-FMD 3,3–5 V | Sinal no GPIO 5 (apita em LOW) |
| LED | LED 5 mm + 330 Ω | GPIO 3 |
| Leitura da bateria | Divisor 100 kΩ / 100 kΩ | Meio do divisor no GPIO 1 |
| Capacitor | 2 × 470 µF em paralelo (940 µF) | Entre 3V3 e GND, segura o pico do Wi-Fi |
| Caixa | Plástica, sem metal (não bloquear o Wi-Fi); furo para baixo para o som do buzzer | — |

### Receptor (casa) — 1 por cômodo

| Componente | Especificação | Ligação |
|---|---|---|
| Microcontrolador | ESP32 DevKit V1 30 pinos (WROOM-32, USB-C, CP2102) | — |
| Amplificador | MAX98357A (I2S, 3 W mono) | LRC GPIO 25, BCLK GPIO 26, DIN GPIO 33, VIN 5 V |
| Alto-falante | 3" (≈77 mm) 4 Ω 3 W | Borne do MAX98357A |
| Alerta visual | Anel WS2812 12 LEDs | DIN no GPIO 27 via 330 Ω, 5 V, GND |
| Volume | Potenciômetro 10k linear | Cursor no GPIO 34, pontas no GPIO 32 (3,3 V) e GND |
| Capacitor | 470 µF | Entre 5 V e GND, perto do anel |
| Fonte | 5 V / 2 A com cabo USB-C | Porta USB-C da placa |

### Esquemas

| Emissor | Receptor |
|---|---|
| ![Esquema do emissor](hardware/img/emissor-esquema.png) | ![Esquema do receptor](hardware/img/receptor-esquema.png) |

Pinagem detalhada, links do Cirkit, protoboard de bancada (com imagem) e orçamento: [`hardware/`](hardware/). Caixas 3D: [`hardware/caixas/`](hardware/caixas/).
Deu problema depois de gravar? [Voltar para a versão que funciona](docs/voltar-versao.md).

## Estrutura da pasta

```
DoorbellWifi/
├── README.md                  este arquivo
├── CLAUDE.md                  contexto e regras para o Claude
├── firmware/
│   ├── comum/include/         compartilhado entre as placas
│   │   ├── campainha_config.h tópicos MQTT, portas, tempos
│   │   ├── mensagens.h        formato das mensagens entre as placas
│   │   ├── cifra.h            criptografia e assinatura
│   │   └── secrets.example.h  modelo do secrets.h, só para testes de desenvolvimento — o secrets.h fica fora do Git
│   ├── emissor/               projeto PlatformIO do ESP32-C3 (portão)
│   └── receptor/              projeto PlatformIO do ESP32 DevKit (casa)
├── hardware/                  pinagem, Cirkit, protoboard, orçamento
│   └── img/                   imagens exportadas do Cirkit (esquemas e protoboard)
└── docs/
    ├── ambiente.md            como remontar o ambiente do zero
    ├── montagem-e-testes.md   roteiro de bancada
    ├── configuracao-e-pareamento.md  fluxo decidido: Wi-Fi pela página e pareamento
    ├── pareamento-e-toque.md  como as placas conversam, bloco a bloco
    ├── emissor-montagem.md    emissor passo a passo: solda, fios, testes e o porquê das peças
    ├── emissor-bateria.md     carregador, bateria e primeira carga
    ├── receptor-montagem.md   receptor passo a passo: solda, furos, fios e testes
    ├── pagina-wifi.md         página de Wi-Fi do receptor: o código explicado bloco a bloco
    └── projeto-original.pdf   documento inicial do projeto
```

## Começar

1. Montar o ambiente: [`docs/ambiente.md`](docs/ambiente.md).
2. Montar a protoboard e rodar os sketches de teste: [`docs/montagem-e-testes.md`](docs/montagem-e-testes.md)
   (emissor em detalhe: [`docs/emissor-montagem.md`](docs/emissor-montagem.md)).

## Próximos passos

- [x] Terminar a protoboard do receptor no Cirkit
- [x] Montar o emissor e conferir com o sketch de teste (26/12/2026)
- [x] Montar o receptor e conferir com o sketch de teste (26/12/2026)
- [x] Página de configuração do Wi-Fi no receptor, com escolha entre 4 toques
- [x] Pareamento do emissor com o receptor e toque pelo Wi-Fi (0,3 s na bancada)
- [x] Melodia repetida 3 vezes a cada aperto
- [ ] Descobrir ou descartar a falha de conexão de 26/12 (receptor ligado direto em observação)
- [ ] Testar a volta da energia, com roteador e receptor religando juntos
- [ ] Emissor na bateria, dormindo entre os toques (programa na branch `emissor-bateria`, sem teste na placa)
- [ ] Receptor: voz gravada, alerta de bateria e de emissor sumido
- [ ] Nuvem de reserva
- [ ] Medir o consumo em deep sleep
- [ ] Caixa do emissor (pronta ou impressa na Bambu A1) e gabinete do receptor
