# Página de Wi-Fi do receptor: como funciona o código

> **Situação (26/12/2026):** programa escrito e página testada num navegador com um receptor simulado. **Ainda não testado na placa.**
> O fluxo completo, com o pareamento, está em [`configuracao-e-pareamento.md`](configuracao-e-pareamento.md).

## O caminho, do celular até a flash

1. Sem rede salva, o receptor cria a rede **Campainha-XXXX**, com senha própria.
2. O celular entra nela e a página abre sozinha (se não abrir: `http://192.168.4.1`).
3. A página pede a lista de redes; o receptor procura e devolve.
4. Você escolhe a rede, digita a senha e toca em **Conectar**.
5. O receptor **experimenta** a rede por até 20 segundos. Conectou: salva. Não conectou: diz o motivo e fica com a antiga.
6. Depois de uns 3 minutos conectado, ele fecha a rede própria. A página passa a abrir em `http://campainha.local`.

## Onde está cada parte (`firmware/receptor/`)

| Arquivo | O que faz |
|---|---|
| `src/main.cpp` | O começo de tudo. O `setup()` liga cada parte; o `loop()` chama cada uma sem parar e atualiza o anel |
| `src/rede.cpp` | Wi-Fi: guarda a rede, conecta, reconecta e abre a rede própria |
| `src/pagina.cpp` | O "garçom": recebe os pedidos do celular e responde |
| `include/pagina_html.h` | A página em si: textos, aparência e botões |
| `include/som.h`, `toques.h`, `timbre.h` | Som e lista de toques |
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
| `/api/toque` | `receberToque` | Toca a campainha para testar |

## O que o anel mostra

| Anel | Significado |
|---|---|
| Amarelo respirando | Rede própria aberta, esperando configurar |
| Ponto branco girando | Conectando |
| Verde por 5 segundos | Conectou |
| Apagado | Tudo certo |

## Senhas

- **Senha da rede própria:** sorteada na primeira vez e guardada na placa. Aparece no Monitor Serial (115200) ao abrir a rede.
  Depois vai para uma etiqueta na caixa. Não anotar no Git nem no chat.
- **Pela rede da casa**, a página pede usuário `campainha` e essa mesma senha.
- **Senha do Wi-Fi da casa:** fica só na flash da placa. A página nunca a mostra de volta e ela não aparece no Monitor Serial.
- A página usa `http`, sem o cadeado. Na rede própria e na da casa, quem protege é a senha do Wi-Fi. Por isso, prefira trocar a rede
  pela **rede própria**.

## Se o Wi-Fi da casa mudar ou cair

O receptor tenta de novo a cada 5 segundos. Depois de **3 minutos** fora, reabre a rede própria e segue tentando a antiga a cada
minuto. Com um celular na rede própria, espera até 10 minutos entre tentativas, para não derrubar a página.

## Testar

| Passo | Esperado |
|---|---|
| Ligar pela primeira vez | Anel amarelo e a rede Campainha-XXXX no celular |
| Digitar a senha errada | Mensagem de senha errada; continua na rede própria |
| Digitar a senha certa | Anel verde e "Pronto! Rede salva" |
| Desligar e ligar | Conecta sozinho, sem abrir a rede própria |
| Tocar para testar | "Dim-dom"; volume limitado enquanto o teste for pela USB do PC (`LIMITE_USB` no `main.cpp`) |
