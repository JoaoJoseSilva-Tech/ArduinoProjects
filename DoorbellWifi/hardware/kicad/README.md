# Placas impressas da campainha (KiCad)

Rascunho 0.1, de 27/12/2026: **esquemas** e **estudo de posicionamento** das peças. Ainda não há trilhas nem Gerber. **Não encomendar.**

| Placa | Abrir no KiCad | Ver sem o KiCad |
|---|---|---|
| Emissor (portão) | `emissor/emissor.kicad_pro` | [`emissor.pdf`](emissor/emissor.pdf) |
| Receptor (casa) | `receptor/receptor.kicad_pro` | [`receptor.pdf`](receptor/receptor.pdf) |

[`posicionamento.pdf`](posicionamento.pdf): página 1, onde cada peça fica; página 2, molde em tamanho real para imprimir em 100%.

[`conjunto.pdf`](conjunto.pdf): caixa inteira, com bateria e peças de fora, em proporção. Espaço interno estimado: emissor com a
bateria ao lado 99 x 57 x 30 mm, com a bateria embaixo 99 x 33 x 52 mm; receptor 138 x 83 x 36 mm.

`campainha.pretty` traz os encaixes (footprints) dos módulos e `campainha.kicad_sym` traz os símbolos dos módulos e conectores, usados pelos dois projetos.

## O que é provisório

- **Emissor:** bateria, TP5000, USB-C de painel e **JP1**. O JP1 é novo, não existe na protoboard: um jumper que separa a
  bateria do 3V3 antes de ligar o USB do C3.
- **Receptor:** MAX98357A e alto-falante. O volume pode exigir outro amplificador.

O resto repete as ligações da protoboard testada em 26/12/2026.

## Decidido

- **Botão, LED e buzzer do emissor ficam na caixa** (João, 27/12/2026), ligados à placa por fios nos conectores J1, J2 e J3.
  A posição da placa dentro da caixa fica livre.
- **Bateria do emissor ao lado da placa**, opção A do `conjunto.pdf` (João, 27/12/2026): sobra espaço para os fios, a bateria fica
  longe da antena e do calor do carregador. Suporte medido por ele: 75 x 20 mm, 20 mm de altura com a bateria.

## Posicionamento

| Placa | Tamanho | Observação |
|---|---|---|
| Emissor | 62 x 27 mm | Sem furos de parafuso: ficaria em trilhos na caixa. Bateria fora da placa |
| Receptor | 51,6 x 49 mm | O ESP32 passa 6,4 mm da borda, com a antena para fora. 4 furos M2,5 |

- O que economiza espaço: os ESP32 vão em soquetes e os resistores ficam deitados embaixo deles.
- Os capacitores ficam perto da alimentação e as antenas ficam sem cobre embaixo.
- Os conectores são só furos de 2,54 mm: aceitam barra de pinos ou fio soldado.

**Medidas usadas**

| Peça | Medida | De onde veio |
|---|---|---|
| ESP32 DevKit | 30 x 55 mm, 2 x 15 pinos, fileiras a 25,4 mm | João mediu (5,5 x 3 cm e 2,5 cm); 25,4 confirmado na protoboard |
| ESP32-C3 SuperMini | 18 x 22,52 mm, fileiras a 15,24 mm | Contorno publicado; fileiras confirmadas na protoboard |
| MAX98357A | 19,4 x 17,8 mm | Estimada por foto |
| Capacitor 470 µF | 12,5 mm de diâmetro, pernas a 5 mm | Estimada por foto |
| TP5000 | 28 x 17 mm | **Reserva, sem medida.** A posição dos furos também é provisória |

A distância do primeiro pino até a ponta de cada módulo também é estimada: conferir com o molde.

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
