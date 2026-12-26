# Receptor na protoboard: como foi montado e como refazer

Registro da montagem de bancada iniciada em 26/12/2026. O desenho furo a furo está em
[`../hardware/protoboard-campainha.html`](../hardware/protoboard-campainha.html) (abrir no navegador).

> **Situação em 26/12/2026:** montado e gravado. **Som, anel e volume funcionando.** O volume melhorou com os toques novos; falta testar com o falante numa caixa (item 6).

<img src="../hardware/img/receptor-montado-foto.jpg" alt="Receptor montado na protoboard de 830 pontos" width="420">

*Montagem completa. Os dois fios brancos são os do potenciômetro (D32 e D34).*

## O que usar

- Protoboard de 830 pontos e jumpers
- ESP32 DevKit V1 de 30 pinos, USB-C, já com os pinos soldados
- Amplificador MAX98357A + barra de 7 pinos + borne verde
- Alto-falante de 4 Ω / 3 W
- Anel WS2812 de 12 LEDs (WCMCU-2812B-12)
- Potenciômetro de 10 kΩ (B10K)
- 1 resistor de 330 Ω e 1 capacitor de 470 µF / 35 V
- Ferro de solda, multímetro e cabo USB-C **com dados**

## 1. Soldar

| Peça | O que soldar | Conferência em 26/12/2026 |
|---|---|---|
| MAX98357A | 7 pinos e o borne verde | Sem continuidade entre vizinhos; continuidade da ponta do pino até a solda |
| Anel | 5V (vermelho), GND (azul) e **DI** (amarelo); DO fica sem fio | Testado pelo Joao no multímetro |
| Alto-falante | 2 fios | 4 Ω |

No verso do anel, os contatos vêm na ordem DO, GND, 5V, DI. Na saída (DO) o anel não acende.

**Pendência aceita:** a solda do BCLK não parece ter grudado no anel dourado da placa, e a do GND ficou com uma ponta comprida.
O Joao decidiu retocar só se precisar. A medida "ponta do pino até a solda" não garante o contato com a placa.
**Se não sair som, comece pelo BCLK.**

## 2. Encaixar as peças, com o USB desligado

Os números impressos ficam um pouco desalinhados dos furos: conte as linhas a partir da 1.

| Peça | Furos |
|---|---|
| ESP32 | colunas **a** e **i**, linhas 1–15, USB-C para cima; **VIN em i1** |
| MAX98357A | coluna f, linhas 20–26: VIN, GND, SD, GAIN, DIN, BCLK, LRC |
| Alto-falante | no borne: + do lado do VIN, − do lado do LRC |
| 330 Ω (medido: 328 Ω) | h31 a h34 |
| Anel | DI em j34, 5V no trilho +, GND no trilho − |
| 470 µF | entre os trilhos + e − da direita, perto da linha 36; **faixa clara no −** |
| Potenciômetro | pernas em **f41, f43 e f45** |

As fileiras deste ESP32 ficam a 25,4 mm uma da outra: só sobra furo livre na coluna j. Por isso todos os fios saem do lado direito.

## 3. Os 11 fios

Só os trilhos da **direita** são usados: + é o de dentro (vermelho), − é o de fora (azul). O + tem **5 V**: nenhum pino D do ESP32 pode encostar nele.

| # | De | Para | Função |
|---|---|---|---|
| 1 | j1 (VIN) | trilho + | alimentação 5 V |
| 2 | j2 (GND) | trilho − | alimentação |
| 3 | trilho + | j20 | VIN do amplificador |
| 4 | trilho − | j21 | GND do amplificador |
| 5 | j9 (D33) | j24 | DIN (som) |
| 6 | j7 (D26) | j25 | BCLK (som) |
| 7 | j8 (D25) | j26 | LRC (som) |
| 8 | j6 (D27) | j31 | dados do anel, pelo resistor |
| 9 | j10 (D32) | j41 | 3,3 V do potenciômetro |
| 10 | j12 (D34) | j43 | leitura do volume (perna do meio) |
| 11 | trilho − | j45 | GND do potenciômetro |

SD (linha 22) e GAIN (linha 23) ficam soltos. O botão sai invertido nesta ligação; o programa corrige, então não troque os fios.

## 4. Conferir antes de ligar

- Continuidade entre os trilhos + e − da direita: **não pode apitar**. Um bipe rápido pode ser o capacitor carregando; contínuo é curto.
- Trilho + com j6, j7, j8, j9, j10 e j12: **silêncio** em todos.
- Faixa clara do capacitor no trilho −.
- Pernas do resistor e pontas dos fios bem no fundo do furo.

**Problemas que apareceram na montagem**

| Sintoma | Causa e solução |
|---|---|
| Anel todo apagado, com 5 V medidos nele | Mau contato do resistor de 330 Ω na protoboard. Reencaixar resolveu |
| D27 e resistor em linhas diferentes (30 e 31) | O sinal não chega ao anel. Os dois precisam estar na mesma linha |
| PC não cria porta COM para a placa | Falta o driver do chip USB (item 5) |
| Volume lido em 0%, sem som | Botão no mínimo ou mau contato nos fios de j41, j43 ou j45 |

## 5. Gravar e testar

**Driver (uma vez por PC):** o chip USB desta placa é o CP2102, e o Windows não trazia o driver.

1. Baixe o **CP210x Universal Windows Driver** na [Silicon Labs](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers?tab=downloads) e extraia o .zip.
2. Com acesso de administrador, clique com o botão direito em `silabser.inf` e escolha **Instalar**.
3. Tire e recoloque o cabo. Deve aparecer uma porta "Silicon Labs CP210x" (aqui, **COM7**, driver 11.6.0.420; a porta pode mudar).

O emissor não precisa disso: o ESP32-C3 tem USB próprio.

```powershell
cd "$HOME\Documents\Claude\ArduinoProjects\DoorbellWifi"
py -m platformio run -d firmware/receptor -e teste_bancada -t upload
py -m platformio device monitor -b 115200
```

| Teste | Esperado | Resultado |
|---|---|---|
| Anel | Luz azul girando pelos 12 LEDs | Funcionou depois de reencaixar o resistor; 5 V medidos no anel |
| Som | "Dim-dom" a cada 5 s | Funcionou; sem erro de I2S, queda de energia ou reinício na serial |
| Volume | `volume: NN%` muda ao girar, e o toque seguinte acompanha | Estável: 18 a 19% em 30 leituras com o botão parado no meio. Sai invertido e fora de proporção; corrigido no programa |

Com o potenciômetro no mínimo o toque fica mudo: gire para o meio antes de concluir que não há som.
O programa de teste usa no máximo uns 37% da amplitude, para poupar a USB do PC. Então o "dim-dom" em 100% ainda não é o volume
máximo do alto-falante.

**Anel apagado?** Há um teste só dele, com os 12 LEDs em vermelho, verde e azul: troque `-e teste_bancada` por `-e teste_anel` no comando de gravar.
Compila, mas ainda não foi usado na placa. Sem o `-e`, grava o programa principal, com a página de Wi-Fi ([`pagina-wifi.md`](pagina-wifi.md)).

## 6. Volume: o que foi testado e o que falta

Teste de 26/12/2026 na fonte de 5 V/2 A, com o "dim-dom" em 79% da amplitude (cerca de 2 W de pico no falante): não rachou e a placa
não reiniciou, mas o Joao achou **baixo para um idoso ouvir**.

O que já se sabe:
- **O amplificador está perto do limite.** Em 5 V e 4 Ω, a [ficha do MAX98357A](https://www.analog.com/en/products/max98357a.html) dá 2,5 W com 1% de distorção e 3,2 W com 10%.
- **Ligar o pino GAIN não ajuda.** Solto (9 dB), o sinal cheio já pede os 3,2 W. Mais ganho só distorce e pode passar dos 3 W do falante.

O que tentar, nesta ordem:

| Opção | Ganho esperado (estimativa) |
|---|---|
| Toque mais "cheio" e sem sumir (`-e teste_toques`) | 4 a 8 dB sobre o "dim-dom" antigo, calculado |
| Caixa fechada atrás do falante; solto na mesa, a parte de trás cancela a da frente | a medir |
| Segundo MAX98357A com outro falante igual, na mesma fonte | 3 a 6 dB |
| Conversor PCM5102A + amplificador TPA3118 + fonte de 12 V + falante de 8 Ω e 10 W ou mais | uns 5 dB, mais o que o falante render |

**Resultado em 26/12/2026:** o Joao gostou dos 4 toques na fonte e pediu para manter todos, com a escolha na página
([`pagina-wifi.md`](pagina-wifi.md)). O padrão é o telefone, o mais forte. Ainda falta testar com o falante numa caixa.

**Teste dos toques** (`-e teste_toques`): 4 toques em sequência, azul (dim-dom cheio), verde (bipes), amarelo (dois tons) e roxo
(telefone). Usar com a fonte de 5 V/2 A. Ele liga travado em silêncio, com um ponto branco girando, até o botão passar pelo mudo.
