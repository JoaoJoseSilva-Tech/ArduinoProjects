# Configuração do Wi-Fi e pareamento

> **Situação (26/12/2026): decidido com o João. A página de Wi-Fi está programada e testada na placa ([`pagina-wifi.md`](pagina-wifi.md)). O pareamento está programado ([`pareamento-e-toque.md`](pareamento-e-toque.md)), e também funcionando nas placas, na bancada.**
> Ordem combinada: 1) teste do receptor, 2) página de Wi-Fi no receptor, 3) pareamento do emissor.

**Objetivo:** configurar em casa e levar para a casa dos pais sem recompilar. O Wi-Fi é digitado **uma vez só**, na
página do receptor, e o emissor recebe tudo dele.

## Como vai ser o uso

### Primeira vez, ou em outra casa
1. Ligar o receptor na tomada. Sem rede salva, ele cria uma rede Wi-Fi própria, com senha.
2. Conectar o celular nessa rede e abrir a página do receptor.
3. Escolher o Wi-Fi da casa na lista (só redes de **2,4 GHz**) e digitar a senha.
4. Ao salvar, o celular pode cair da rede do receptor. Voltar para o Wi-Fi da casa e abrir a página de lá, por
   `campainha.local` ou pelo IP.

### Parear o emissor
1. Com o emissor **dentro de casa, perto do receptor**, tocar em **"Parear o botão"** na página. O anel pisca azul por 2 minutos.
2. Segurar o botão do emissor por 10 segundos, até ouvir 3 bipes.
3. A página pergunta se a luz dele está piscando. Tocar em **"Sim, piscou"**.
4. O anel fica verde, o emissor dá 2 bipes e a campainha toca como teste.

Apertar o botão **sempre toca a campainha primeiro**. O pareamento só é tentado se continuar segurando.

### Quando algo muda

| Situação | O que acontece |
|---|---|
| Mudou a senha ou o roteador | Depois de alguns minutos sem rede, o receptor reabre a página, mas continua tentando a rede antiga |
| Emissor depois dessa mudança | Por enquanto, levar para perto e parear de novo. Buscar os dados sozinho fica para depois |
| Emissor não consegue entregar o toque | Dá um bipe de erro, diferente dos 2 bipes de entregue |
| Alguém segura o botão no portão | Só toca a campainha: sem a janela aberta no receptor, não há pareamento |

## Segurança

- **Precisa dos dois lados:** a janela só abre na página do receptor e fecha sozinha em 2 minutos.
- **Senha do Wi-Fi criptografada** no envio, com uma chave criada na hora.
- **Um emissor por vez:** se aparecerem dois na mesma janela, o pareamento é cancelado.
- **O pareamento antigo só é trocado quando o novo funciona**, ou seja, depois que um toque de teste chega pelo Wi-Fi da casa.
- **O receptor só aceita toques do emissor pareado**, assinados e com contador, para uma cópia gravada do toque não servir.
- A página nunca mostra a senha do Wi-Fi salva.

**Limites que aceitamos**
- A criptografia protege de quem só escuta. Alguém com equipamento próprio, por perto, naqueles 2 minutos, poderia tentar
  se passar pelo emissor; a confirmação na página e parear dentro de casa reduzem esse risco.
- Quem **furtar o emissor** e tiver conhecimento técnico pode extrair dele a senha do Wi-Fi. Se acontecer, trocar a senha.
- Com o roteador desligado ou travado, a campainha não toca.
- Não funciona em rede de convidados ou com isolamento entre aparelhos.

## Decisões técnicas

| Tema | Decisão | Motivo |
|---|---|---|
| Troca entre as placas | **ESP-NOW** (rádio direto, sem roteador) | Funciona antes de o emissor conhecer o Wi-Fi |
| Caminho do toque | **Só pelo Wi-Fi da casa**; ESP-NOW fica só para o pareamento, sem reserva direta | Decisão do João (26/12/2026): pela distância até o portão, o rádio direto não compensa |
| Canal | O emissor varre os canais 1 a 13 até o receptor responder | O receptor conectado fica preso ao canal do roteador |
| Rádio do receptor | Economia de energia do Wi-Fi desligada | Senão perde mensagens; ele fica na tomada |
| Chaves | Troca X25519 e conteúdo cifrado no nosso código | O ESP-NOW não troca chaves sozinho |
| Dados enviados | Nome e senha do Wi-Fi, endereço do receptor e chave do par | Em mensagens de até 250 bytes, que servem nas duas versões do ESP-NOW |
| Onde ficam salvos | Flash de cada placa (NVS) | Sobrevivem a falta de energia e troca de bateria |
| Endereço do emissor | DHCP; canal e BSSID aprendidos na primeira conexão e guardados | Ninguém digita dados do roteador; se falhar, procura a rede de novo |
| Achar o receptor | Nome na rede (mDNS), com o último IP guardado | O IP pode mudar em cada casa. O emissor tenta primeiro o último IP, que é mais rápido |
| Autenticação do toque | Assinatura com a chave do par + contador salvo na flash | Evita toque falso ou repetido |

**Consumo:** o rádio do pareamento só liga ao parear ou ao buscar dados novos, sempre com limite de tempo. O deep sleep
não muda. Um botão travado apertado não pode manter a placa acordada.

## A medir ou decidir ao programar

- Tempo do toque com DHCP. A meta de 600 ms foi pensada para IP fixo e pode não caber. Reusar o último IP é mais rápido, mas
  pode dar conflito, porque a placa dorme e a reserva do roteador vence.
- Alcance direto entre portão e receptor.
- Se os 10 segundos são confortáveis.
- Como informar os dados da nuvem de reserva (HiveMQ), que hoje só existem no `secrets.example.h`.
- Senha da rede própria do receptor: por exemplo, impressa numa etiqueta na caixa.

## Ideia para o futuro

- **Tocar a campainha à distância por MQTT.** Só uma ideia por enquanto, sem trabalho previsto.

Referência: [ESP-NOW, documentação da Espressif](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/network/esp_now.html).
