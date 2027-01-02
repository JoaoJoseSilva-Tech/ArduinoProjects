# Do botão ao toque: como as placas conversam

> **Situação (26/12/2026):** programa escrito, **pareamento e toque funcionando nas placas**, na bancada e com o emissor num power bank
> (o João não registrou o lugar nem a quantidade de toques). Falta testar com o roteador religado e com a bateria.
> O uso e as decisões estão em [`configuracao-e-pareamento.md`](configuracao-e-pareamento.md); a página, em [`pagina-wifi.md`](pagina-wifi.md).

São duas conversas diferentes:

| | Pareamento | Toque |
|---|---|---|
| Quando | Uma vez, ou ao mudar de casa ou de Wi-Fi | A cada aperto do botão |
| Por onde | Rádio direto entre as placas (**ESP-NOW**), sem roteador | **Wi-Fi da casa**, com mensagens **MQTT** |
| Para quê | O emissor aprende o Wi-Fi, o endereço do receptor e a chave | O emissor avisa e o receptor confirma |

## O pareamento, passo a passo

1. Na página, **Parear o botão** abre uma janela de 2 minutos. O anel pisca azul.
2. Segurando o botão do portão por 10 s, o emissor dá 3 bipes e passa pelos canais 1 a 13 mandando um **PEDIDO**.
3. O receptor responde com uma **OFERTA**. O LED do emissor começa a piscar rápido.
4. A página pergunta se a luz está piscando. Ao tocar em **Sim, piscou**, o receptor manda os **DADOS**: Wi-Fi da casa, seu endereço e uma chave nova.
5. O emissor desliga o rádio direto, entra no Wi-Fi e manda um **toque de teste**.
6. A campainha toca. Só então cada lado troca o pareamento antigo pelo novo.

**Como a senha do Wi-Fi viaja sem ser lida:** cada placa cria um par de chaves. A parte pública vai pelo ar; a privada, não. Juntando
a sua privada com a pública da outra, as duas chegam ao **mesmo segredo**. Com ele, o receptor fecha os DADOS num "envelope"
que só o emissor abre. Nada disso fica escrito no código: é sorteado a cada pareamento.

## O toque, passo a passo

1. Botão apertado: LED aceso e **1 bipe**.
2. O emissor entra no Wi-Fi pelo **atalho**: repete canal, roteador e endereço IP da última vez.
3. Fala com o último IP do receptor. Se não responder, procura pelo nome `campainha.local`.
4. Publica em `campainha/toque`: `{"id":"portao","seq":12,"bat_mv":3280,"ass":"..."}`
5. O receptor confere a assinatura, responde em `campainha/entregue` e **toca 3 vezes**, sem o emissor precisar esperar. Depois do som, o anel pisca por 15 s.
6. O emissor recebe a confirmação e dá **2 bipes**. Se em 20 s não conseguir, dá **1 bipe longo**.

- **Por que o atalho guarda o IP:** pedir um endereço ao roteador levou mais de 3 s em 24 de 24 medições (26/12/2026); entrar no Wi-Fi,
  só 0,4 s. Depois de entregar, sem ninguém esperando, o emissor renova esse endereço, para o roteador não dá-lo a outro aparelho.
- **Por que 20 MHz:** no modo padrão (40 MHz), o receptor respondia em uns 300 ms, com atrasos de mais de 1 s. Em 20 MHz, em uns 8 ms.
  Medido com `teste_rede` em 3 rodadas (26/12/2026). Anel, som e broker não eram a causa.
- `seq` é um contador que só cresce. Quem gravar um toque e repetir depois é recusado.
- `ass` é a assinatura, feita com a chave do par. Sem a chave, não dá para inventar um toque.
- Se a confirmação se perder, o emissor manda o **mesmo** número de novo. O receptor confirma sem tocar duas vezes.

O **broker MQTT** (o "correio" que entrega as mensagens) roda dentro do próprio receptor, na porta 1883. Ele aceita qualquer aparelho do
Wi-Fi da casa, mas o receptor só toca com assinatura válida. O PicoMQTT não guarda mensagens (`retained`) nem avisa queda (LWT).

## Onde está cada parte (`firmware/`)

| Arquivo | O que faz |
|---|---|
| `comum/include/campainha_config.h` | Tempos, tópicos e porta. **É aqui que se ajusta**, por exemplo, os 10 s do botão |
| `comum/include/mensagens.h` | O formato de todas as mensagens, igual nas duas placas |
| `comum/include/cifra.h` | Combinar chave, fechar envelope e assinar |
| `emissor/src/main.cpp` | Botão, bipes e a ordem das coisas |
| `emissor/src/pareamento.cpp` | Procura o receptor e recebe os dados |
| `emissor/src/entrega.cpp` | Entra no Wi-Fi, manda o toque e espera a confirmação |
| `emissor/include/placa_emissor.h` | Pinos, buzzer e bateria |
| `receptor/src/pareamento.cpp` | A janela de 2 minutos |
| `receptor/src/toque_remoto.cpp` | Broker, conferência do toque e confirmação |

## Luzes e bipes

| Emissor | Significado |
|---|---|
| 1 bipe curto | Apertou |
| 2 bipes curtos | Campainha avisada, ou pareamento pronto |
| 1 bipe longo | Não entregou, ou não pareou |
| 3 bipes curtos | Começou a procurar o receptor |
| LED aceso / piscando rápido | Procurando / achou e espera o "Sim" na página |

| Anel do receptor | Significado |
|---|---|
| Azul piscando | Janela de pareamento aberta |
| Verde por 5 s | Conectou ou pareou |
| Piscando na cor do toque por 15 s | Tocaram a campainha |

## Testar

| Passo | Esperado |
|---|---|
| Apertar sem parear | 1 bipe curto e 1 longo |
| Segurar 10 s com a janela **fechada** | 3 bipes, LED aceso uns 15 s, 1 bipe longo |
| Abrir a janela e segurar 10 s | 3 bipes, LED piscando rápido, pergunta na página |
| **Sim, piscou** | A campainha toca, 2 bipes, anel verde, "Botão pareado" |
| Apertar uma vez | 1 bipe, a campainha toca, 2 bipes |
| Desligar e ligar as duas placas e apertar | Toca sem parear de novo |
| Desligar o receptor e apertar | 1 bipe longo depois de uns 20 s |

No Monitor Serial do emissor (115200), cada toque mostra o tempo: `Wi-Fi em X ms, total Y ms`. A meta é ficar abaixo de 600 ms.
**A senha do Wi-Fi não aparece no Monitor Serial.**

## Resultados na bancada (26/12/2026)

Emissor no USB do PC e receptor na fonte, perto do roteador.

| Versão | Toque completo (do aperto à confirmação) |
|---|---|
| Primeira | 6,7 s; depois, uma falha após 8 s |
| Com o atalho do IP | 3,5 e 3,8 s |
| Com o atalho e 20 MHz nas duas placas | 1,2 s, 1,0 s, 0,30 s, 0,30 s e 0,28 s; 5 de 5 entregues |

Na percepção do João, o toque ficou "quase em tempo real".

Um 6º toque, 3 minutos depois, levou 2,95 s, quase tudo esperando o receptor. Causa não confirmada: ele pode ter sido apertado com o receptor
religando. Depois disso, o emissor passou a repetir em 0,5 s quando o receptor não atende e a registrar em que etapa falhou.

A tentativa de baixar a potência do rádio do emissor (8,5 dBm) não mudou nada, então ficou na máxima.

## Falha de 26/12 à noite, sem causa confirmada

Entre umas 19:45 e 20:15, o receptor ficou ligado, no Wi-Fi e respondendo a ping, mas **não recebia conexões**: nem a página no PC, nem o toque do emissor.
Na manhã de 27/12, com as duas placas religadas, tudo voltou a funcionar, com os 3 toques.

**O que foi visto**
- O programa não travou: o `loop()` seguiu normal, com memória livre e poucas conexões abertas.
- As conexões novas nem chegavam à placa. Depois de cada RESET, a primeira passava, e segundos depois paravam.
- A versão anterior (9255bfb) falhou igual, então os 3 toques não foram a causa.
- Reiniciar só o receptor não resolveu. Isso aponta mais para o roteador do que para o programa, mas **não há prova**: não se sabe se o
  roteador reiniciou sozinho durante a noite. O João não mexeu nele: só guardou as placas e religou de manhã.
- Às 20:08 o receptor foi tirado da USB do PC e ligado de novo, e às 20:12 a página ainda não abria. Na manhã seguinte, na mesma USB, funcionou.

**O receptor se recupera sozinho?** Neste caso, não. Ele reconecta quando o Wi-Fi cai, e a vigia (`src/vigia.cpp`) reinicia a placa se o
programa travar. Aqui nenhuma das duas coisas aconteceu.

**Se acontecer de novo:** antes de religar tudo, desligar **só o roteador** por 10 segundos e testar. Depois, só o receptor. Assim se descobre qual dos dois resolve.
Para ver as conexões da placa, gravar com `-e diagnostico` e abrir o Monitor Serial.

**Observação de 27/12, das 09:26 às 17:26:** todas as medições com conexão e ping certos; a falha não se repetiu. Houve lacunas quando o PC reiniciou
(09:52 a 10:06, e o receptor reiniciou junto) e quando ele dormiu (15:56 a 17:26, quase toda). Os toques nº 29 a 37 chegaram todos.
A causa da falha continua desconhecida.

**Erro achado na vigia durante a observação:** uma leitura fora de ordem podia dar um "tempo parado" gigante. Na versão de diagnóstico, só apareceu
no texto; na definitiva, reiniciaria a placa sem motivo. Corrigido em `src/vigia.cpp` antes de a definitiva ser gravada.

## Caminho reserva do toque (proposta, ainda sem teste nas placas)

Na falha acima, o ping passava e as conexões não. O MQTT depende de abrir uma conexão (TCP); o ping, não. A reserva aproveita isso:

1. O emissor tenta o caminho normal. Se funcionar, nada muda.
2. Se o broker não atender ou não confirmar, ele manda a **mesma mensagem assinada** em pacotes avulsos (**UDP**, porta 1884): um para o endereço do
   receptor e outro para todos da rede. São rodadas de 0,3 s, alternadas com o caminho normal, até confirmar ou passarem os 20 s.
3. O receptor confere a assinatura e o contador do mesmo jeito, toca e confirma pelos mesmos dois jeitos. O número repetido não toca de novo.
4. Ele conta os toques que **só** chegaram pela reserva. A página mostra esse número, que é o aviso de que a rede teve problema. Um caso isolado pode
   ser só um pacote perdido.

**Por que não reiniciar sozinho:** o emissor dorme, então o receptor não tem como saber que as conexões pararam. E, em 26/12, reiniciar e até
tirar da USB não resolveu: segundos depois, falhava de novo.

**Limites:** não está provado que os pacotes avulsos passariam naquela falha; só o ping foi visto passando. A página continuaria sem abrir. E, sem Wi-Fi
nenhum, a reserva também não funciona.

**Testar:** gravar o receptor com `-e simular_falha`, que desliga o broker, e apertar o botão. Deve tocar em cerca de 1 s, com 2 bipes. Isso prova o
caminho reserva, não a causa da falha. Depois, voltar ao programa normal. **As duas placas precisam da versão nova.**

## A falha voltou em 01/01/2027

Na bateria, o emissor acendeu a luz, esperou 20 s e deu o bipe longo, 3 de 3 vezes. Medido do PC, **por cabo de rede**, enquanto a falha acontecia:

- O receptor tinha mudado de endereço (de `.84` para `.29`), provavelmente ao religar o roteador. No endereço novo, respondia a 10 de 10 pings e, na maioria das
  vezes, ao nome `campainha.local`.
- Nenhuma conexão abriu: 0 de 10 na porta da página e 0 de 10 na do broker. Até uma porta fechada ficou muda, em vez de recusar.
- Pacotes avulsos (UDP) **diretos** também ficaram sem resposta, 0 de 10. Ping, inclusive de 1200 bytes, e mensagens **para todos da rede** passaram.
- Em 26/12 o PC estava no Wi-Fi; em 01/01, no cabo. O sintoma foi o mesmo.
- Suspeita principal: o roteador perde o tráfego direto para o receptor. Alguns roteadores tratam TCP e UDP diretos por um atalho próprio, e ping e mensagens
  para todos por outro caminho, o que combina com o quadro. **Não está provado**, e a placa não está descartada.
- Consequência: na reserva do toque, a parte que deve passar é a enviada **para todos da rede**. O emissor e o receptor já mandam dos dois jeitos.

### Diário do receptor (branch `monitorar-falha`)

`receptor/src/diario.cpp` guarda na flash as últimas 60 anotações: ligou e por quê, entrou ou caiu do Wi-Fi, endereço, toques (normais, pela reserva e
recusados) e pareamento. A hora vem da internet. Não guarda nome de rede, senha nem chave.

Conta também os pedidos de conexão que **chegaram** à placa e os que ela **respondeu**. Durante a falha, isso separa os culpados:

| Contadores enquanto se tenta conectar | Onde está o problema |
|---|---|
| Pedidos não sobem | Antes da placa: roteador, ou rádio da placa |
| Pedidos sobem, respostas não | Programa de rede da placa |
| Os dois sobem | A resposta se perde na volta |

**Ler:** link "Ver o diário" na página, ou Monitor Serial. Como a página não abre durante a falha, na bancada ele também responde por UDP na porta 1885:
quem manda `resumo` ou `diario` recebe o texto. É sem senha: **apagar a linha `-D DIARIO_UDP` do `platformio.ini` antes de instalar.**

## O que ainda falta

- **Dormir entre os toques** (deep sleep), junto com a montagem da bateria. Renovar o endereço deixa o rádio ligado mais uns 3 s por toque:
  para poupar bateria, talvez baste uma vez por dia.
- **Buscar sozinho** a senha nova quando o Wi-Fi da casa mudar. Por enquanto, é preciso parear de novo.
- Nuvem de reserva (HiveMQ).
- Fixar o endereço do receptor no roteador, para o IP da página não mudar (opcional).
