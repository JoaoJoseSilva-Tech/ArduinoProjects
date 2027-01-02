# Hardware — DoorbellWifi

## Desenhos

| O quê | Onde |
|---|---|
| Esquema do emissor (ESP32-C3) | [Cirkit Designer](https://app.cirkitdesigner.com/project/3d904095-b91d-42ee-9add-d8b4836c9801) |
| Esquema do receptor (ESP32 + MAX98357A) | [Cirkit Designer](https://app.cirkitdesigner.com/project/2156e232-13ab-4fc5-9db4-8e5c1a3dcd44) |
| Protoboard do emissor (bancada) | [Cirkit Designer](https://app.cirkitdesigner.com/project/72666267-383a-4a75-a889-bee61d96ebec) — pronta e conferida |
| Protoboard do receptor (bancada) | [Cirkit Designer](https://app.cirkitdesigner.com/project/65147a35-de7c-4e76-9fec-e98f5b24b6bd) — conferida (ESP32 e MAX98357A ficam ao lado da placa) |
| Montagem furo a furo das duas placas | [`protoboard-campainha.html`](protoboard-campainha.html) (abrir no navegador) |
| Placas impressas, rascunho dos esquemas e do posicionamento (KiCad) | [`kicad/`](kicad/README.md) |

Os projetos do Cirkit ficam na conta do João. O plano grátis tem limite diário de edição.
As imagens abaixo são exportações do Cirkit (17 e 18/12/2026), em [`img/`](img/). Quando um desenho mudar no Cirkit, exportar de novo e substituir.

### Emissor — esquema

![Esquema do emissor (ESP32-C3)](img/emissor-esquema.png)

Inclui a parte final: USB-C de painel → TP5000 → bateria LiFePO4 no 3V3, além do divisor 100k/100k, os 2 × 470 µF, o botão, o buzzer e o LED. Na placa impressa entra também uma chave liga/desliga entre a bateria e o 3V3 (ver [`kicad/`](kicad/README.md)); o Cirkit não a mostra.

### Emissor — protoboard de bancada

<img src="img/emissor-protoboard.png" alt="Protoboard do emissor" width="420">

Na bancada o C3 é alimentado pelo USB do PC (sem bateria e sem TP5000). O botão fica ao lado da placa, com dois fios para o GPIO 4 e o GND.
A imagem acima usa a protoboard de 830; a página `protoboard-campainha.html` traz a versão da protoboard pequena (400 pontos, 30 linhas), com as mesmas ligações elétricas em outras linhas. Com a USB-C para cima, o pino 5V do C3 fica à direita (h1).

### Receptor — esquema

![Esquema do receptor (ESP32 + MAX98357A)](img/receptor-esquema.png)

### Receptor — protoboard de bancada

<img src="img/receptor-protoboard.png" alt="Protoboard do receptor" width="420">

No Cirkit, o ESP32 DevKit V1 e o MAX98357A ficam ao lado da protoboard, ligados por fios: os modelos dessas duas placas na biblioteca do Cirkit não encaixam nos furos. Na protoboard ficam o capacitor de 470 µF, o resistor de 330 Ω do anel e o potenciômetro. Trilho esquerdo = 5 V (VIN), trilho direito = 3,3 V; os dois trilhos + não são ligados entre si, só os de GND.
Ligações conferidas pela lista de nós do Cirkit em 18/12/2026.

> **Mudou em 26/12/2026:** a DevKit comprada tem as fileiras a 25,4 mm e, na protoboard, só sobra furo livre de um lado. Para usar
> só esse lado, o DIN do MAX98357A passou do GPIO 22 para o **GPIO 33** e o potenciômetro passou a ser alimentado pelo **GPIO 32**.
> Os desenhos do Cirkit (esquema e protoboard) ainda mostram a versão antiga: **siga a página `protoboard-campainha.html`**.

## Pinagem

### Emissor — ESP32-C3 SuperMini

| Pino | Ligação | Observação |
|---|---|---|
| 3V3 | + da bateria LiFePO4, capacitores, divisor | **Nunca** ligar a bateria no 5V |
| GND | − da bateria, botão, buzzer, LED | — |
| GPIO 4 | Botão (outro lado no GND) | Pull-up interno; acorda do deep sleep |
| GPIO 3 | LED via 330 Ω | — |
| GPIO 5 | Sinal do buzzer ativo | Módulo MH-FMD: apita em LOW, repouso em HIGH (`BUZZER_LIGA = LOW`). VCC em 3,3 V, nunca 5 V: com 5 V o HIGH de 3,3 V pode não silenciar |
| GPIO 1 | Meio do divisor 100k/100k | Lê metade da tensão da bateria |
| 5V | — | Livre (só usado pela USB na gravação) |

**Evitar:** GPIO 8 e GPIO 9 (pinos de boot; o 8 tem o LED da placa), GPIO 18/19 (USB).

### Receptor — ESP32 DevKit V1 (30 pinos)

| Pino | Ligação | Observação |
|---|---|---|
| VIN (5 V) | VIN do MAX98357A, 5 V do anel, capacitor 470 µF | Único trilho + usado na protoboard |
| GPIO 32 | Ponta do potenciômetro | Sempre em HIGH: alimenta o pot com 3,3 V |
| GPIO 25 | LRC do MAX98357A | — |
| GPIO 26 | BCLK do MAX98357A | — |
| GPIO 33 | DIN do MAX98357A | Era o GPIO 22 até 26/12/2026 |
| GPIO 27 | DIN do anel WS2812 via 330 Ω | — |
| GPIO 34 | Cursor do potenciômetro | Só entrada (ADC1) |

GAIN e SD do MAX98357A ficam soltos (ganho padrão de 9 dB, saída mistura L+R).

## Compras e orçamento

Orçamento do protótipo (1 emissor + 1 receptor), Mercado Livre, 16/12/2026: **R$ 518,02 com frete grátis**.
Cada receptor extra custa cerca de **R$ 159**.

- Planilha viva (Google Sheets): [Orçamento campainha inteligente (protótipo)](https://docs.google.com/spreadsheets/d/129dKPrOMj3umHWBPqjUYT-fdal2iGzmqzVNobxVsKYo/edit)
- Cópia em Excel (pode estar desatualizada em relação à planilha do Drive): [`orcamento-campainha.xlsx`](orcamento-campainha.xlsx)

Compra feita em 16/12/2026, 18 itens; entregas de 18/12 a 27/12.

## Cuidados

- **LiFePO4 só carrega até 3,6 V.** Carregador de 18650 comum (4,2 V, Li-ion) estraga a pilha. Conferir
  o TP5000 no modo LiFePO4 **antes** de ligar a bateria. "18650" é só o tamanho; a química vem escrita
  na pilha (IFR / LiFePO4 / 3,2 V).
- A bateria IFR18650 é de topo plano: conferir se a mola do suporte encosta firme no polo +.
- A porta USB-C do C3 **não** carrega a bateria. Tirar o USB do C3 antes de passar para a bateria.
- Capacitores eletrolíticos: faixa clara (−) no GND. Invertido, esquenta e pode estourar.
- Caixa do emissor: plástica (metal bloqueia o Wi-Fi), furo do buzzer virado para baixo, evitar carregar no sol do meio-dia.
