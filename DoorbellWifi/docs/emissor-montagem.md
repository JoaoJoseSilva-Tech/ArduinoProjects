# Emissor na protoboard: como foi montado e como refazer

Registro da montagem de bancada feita em 26/12/2026, que passou em todos os testes pelo USB.
Serve para refazer o emissor do zero. O desenho furo a furo está em
[`../hardware/protoboard-campainha.html`](../hardware/protoboard-campainha.html) (abrir no navegador).

<img src="../hardware/img/emissor-montado-foto.jpg" alt="Emissor montado na protoboard de 400 pontos" width="420">

*Foto tirada antes do último fio (linha 7 → e26), que não aparece.*

## O que usar

- Protoboard de 400 pontos (30 linhas) e jumpers
- ESP32-C3 SuperMini + 2 barras de 8 pinos
- Botão táctil de 4 pernas
- Módulo buzzer ativo MH-FMD (apita com sinal em LOW)
- LED vermelho 5 mm
- 1 resistor de 330 Ω e 2 de 100 kΩ
- 2 capacitores eletrolíticos de 470 µF / 35 V
- Ferro de solda, estanho fino, multímetro e cabo USB-C **com dados**

Bateria, TP5000 e conector USB-C de painel ficam fora nesta etapa.

| Resistor | Faixas de cor |
|---|---|
| 330 Ω | laranja, laranja, **marrom**, dourado |
| 100 kΩ | marrom, preto, **amarelo**, dourado |
| 10 kΩ (não usar aqui) | marrom, preto, **laranja**, dourado |
| 33 Ω (não usar aqui) | laranja, laranja, **preto**, dourado |

Marrom e preto se confundem: na dúvida, meça com o multímetro antes de montar.

## 1. Soldar os pinos do C3

1. Use a protoboard como gabarito: as barras entram com o lado comprido para baixo, nas colunas **d** e **h**, linhas 1 a 8.
2. Encaixe o C3 por cima, componentes para cima, USB-C para fora. O **5V fica em h1 (direita)** e o GPIO5 em d1 (esquerda).
3. Solde primeiro dois cantos opostos, confira se a placa está reta e faça o resto. Cerca de 350 °C, 1 a 2 s por pino, no máximo 4 s para não derreter a protoboard.
4. O ponto bom é um cone brilhante. Bolinha é excesso de estanho: retire e reaqueça. Limpe respingos.
5. Meça continuidade entre pinos vizinhos: **não pode apitar**, principalmente 5V–GND e GND–3V3.

O emissor usa **GND, 3V3, GPIO1, GPIO3, GPIO4 e GPIO5**. Esses precisam estar soldados; pino só encaixado dá mau contato.

## 2. Testar a placa sozinha

Antes de montar as peças, ligue só o C3 no PC, veja se aparece uma porta COM (aqui foi a **COM6**; pode mudar) e grave o
programa de teste (comandos no item 5). Assim, se algo falhar depois, o problema está na montagem.
Sem o divisor, a leitura da bateria é um número qualquer: ignore.

## 3. Montar, com o USB desligado

Os números impressos na protoboard ficam um pouco desalinhados dos furos: conte as linhas a partir da 1.
Só os trilhos da **esquerda** são usados.

**Peças**

| Peça | Furos |
|---|---|
| ESP32-C3 | colunas d e h, linhas 1–8 |
| Botão | e12, e14, f12, f14 (sobre o canal central) |
| Buzzer | VCC em j20, I/O em j21, GND em j22; frente (letras) virada para a esquerda |
| LED | perna longa em a22, perna curta no trilho − |
| 330 Ω | b16 a b22 |
| 100 kΩ (de cima) | trilho + a b26 |
| 100 kΩ (de baixo) | c26 a c30 |
| 2 × 470 µF | entre os trilhos + e −, perto das linhas 12 e 18; **faixa clara no −** |

**Fios**

| # | De | Para | Função |
|---|---|---|---|
| 1 | i2 (GND) | trilho − | alimentação |
| 2 | i3 (3V3) | trilho + | alimentação |
| 3 | j5 (GPIO3) | e16 | LED |
| 4 | j4 (GPIO4) | j12 | botão |
| 5 | trilho − | a14 | botão no GND, na diagonal do fio 4 |
| 6 | trilho + | f20 | VCC do buzzer |
| 7 | a1 (GPIO5) | f21 | sinal do buzzer |
| 8 | trilho − | f22 | GND do buzzer |
| 9 | trilho − | a30 | GND do divisor |
| 10 | i7 ou j7 (GPIO1) | e26 | leitura da bateria |

Nada vai na linha 1 do lado direito, que é o 5V.

## 4. Conferir antes de ligar

- Continuidade entre os trilhos + e − da esquerda: **silêncio**. Um bipe rápido pode ser o capacitor carregando; contínuo é curto.
- VCC do buzzer na linha do + e GND na linha do −.
- Faixa clara dos dois capacitores no trilho −.

**Erros que apareceram na montagem**

| Erro | Consequência |
|---|---|
| Fio do GND do buzzer na linha 20 | Curto entre + e − |
| Fio do botão na linha 13 | Botão não responde (as pernas estão em 12 e 14) |
| 330 Ω em b15 | LED não acende (o fio chega na linha 16) |
| Trocar 100 kΩ por 10 kΩ | Gasta dez vezes mais bateria no divisor |
| Pino do C3 sem solda | Mau contato, falhas intermitentes |
| Buzzer virado ao contrário | VCC e GND invertidos |

## 5. Gravar e testar

```powershell
cd "$HOME\Documents\Claude\ArduinoProjects\DoorbellWifi"
py -m platformio run -d firmware/emissor -t upload
py -m platformio device monitor -b 115200
```

O Monitor Serial do Arduino IDE precisa estar fechado, senão ocupa a porta COM.

| Teste | Esperado | Resultado em 26/12/2026 |
|---|---|---|
| Ao ligar | LED pisca 3 vezes, 1 bipe | Gravou e o apito contínuo do programa antigo parou |
| Apertar o botão | LED acende e 2 bipes, uma linha `botão apertado` por toque | 3 toques registrados, LED e 2 bipes em cada um |
| Leitura da bateria pelo USB | Perto de 3300 mV, estável | 3234 a 3236 mV em 30 leituras |

Buzzer apitando sem parar: o programa está com a lógica invertida. O MH-FMD (`低电平触发` na placa = acionado em nível baixo)
pede `BUZZER_LIGA = LOW`, como já está no código.

**Ainda não testado:** funcionamento com a bateria, consumo, deep sleep e Wi-Fi.
Também falta anotar o valor medido do resistor do LED: pelas fotos, a terceira faixa é escura (marrom = 330 Ω; preto = 33 Ω).

## Por que cada peça está ali

- **330 Ω no LED: limita a corrente.** O pino dá 3,3 V e o LED vermelho usa uns 2 V. Sobra 1,3 V: 1,3 ÷ 330 ≈ 4 mA, seguro.
  Com 33 Ω seriam uns 39 mA, demais para o pino.
- **2 × 100 kΩ: dividem a tensão da bateria pela metade.** A bateria chega a uns 3,6 V, mais do que o ESP32 mede bem. Ele lê
  metade no GPIO1 e o código multiplica por 2. O valor é alto porque o divisor fica sempre ligado: gasta só 0,018 mA
  (com 2 × 1 kΩ seriam 1,8 mA).
- **2 × 470 µF: reserva rápida de energia.** O Wi-Fi puxa picos de uns 300 mA; sem reserva, a tensão pode cair e a placa
  reiniciar. Em paralelo, os valores somam: 940 µF. Fazem mais diferença na bateria do que no USB.
- **Botão entre GPIO4 e GND:** o pino fica em HIGH por um resistor interno (pull-up) e vai a LOW ao apertar.
  Usar pernas em diagonal funciona em qualquer orientação do botão.
