# Bateria do emissor: conferir e dar a primeira carga

> **Situação (27/12/2026):** carregador TP5000 conferido sem bateria. bateria e suporte também conferidos. **Primeira carga ainda não feita.** O conector
> USB-C de painel fica para depois: a primeira carga usa o USB-C do próprio módulo. O emissor **não** entra nesta etapa: aqui são só o carregador, o suporte e a bateria.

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

## Depois da carga

- Ligar no emissor é **outra etapa**: bateria no **3V3** do ESP32-C3, nunca no 5V, e **nunca com o USB do C3 ligado ao mesmo tempo**.
- **A decidir antes disso:** o C3 aceita até 3,6 V, e o fim da carga fica nesse limite (3,6 V, com erro de 1%). Talvez seja melhor separar o C3 da
  bateria durante a carga, com uma chave ou jumper.

## Fontes

- Chip TP5000: [folha de dados, em tradução automática](https://pdf.voron.ua/files/pdf/Microshema/TP5000_auto_translated_.pdf)
- Células LiFePO4 18650 de 1500 mAh: [Power Sonic](https://cdn.power-sonic.com/documents/PSL-FP-IFR18650EC_Data_Sheet.pdf) e
  [Simpower](https://cdn.simpower.co.nz/wp-content/uploads/2021/05/LiFePO4-18650-1500mah.pdf). São exemplos: vale a etiqueta da bateria comprada.
- Contatos abertos = 3,6 V e soldados = 4,2 V, em outro módulo TP5000: [relato com medidas](https://budgetlightforum.com/node/63285)
