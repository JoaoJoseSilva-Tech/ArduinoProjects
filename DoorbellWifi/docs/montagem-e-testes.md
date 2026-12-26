# Montagem e testes de bancada

Roteiro para quando as peças chegarem. A montagem furo a furo está em
[`../hardware/protoboard-campainha.html`](../hardware/protoboard-campainha.html) e a pinagem em
[`../hardware/README.md`](../hardware/README.md).

## Antes de ligar o USB

1. Com tudo desligado, meça continuidade entre + e − de cada trilho: **não pode bipar**.
2. No receptor, nenhum pino D do ESP32 pode ter continuidade com o trilho + (5 V).
3. Capacitores com a faixa (−) no trilho azul.
4. Ligue primeiro só a placa, sem nada além dela, e veja se o PC reconhece a porta.

## Emissor (ESP32-C3), ainda pelo USB do PC

> Montado e aprovado em 26/12/2026. Passo a passo completo, com solda, tabela de fios, erros e resultados:
> [`emissor-montagem.md`](emissor-montagem.md).

<img src="../hardware/img/emissor-protoboard.png" alt="Protoboard do emissor" width="360">

A imagem é a versão na protoboard de 830. Na pequena (400 pontos), siga o guia furo a furo.

Nos primeiros testes a bateria, o TP5000 e o conector de painel ficam de fora: o C3 é alimentado pelo USB.

```powershell
cd "$HOME\Documents\Claude\ArduinoProjects\DoorbellWifi"
py -m platformio run -d firmware/emissor -t upload
py -m platformio device monitor -b 115200
```

O que deve acontecer:
- (gravar com `-e teste_bancada`; sem isso, vai o programa principal)
- O LED pisca 3 vezes e o buzzer dá 1 bipe.
- A cada 2 s aparece `bateria: ~3300 mV` (pelo USB ele lê o 3,3 V da placa).
- Apertando o botão: LED acende e 2 bipes rápidos.

O buzzer comprado (MH-FMD) apita em LOW e o código já está assim. Se usar outro módulo e ele apitar sem parar, troque `BUZZER_LIGA` para `HIGH` em `firmware/emissor/src/main.cpp`.
Se a gravação falhar, segure o botão **BOOT** da placa, aperte e solte **RESET**, solte o BOOT e grave de novo.

## Receptor (ESP32 DevKit)

Passo a passo e tabela de fios: [`receptor-montagem.md`](receptor-montagem.md). Desenho: [`../hardware/protoboard-campainha.html`](../hardware/protoboard-campainha.html). O esquema do Cirkit ainda mostra
os pinos antigos (DIN no GPIO 22 e potenciômetro no 3V3); hoje são GPIO 33 e GPIO 32.

```powershell
py -m platformio run -d firmware/receptor -e teste_bancada -t upload
py -m platformio device monitor -b 115200
```

O que deve acontecer:
- Uma luz azul gira no anel.
- A cada 5 s toca um "dim-dom" no alto-falante e aparece `volume: NN%`.
- Girando o potenciômetro, o volume muda no toque seguinte.

Para gravar o receptor, a fonte de 5 V/2 A sai e entra o cabo de dados do PC (a placa só tem uma USB-C).
Com o anel no brilho de teste (60/255), a USB do PC dá conta.

## Passando o emissor para a bateria

1. Tire o USB do C3.
2. Confira o TP5000 no modo LiFePO4 (3,6 V) com o multímetro na saída, sem bateria.
3. Bateria + no **3V3**, − no GND. Nunca no 5V.
4. O monitor serial não funciona sem USB; o teste é pelo LED, pelos bipes e, depois, pelas mensagens MQTT.
