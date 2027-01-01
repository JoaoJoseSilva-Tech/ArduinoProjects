# Caixas 3D do emissor e do receptor

> **Situação (31/12/2026): caixas só na tela, ainda não impressas.** A peça de teste do furo já foi impressa: **11 mm** serviu. As caixas esperam a
> confirmação das medidas abaixo.

| Arquivo | O quê |
|---|---|
| `1-teste-furo-usb-c.3mf` | Peça de teste com furos de 10 a 13 mm, para achar o certo do conector USB-C de painel |
| `modelo/` | Cópia de segurança do modelo editável "Caixas da campainha" (versão de 31/12/2026, furo do USB-C em 11 mm, lugar da chave liga/desliga e apoios para a placa do emissor rev. 0.4) |

- `modelo/` está no formato do editor 3D do Claude, onde fica o original (privado, na conta do João). Os `*.part.txt` são as peças, com as medidas
  no começo de cada um; os `*.asm.txt` são os conjuntos. **O Bambu Studio não abre esses arquivos**: as caixas ainda precisam ser exportadas em `.3mf`.
- Mudou o modelo no editor: copiar os arquivos de novo para cá, no mesmo commit da mudança.
- **Emissor:** 66 × 144 × 38 mm, em PETG, porque o sol amolece o PLA. **Receptor:** 156 × 96 × 46 mm, em PLA.
- **USB-C de painel:** furo de 11 mm na parede de 3,4 mm de baixo, com a porca por dentro. Montar com a tira da tampinha de borracha virada para a parede e
  a lingueta para a frente, para não cobrir a saída de som do buzzer. Medidas da porca, do corpo e da tampinha tiradas das fotos.
- **Chave liga/desliga (lugar reservado, peça ainda não comprada):** alavanca mini tipo MTS-101, de 2 posições e 2 terminais, rosca M6, com capa de borracha
  M6. Fica embaixo, ao lado do USB-C, no fio B+ entre a bateria/TP5000 e a placa. Furo de 6,4 mm no parâmetro `chave_furo` de `e_caixa`. Medidas de catálogo:
  conferir com a peça na mão. O buzzer foi para o lado da bateria; os fios dele devem ser soldados, porque só há 5 mm até o suporte da bateria.
- **Confirmar antes de imprimir as caixas:** a chave liga/desliga, diâmetro e borda do alto-falante, rosca e eixo do potenciômetro e
  altura da chavinha 6 × 6.
