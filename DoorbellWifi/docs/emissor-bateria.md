# Bateria do emissor: conferir e dar a primeira carga

> **Situação (31/12/2026): emissor funcionando na bateria**, na protoboard: 5 de 5 toques entregues, com 3,4 V nos trilhos. Falta o programa que dorme
> entre os toques; sem ele, a bateria dura poucos dias. O conector USB-C de painel fica para depois.

## O carregador, conferido em 27/12/2026

Módulo TP5000 com USB-C, 30 x 15 mm, "3.6V/4.2V" no verso.

| O que | Resultado | Significado |
|---|---|---|
| Contatos "A" na frente | Abertos, sem solda | Modo de 3,6 V (LiFePO4). **Não pôr solda ali**: em outro módulo TP5000, isso passa para 4,2 V |
| Resistor R100 | 0,1 Ω | Carga de 1 A. Células LiFePO4 de 1500 mAh costumam aceitar até 1,5 A; conferir na etiqueta |
| Entrada (IN+ e IN-), com a fonte de 5 V | 5,3 V | Certo: o chip aceita de 4,5 a 9 V |
| Saída (B+ e B-), sem bateria | 3,54 V | Modo de 3,6 V. Se fosse o de 4,2 V, a saída ficaria bem mais alta |
| Luzes, sem bateria | Verde acesa, vermelha piscando | Anotado para comparar com a carga |

A primeira medida deu 0 V na saída porque não chegava energia (0,056 V na entrada). Com a fonte de 5 V do kit, funcionou. **Usar sempre essa fonte.**

## A bateria e o suporte, conferidos em 27/12/2026

| O que | Resultado |
|---|---|
| Etiqueta | BATRI LiFePO4, 3,2 V, 1500 mAh, 4,8 Wh |
| Polo + | Lado do **anel branco**. O lado todo liso é o - |
| Bateria sozinha | 3,333 V |
| Suporte | Fio vermelho no contato redondo (+), fio preto na mola (-), 14 cm cada |
| Nos fios, com a bateria no suporte | 3,339 V, polaridade certa |

## A solda no carregador, conferida em 27/12/2026

- Fio vermelho no B+ e preto no B-. Com a bateria no suporte, 3,339 V em B+ e B-, com a polaridade certa.
- **Erros corrigidos:** o B+ tinha pouca solda e foi reforçado; uma bolinha solta de solda estava encostada nos pinos do chip e foi retirada.
  Depois de soldar, escovar a placa e olhar uma foto ampliada **antes** de ligar a fonte.
- Continuidade sem problema. Com a fonte e sem a bateria, a saída deu **3,57 V**: liberado para a primeira carga.

## Antes de ligar: a bateria

- A etiqueta precisa dizer **LiFePO4** ou **IFR**, e **3,2 V**. Se disser 3,6 V, 3,7 V, ICR, INR ou NCR, **parar**: é outro tipo de bateria.
- Capa plástica inteira, sem amassado, ferrugem ou vazamento.
- Medir a bateria sozinha, com a ponta vermelha no polo **+** e a preta no **-**.
  **Os dois lados são planos e se confundem.** O **+** fica no lado do anel branco, junto do sulco da capa. Confirme pelo multímetro: com o
  vermelho no +, o número sai sem o sinal de menos. Marque o + na capa com caneta.

Tensão medida:

| Tensão | O que fazer |
|---|---|
| 3,0 a 3,4 V | Normal. Pode seguir |
| 2,5 a 3,0 V | Descarregada, mas aproveitável. Seguir, acompanhando mais de perto |
| Abaixo de 2,5 V | Não carregar antes de conversar |
| Acima de 3,65 V | Não carregar: provavelmente não é LiFePO4 |

**Nunca encostar um fio ou metal nos dois polos ao mesmo tempo**, e nunca soldar na própria bateria.

## Ligar o suporte ao carregador

Com a fonte **fora da tomada** e o suporte **sem bateria**:

1. Pôr a bateria no suporte, com os fios soltos e afastados, e medir nos fios. Com a ponta vermelha no fio vermelho, o valor deve ser **positivo**.
   Conferir também se a mola encosta firme nos dois polos planos. Se aparecer o sinal de menos, a bateria está ao contrário ou os fios estão trocados. Resolver antes de seguir.
2. **Tirar a bateria.** Soldar o fio **+** no **B+** e o fio **-** no **B-**.
3. Conferir com o multímetro em continuidade: B+ e B- não podem apitar sem parar entre si. Um apito curto pode ser só o capacitor.
4. Mandar foto da ligação e **esperar a conferência**.

## Primeira carga

Fazer numa superfície que não queime (piso ou azulejo), longe de papel e pano, a uns 20 a 30 °C. **Ficar por perto o tempo todo**: não foi verificado
se este módulo mede a temperatura da bateria, então quem protege é você.

1. Com a fonte desligada, pôr a bateria no suporte, com o **+ do lado certo**.
2. Medir entre B+ e B-: deve dar o mesmo valor da bateria, **positivo**. Se der negativo ou zero, tirar a bateria.
3. Ligar a fonte de 5 V no USB-C do módulo. Anotar as cores das luzes.
4. Nos primeiros 30 minutos, medir B+ e B- e encostar o dedo na bateria a cada 10 minutos. Depois, a cada 20.
5. Deve levar de 1h30 a 2h30. A luz muda quando termina.
6. **Desligar a fonte** e tirar a bateria. Depois de uma hora de descanso, medir: o normal é ficar entre 3,3 e 3,4 V.

**Desligar a fonte na hora se:**
- a tensão passar de **3,65 V**;
- a bateria ficar quente a ponto de incomodar o dedo (morna é normal; o limite dela é 45 °C). O carregador pode esquentar mais do que ela;
- houver cheiro, estalo, estufamento ou vazamento;
- passar de **3 horas** sem terminar.

Se a bateria estiver muito quente, estufada ou vazando, não pegar com a mão.

## Anotar

| Hora | Tensão entre B+ e B- | Bateria (fria, morna, quente) | Luzes |
|---|---|---|---|
| início | | | |

## Primeira tentativa de carga, 27/12/2026

Entrada 5,30 V, B+ e B- em 3,583 V, luz vermelha. Em poucos minutos a luz ficou **verde**, sem nada quente, e B+ e B- foram a 3,50 V.
Ou a bateria já estava quase cheia (tinha 3,34 V em repouso), ou há mau contato e o carregador parou cedo.

**Teste que separa os dois casos**, com a carga em andamento e a luz vermelha: medir entre o B+ e o metal do + da própria bateria, e depois entre o B- e
o metal do -. Até uns 0,05 V em cada lado, os contatos estão bons. Com 0,1 V ou mais, há mau contato naquele lado: desligar e conferir solda, fio e mola.

**Medido em 30/12/2026:** 0,055 V no lado + e 0,006 V no lado -. São contatos bons, se a luz estava vermelha na hora (a confirmar).

## Primeiro teste do emissor na bateria

**Só começar com:** os contatos aprovados no teste acima, a fonte do TP5000 desligada e a bateria **abaixo de 3,50 V** depois de descansar. O máximo do
C3 é 3,6 V. O USB-C do TP5000 é só entrada: não alimenta o emissor.

Não precisa regravar: o programa atual já funcionou no power bank. Ele ainda não dorme, então gasta a bateria em poucos dias: tirar a bateria depois do teste.

1. Tirar o **USB do C3** e deixá-lo longe. Tirar a **bateria do suporte**. A bateria será sempre a **última** a entrar e a **primeira** a sair.
2. Soldar um jumper no **B+** (vermelho) e outro no **B-** (preto), junto dos fios do suporte.
3. Na protoboard do emissor, ligar o do **B+ no trilho + da esquerda** (é o do 3V3) e o do **B- no trilho - da esquerda** (GND). **Nada no pino 5V.**
4. Conferir a continuidade entre os trilhos + e -: um bipe rápido é o capacitor; apito contínuo é curto, parar.
5. Pôr a bateria no suporte, com o + do lado do fio vermelho, e medir logo entre os trilhos: de 3,2 a 3,5 V, **sem sinal de menos**. Com o menos, ou
   se algo esquentar ou cheirar, tirar a bateria na hora.
6. Apertar o botão: 1 bipe, a campainha toca e 2 bipes, em menos de 1 s, como antes.
7. Na página do receptor, comparar a tensão da bateria com a do multímetro: diferença de até uns 0,1 V é normal.
8. Repetir 5 vezes, com uns 10 s entre os toques. Depois, tirar a bateria.

| Se acontecer | Pode ser |
|---|---|
| Nada, nem bipe | Bateria sem contato ou jumper no trilho errado |
| 1 bipe e depois nada, ou um bipe ao apertar e a placa recomeça | Tensão caindo no pico do Wi-Fi: mau contato no suporte |
| 1 bipe longo | O emissor não falou com o receptor: ver se ele está ligado |

**Resultado em 31/12/2026:** bateria com 3,48 V em repouso na véspera; 3,4 V nos trilhos com o emissor ligado; **5 de 5 toques chegaram ao receptor**.

**Para gravar programa depois:** bateria **fora** do suporte antes de ligar o USB do C3. O próximo passo é o programa que dorme entre os toques
(branch `emissor-bateria`); para desfazer, ver [Voltar para a versão que funciona](voltar-versao.md).

## Depois da carga

- Regras que valem sempre: bateria no **3V3** do ESP32-C3, nunca no 5V, e **nunca com o USB do C3 ligado ao mesmo tempo**.
- **Separar o C3 da bateria durante a carga:** o C3 aceita até 3,6 V, e o fim da carga fica nesse limite (3,6 V, com erro de 1%). Decidido em
  31/12/2026: a montagem definitiva terá uma chave liga/desliga na caixa, entre o B+ e o 3V3. Desligar para carregar. Na protoboard, enquanto
  não há chave, soltar os jumpers do B+ e do B- dos trilhos antes de carregar.

## Fontes

- Chip TP5000: [folha de dados, em tradução automática](https://pdf.voron.ua/files/pdf/Microshema/TP5000_auto_translated_.pdf)
- Células LiFePO4 18650 de 1500 mAh: [Power Sonic](https://cdn.power-sonic.com/documents/PSL-FP-IFR18650EC_Data_Sheet.pdf) e
  [Simpower](https://cdn.simpower.co.nz/wp-content/uploads/2021/05/LiFePO4-18650-1500mah.pdf). São exemplos: vale a etiqueta da bateria comprada.
- Contatos abertos = 3,6 V e soldados = 4,2 V, em outro módulo TP5000: [relato com medidas](https://budgetlightforum.com/node/63285)
