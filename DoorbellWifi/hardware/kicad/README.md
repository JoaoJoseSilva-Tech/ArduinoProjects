# Placas impressas da campainha (KiCad)

Rascunho, emissor 0.4 (31/12/2026) e receptor 0.2 (27/12/2026): **esquemas** e **estudo de posicionamento** das peças. Ainda não há trilhas nem Gerber. **Não encomendar.**

| Placa | Abrir no KiCad | Ver sem o KiCad |
|---|---|---|
| Emissor (portão) | `emissor/emissor.kicad_pro` | [`emissor.pdf`](emissor/emissor.pdf) |
| Receptor (casa) | `receptor/receptor.kicad_pro` | [`receptor.pdf`](receptor/receptor.pdf) |

[`posicionamento.pdf`](posicionamento.pdf): página 1, onde cada peça fica; página 2, molde em tamanho real para imprimir em 100%.

A placa dentro da caixa, com bateria e peças de fora, está no [modelo das caixas](../caixas/README.md).

`campainha.pretty` traz os encaixes (footprints) dos módulos e `campainha.kicad_sym` traz os símbolos dos módulos e conectores, usados pelos dois projetos.

## O que é provisório

- **Emissor:** USB-C de painel e **chave liga/desliga**, ainda sem teste. Bateria e TP5000 já funcionaram na protoboard em 31/12/2026.
- **Receptor:** MAX98357A e alto-falante. O volume pode exigir outro amplificador.

O resto repete as ligações da protoboard testada em 26/12/2026.

## Decidido

- **Botão, LED e buzzer do emissor ficam na caixa** (João, 27/12/2026), ligados à placa por fios nos conectores J1, J2 e J3.
- **Bateria do emissor ao lado da placa**, (João, 27/12/2026): sobra espaço para os fios, a bateria fica
  longe da antena e do calor do carregador. Suporte medido por ele: 75 x 20 mm, 20 mm de altura com a bateria.

- **Chave liga/desliga no emissor** (João, 31/12/2026): fica na caixa, ligada por dois fios ao conector **J6**, que tomou o lugar do
  jumper JP1 (mesmos furos, mesma função). Ver [Carga da bateria](#carga-da-bateria).

## Posicionamento

| Placa | Tamanho | Observação |
|---|---|---|
| Emissor | 61,4 x 31 mm | Sem furos: presa por garra embaixo e parafuso na borda de cima. Bateria fora da placa |
| Receptor | 51,6 x 49 mm | O ESP32 passa 6,4 mm da borda, com a antena para fora. 4 furos M2,5 |

- O que economiza espaço: os ESP32 vão em soquetes e os resistores ficam deitados embaixo deles.
- Os capacitores ficam **deitados**: em pé, com 25 mm, seriam a peça mais alta. As antenas ficam sem cobre embaixo.
- O MAX98357A é soldado direto na placa, sem soquete, para não passar da altura do ESP32.
- **Emissor, rev. 0.4:** na caixa, a placa fica em pé, com a borda dos conectores para baixo, porque botão, LED, buzzer, chave, USB-C e fios
  da bateria chegam por baixo. Da esquerda para a direita, visto de frente: buzzer (J3), botão (J1), LED (J2) e chave (J6) na borda;
  bateria (J5) e USB-C (J4) logo acima. A antena fica do lado oposto ao da bateria.
- **Apoios da caixa:** não podem encostar nas soldas. Ver as faixas livres em [Apoios](#apoios-da-placa-do-emissor).
- Os conectores são só furos de 2,54 mm: aceitam barra de pinos ou fio soldado.

**Medidas usadas**

| Peça | Medida | De onde veio |
|---|---|---|
| ESP32 DevKit | 30 x 55 mm, 2 x 15 pinos, fileiras a 25,4 mm | João mediu (5,5 x 3 cm e 2,5 cm); 25,4 confirmado na protoboard |
| ESP32-C3 SuperMini | 18 x 22,52 mm, fileiras a 15,24 mm | Contorno publicado; fileiras confirmadas na protoboard |
| MAX98357A | 19,4 x 17,8 mm | Estimada por foto |
| Capacitor 470 µF | 10 x 25 mm, pernas a 5 mm | João mediu o corpo; pernas a conferir |
| TP5000 | 30 x 15 mm | João mediu; **furos estimados por foto**. A USB-C dele passa uns 2 mm da borda |
| Buzzer | 35 x 15 mm | João mediu |
| Alto-falante | 75 mm de diâmetro, 25 mm de profundidade | João mediu |
| USB-C de painel | furo de 11 mm | Confirmado pelo João na peça de teste impressa (31/12/2026); com a régua ele tinha medido 10 mm. Redondo, com porca e tampa de borracha, fios vermelho e preto e plugue branco de 2 vias (foto do João, 27/12/2026) |

A distância do primeiro pino até a ponta de cada módulo também é estimada: conferir com o molde.

### Apoios da placa do emissor

Faixas de 3 mm nas duas bordas compridas, sem solda por baixo, medidas a partir da borda de baixo (a dos conectores):

| Borda | Livre |
|---|---|
| Lado da bateria | 26 a 34,5 mm; 58 a 61,4 mm |
| Lado da antena | 0 a 3,9 mm; 7 a 19 mm; 26 a 35 mm; 38,5 a 61,4 mm |

Os furos do TP5000 (22,9 a 38,1 mm) ainda são estimados.

**Reservado para a caixa** (modelo de 31/12/2026), sem solda nem peça por baixo ao desenhar as trilhas: lado da bateria, 28 a 33 e 58 a 61,4 mm;
lado da antena, 28 a 33 e 56,4 a 61,4 mm; e o primeiro 1 mm da borda de baixo, nos dois lados da placa, onde ficam as garras.

**Plugue do USB-C de painel (pendente):** o J4 tem hoje 2 furos a 2,54 mm. A ideia é trocá-lo pelo encaixe do plugue que já veio
nos fios. Falta medir a distância entre os dois contatos (passo) e conferir a polaridade do plugue antes de definir a posição do + e do GND.

## Carga da bateria

- TP5000 medido pelo João em 27/12/2026, sem bateria: 5,3 V na entrada e **3,54 V na saída**. Está no modo de 3,6 V (LiFePO4)
  com o jumper "A" aberto. **Manter o "A" sem solda.**
- O fim da carga (3,6 V, com erro de 1%) fica no limite do 3V3 do ESP32-C3. Por isso a **chave** (J6) fica entre o B+ e o 3V3:
  desligada, corta a bateria de tudo o que usa o 3V3 (C3, buzzer, capacitores e leitura da bateria). A bateria segue ligada direto ao TP5000.
- **Desligar a chave antes de carregar e antes de ligar o USB do C3.** Ela não faz isso sozinha: com a chave ligada, não há proteção.
- Com a chave desligada, a campainha não toca. Ligar de novo depois da carga.
- A chave pode ser de dois terminais, simples. Modelo ainda não escolhido. Ver [`emissor-bateria.md`](../../docs/emissor-bateria.md).

## Conferência

- A lista de ligações exportada dos dois esquemas foi comparada com `docs/emissor-montagem.md`, `docs/receptor-montagem.md`
  e os `placa_*.h`: igual em todas as ligações testadas.
- Feito com o KiCad 7. Versões mais novas abrem e pedem para converter ao salvar.
- Na placa, a verificação de regras (DRC) não achou peças sobrepostas. Acusa as ligações ainda sem trilha e textos por cima de contornos.
- **Falta:** rodar a verificação elétrica (ERC) do KiCad: Inspecionar > Verificador de regras elétricas.

## Próximos passos

1. Testar bateria, TP5000 e deep sleep; decidir amplificador e alto-falante.
2. Imprimir o molde em tamanho real, apoiar as peças e corrigir as medidas.
3. Desenhar as trilhas.
4. Exportar Gerber + furação em .zip e pedir preço.
