# Página do receptor (Wi-Fi e toque): como funciona o código

> **Situação (26/12/2026):** **testado na placa pelo João, e tudo funcionou**: rede própria, conexão com o Wi-Fi da casa,
> reconexão ao religar na fonte e a página pela rede da casa. No celular dele, `campainha.local` não abriu, só o IP; no PC, os dois abriram.
> O fluxo completo, com o pareamento, está em [`configuracao-e-pareamento.md`](configuracao-e-pareamento.md).

## O caminho, do celular até a flash

1. Sem rede salva, o receptor cria a rede **Campainha-XXXX**, com senha própria.
2. O celular entra nela e a página abre sozinha (se não abrir: `http://192.168.4.1`).
3. A página pede a lista de redes; o receptor procura e devolve.
4. Você escolhe a rede, digita a senha e toca em **Conectar**.
5. O receptor **experimenta** a rede por até 20 segundos. Conectou: salva. Não conectou: diz o motivo e fica com a antiga.
6. Depois de uns 3 minutos conectado, ele fecha a rede própria. A página passa a abrir pelo endereço em números
   que ela mostra em **Situação** (ex.: `http://192.168.1.84`). `http://campainha.local` funciona no PC, mas não em todo celular.

## Onde está cada parte (`firmware/receptor/`)

| Arquivo | O que faz |
|---|---|
| `src/main.cpp` | O começo de tudo. O `setup()` liga cada parte; o `loop()` chama cada uma sem parar e atualiza o anel |
| `src/rede.cpp` | Wi-Fi: guarda a rede, conecta, reconecta e abre a rede própria |
| `src/pagina.cpp` | O "garçom": recebe os pedidos do celular e responde |
| `include/pagina_html.h` | A página em si: textos, aparência e botões |
| `include/toques.h` | A lista de toques: notas, duração e cor do anel |
| `src/toque_escolhido.cpp` | Guarda na flash qual toque a campainha usa |
| `src/vigia.cpp` | Se o programa travar por 20 s, mostra onde parou e reinicia a placa |
| `src/tocador.cpp` | Repete o toque 3 vezes, numa tarefa separada |
| `include/som.h`, `timbre.h` | Geram o som e limitam a potência no falante |
| `include/placa_receptor.h` | Pinos e leitura do botão de volume |

## Os blocos principais

**`rede.cpp`**
- `redeIniciar()`: lê a rede salva na flash. Se houver, conecta; se não, abre a rede própria.
- `redeAtualizar()`: roda sem parar e decide o próximo passo. São 4 casos, numerados no código: experimentando uma rede nova,
  conectado, sem rede salva, ou com a rede salva fora do ar.
- `tentar()`: manda o Wi-Fi conectar. O resultado chega depois, em `aoMudarWifi()`.
- `Preferences`: a "gaveta" da flash onde ficam nome e senha. Não se apaga ao desligar.

**`pagina.cpp`**: cada endereço chama uma função.

| Endereço | Função | Para quê |
|---|---|---|
| `/` | `enviarPagina` | Entrega a página |
| `/api/estado` | `enviarEstado` | Situação da conexão; a página pergunta a cada 2 s |
| `/api/redes` | `enviarRedes` | Lista de redes por perto |
| `/api/rede` | `receberRede` | Recebe a rede e a senha digitadas |
| `/api/toques` | `enviarToques` | Lista de toques e qual está em uso |
| `/api/ouvir` | `receberOuvir` | Toca um deles, sem mudar a escolha |
| `/api/toque` | `receberToque` | Salva o toque escolhido |
| `/api/parear` | `receberParear` | Abre, confirma ou cancela o pareamento do botão do portão |

## Escolha do toque

Os 4 toques ficam na página: **Dim-dom, Bipes, Dois tons e Telefone antigo**. "Ouvir" toca na hora, igual ao aperto de verdade (3 vezes), com o volume do botão da placa;
"Usar este" salva na flash. Vale na primeira configuração e depois, pela rede da casa. Sem escolha salva, a campainha usa o
**Telefone antigo**, o mais forte.

**Cada aperto toca a melodia 3 vezes** (pedido do João, 26/12/2026), começando de novo a cada 3 s, uns 10 s no total. O anel fica aceso na cor
do toque o tempo todo e depois pisca por 15 s. Apertar de novo durante o som recomeça a contagem, sem acumular. Para mudar, é o
`VEZES_POR_APERTO`, em `include/tocador.h`.

**Por que uma tarefa separada:** antes, o programa inteiro esperava o som acabar. Agora o som roda "ao lado" do `loop()`, e a placa confirma o
emissor e responde à página enquanto toca.

Para criar outro toque, basta acrescentar uma linha em `toques.h`: ele aparece sozinho na página.

## O que o anel mostra

| Anel | Significado |
|---|---|
| Amarelo respirando | Rede própria aberta, esperando configurar |
| Ponto branco girando | Conectando |
| Verde por 5 segundos | Conectou |
| Azul, verde, amarelo ou roxo durante o som | Tocando; cada toque tem a sua cor |
| Azul piscando | Janela de pareamento aberta ([`pareamento-e-toque.md`](pareamento-e-toque.md)) |
| Piscando na cor do toque por 15 s | Tocaram a campainha |
| Apagado | Tudo certo |

## Senhas

- **Durante os testes, a senha da rede própria é `testeconfig`** (pedido do João, 26/12/2026). **Antes de instalar, apagar a linha
  `SENHA_PROPRIA_TESTE` do `platformio.ini`**: como é igual em todas as placas, quem souber dela e estiver perto pode mudar a configuração.
- **Senha da rede própria, na versão final:** sorteada na primeira vez e guardada na placa. Aparece no Monitor Serial (115200) ao abrir a rede.
  Depois vai para uma etiqueta na caixa. Não anotar no Git nem no chat.
- **Pela rede da casa**, a página pede usuário `campainha` e essa mesma senha.
- **Senha do Wi-Fi da casa:** fica só na flash da placa. A página nunca a mostra de volta e ela não aparece no Monitor Serial.
- A página usa `http`, sem o cadeado. Na rede própria e na da casa, quem protege é a senha do Wi-Fi. Por isso, prefira trocar a rede
  pela **rede própria**.

## Se o Wi-Fi da casa mudar ou cair

O receptor tenta de novo a cada 5 segundos. Depois de **3 minutos** fora, reabre a rede própria e segue tentando a antiga a cada
30 segundos. Com um celular na rede própria, espera até 10 minutos entre tentativas, para não derrubar a página. **Ele nunca desiste.**

**Faltou luz:** vale o mesmo quando a placa liga antes do roteador. Assim que o roteador voltar, ela conecta sozinha, sem mexer em nada.
Enquanto a rede não volta, a campainha não toca e o emissor dá o bipe longo. Se o roteador der outro endereço ao receptor, o emissor o
acha pelo nome no próximo toque, que pode levar alguns segundos a mais; os seguintes voltam ao normal. Nesse caso, o endereço da página também muda.

## Testar

| Passo | Esperado |
|---|---|
| Ligar pela primeira vez | Anel amarelo e a rede Campainha-XXXX no celular |
| Digitar a senha errada | Mensagem de senha errada; continua na rede própria |
| Digitar a senha certa | Anel verde e "Pronto! Rede salva" |
| Desligar e ligar | Conecta sozinho, sem abrir a rede própria |
| Escolher um toque e tocar em **Ouvir** | Toca com a cor dele |
| Tocar em **Usar este**, desligar e ligar | A escolha continua salva |

**Som alto só com a fonte de 5 V/2 A.** Na USB do PC, deixe o botão no mínimo.

**Volume mínimo:** a campainha nunca fica muda. Com o botão no fim, ainda toca baixinho (`VOLUME_MINIMO`, 10%, no `main.cpp`).
