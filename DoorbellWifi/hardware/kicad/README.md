# Placas impressas da campainha (KiCad)

Rascunho 0.1, de 27/12/2026: só os **esquemas**. Ainda não há desenho de placa nem Gerber. **Não encomendar.**

| Placa | Abrir no KiCad | Ver sem o KiCad |
|---|---|---|
| Emissor (portão) | `emissor/emissor.kicad_pro` | [`emissor.pdf`](emissor/emissor.pdf) |
| Receptor (casa) | `receptor/receptor.kicad_pro` | [`receptor.pdf`](receptor/receptor.pdf) |

`campainha.kicad_sym` traz os símbolos dos módulos e conectores, usados pelos dois projetos.

## O que é provisório

- **Emissor:** bateria, TP5000, USB-C de painel e **JP1**. O JP1 é novo, não existe na protoboard: um jumper que separa a
  bateria do 3V3 antes de ligar o USB do C3.
- **Receptor:** MAX98357A e alto-falante. O volume pode exigir outro amplificador.

O resto repete as ligações da protoboard testada em 26/12/2026.

## Decidido

- **Botão, LED e buzzer do emissor ficam na caixa** (João, 27/12/2026), ligados à placa por fios nos conectores J1, J2 e J3.
  A posição da placa dentro da caixa fica livre.

## Conferência

- A lista de ligações exportada dos dois esquemas foi comparada com `docs/emissor-montagem.md`, `docs/receptor-montagem.md`
  e os `placa_*.h`: igual em todas as ligações testadas.
- Feito com o KiCad 7. Versões mais novas abrem e pedem para converter ao salvar.
- **Falta:** rodar a verificação elétrica (ERC) do KiCad: Inspecionar > Verificador de regras elétricas.

## Próximos passos

1. Testar bateria, TP5000 e deep sleep; decidir amplificador e alto-falante.
2. Medir os módulos e conectores e escolher o encaixe (footprint) de cada peça.
3. Desenhar as placas, imprimir em papel no tamanho real e encaixar as peças.
4. Exportar Gerber + furação em .zip e pedir preço.
