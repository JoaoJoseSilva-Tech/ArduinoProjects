# O emissor dorme entre os toques: o código explicado

> **Situação (31/12/2026):** gravado no emissor às 18:05 (commit `440ddcb`) e aprovado por João na bateria: todos os toques chegaram. Começou o teste
> de uma noite inteira na bateria. Falta medir o consumo. Para desfazer: [Voltar para a versão que funciona](voltar-versao.md).

Acordado o tempo todo, o emissor esvazia a bateria em poucos dias. No sono profundo (*deep sleep*), a placa desliga quase tudo e só vigia o botão.
A meta é durar meses; o consumo real ainda precisa ser medido.

## O que acontece

1. **Bateria colocada:** o LED acende por 2 s, como sinal de vida, e a placa dorme.
2. **Botão apertado:** a placa acorda, dá 1 bipe, entrega o toque como antes, dá 2 bipes e volta a dormir.
3. **Segurar 10 s:** continua servindo para parear.
4. **No cabo do PC:** não dorme, para dar para gravar e ver o Monitor Serial. No carregador ou power bank, dorme.

## Onde está cada parte (`firmware/emissor/`)

| Arquivo | O que faz |
|---|---|
| `src/sono.cpp` | Dormir, saber por que acordou e reconhecer o cabo do PC |
| `src/main.cpp` | `setup()` decide o que fazer ao acordar; `atenderBotao()` cuida do aperto; `loop()` manda dormir |
| `src/entrega.cpp` | Desliga o rádio logo depois do toque |
| `comum/include/campainha_config.h` | Tempos: `RENOVAR_ENDERECO_MS` e `ESPERAR_SOLTAR_MS` |

## Por que é assim

- **Acordar é começar de novo.** O programa volta ao `setup()`. Só sobrevive o que está na flash (pareamento e contador) e as variáveis `RTC_DATA_ATTR`
  (hora do último toque e da última renovação de endereço).
- **O buzzer fica travado em silêncio.** Ele apita com o pino em LOW; sem travar o pino em HIGH (`gpio_hold_en`), poderia apitar dormindo.
- **O endereço é renovado a cada 12 horas**, e não a cada toque, porque isso deixa o rádio ligado mais uns 3 s.
- **Botão travado não acaba com a bateria:** depois de 30 s, a placa dorme e confere de minuto em minuto se ele soltou.

## Gravar

1. **Tirar a bateria do suporte.** Nunca ligar o USB do C3 com ela.
2. Ligar o C3 no PC e gravar: `py -m platformio run -d firmware/emissor -t upload`
3. Tirar o USB e só então pôr a bateria.

Se um dia a placa não aparecer no PC porque está dormindo: segurar BOOT, ligar o cabo e soltar.

## Testar

| Passo | Esperado |
|---|---|
| No cabo do PC, apertar | Toca como antes e continua acordada |
| Pôr a bateria | LED por 2 s, depois apagado, sem apito |
| Esperar 1 minuto e apertar | 1 bipe, a campainha toca, 2 bipes; anotar se demorou mais |
| 5 toques, com 30 s entre eles | 5 de 5 |
| Segurar 40 s | Não fica apitando; depois de soltar e esperar 1 minuto, volta a tocar |
| Deixar uma noite e apertar | Toca, sem parear de novo |
| Medir a tensão antes e depois da noite | Quase igual |

**Resultados em 31/12/2026:** toques na bateria, todos entregues, segundo João. Demora para tocar, botão preso por 40 s e bipes sozinhos: ainda sem
registro. Noite na bateria: começou por volta das 18:11, com 3,4 V nos trilhos.

## Buzzer: conferir em 01/01/2027

João acha que não ouviu o buzzer em 31/12, com a placa na bateria. Pela leitura do código, ele deve apitar ao acordar. Pode ser que a campainha, tocando
ao mesmo tempo, tenha coberto os bipes. O teste não precisa gravar nada:

1. Primeiro, com o receptor ligado, apertar uma vez: é o teste da noite.
2. **Tirar o receptor da tomada**, esperar uns 10 s e apertar o botão, com o ouvido perto do emissor.
3. Esperado: **1 bipe curto** logo ao apertar e, uns 20 s depois, **1 bipe longo** (não achou o receptor).
4. Ligar o receptor de novo.

| Resultado | Próximo passo |
|---|---|
| Os dois bipes | Buzzer bom; a campainha cobria o som |
| Nenhum bipe na bateria | Tirar a bateria, ligar o USB e apertar de novo |
| Bipe só no USB | Rever o destravamento do pino em `sono.cpp` e a tensão no VCC do buzzer |
| Mudo também no USB | Fios do buzzer: VCC em f20, sinal em f21 (GPIO 5) e GND em f22; se estiverem firmes, gravar `teste_bancada` |

**Limite conhecido:** o LED vermelho de energia da SuperMini fica sempre aceso e gasta cerca de 1 mA (estimado, a medir). Sozinho, ele levaria a
bateria a uns 2 meses. Para durar mais, será preciso retirá-lo.

## Falha no primeiro toque depois de muito tempo parado (01/01/2027)

**O que João viu:** depois da noite, a bateria estava em 3,33 V (3,4 V na véspera). Com a placa parada por um tempo, o primeiro aperto deixou a luz acesa,
veio um bipe e a campainha não tocou. Foi preciso repetir. Com toques a cada 30 s, em 31/12, todos chegaram. As falhas
foram antes do teste de religar o roteador, e o bipe veio um tempo depois da luz. **Causa ainda não confirmada.**

| Hipótese | Como se reconhece no diário |
|---|---|
| O endereço, o canal ou o ponto de acesso guardados não servem mais | Wi-Fi pelo atalho falhou, ou entrou e não abriu conexão |
| Entra no Wi-Fi, mas o receptor não atende (parecido com a falha de 26/12) | Wi-Fi ok, várias conexões tentadas e nenhuma aberta |
| A procura do zero não cabe nos 20 s | Wi-Fi do zero lento, com poucas conexões tentadas |
| A tensão cai quando o rádio liga e a placa reinicia | Toque INTERROMPIDO por queda de tensão, ou mínimo bem abaixo da bateria |

**Diário** (`src/diario.cpp`, branch `emissor-diario`): na bateria não há Monitor Serial, então a placa guarda na flash as últimas 30 anotações
(quando ligou, quanto dormiu, cada etapa do toque e quanto ficou acordada) e mostra tudo ao ser ligada no cabo do PC. Não guarda nome de rede, senha nem chave. O modo de entregar o toque não mudou.

Para ler: **tirar a bateria**, ligar o USB, abrir o Monitor Serial e apertar o RST da placa.
