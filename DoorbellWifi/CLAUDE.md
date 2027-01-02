# CLAUDE.md — DoorbellWifi (campainha Wi-Fi para idosos)

Leia também o `CLAUDE.md` da raiz do repositório. Detalhes completos no `README.md` (decisões, componentes) e em `hardware/README.md` (pinagem).

## O que é
Botão no portão (ESP32-C3 SuperMini a bateria LiFePO4, deep sleep) avisa por Wi-Fi + MQTT um ou mais
receptores em casa (ESP32 DevKit V1 + MAX98357A + alto-falante + anel WS2812 + pot de volume), que tocam
juntos com toque, voz e luz. Usuários finais são idosos: confiabilidade e volume/luz importam mais que recursos.

## Situação (31/12/2026)
- Protótipo de bancada: 1 emissor + 1 receptor. **Emissor montado e testado pelo USB** (LED, buzzer, botão, divisor lendo 3,23 V); **funcionando na bateria LiFePO4 com TP5000** desde 31/12 (`docs/emissor-bateria.md`). Receptor montado e gravado, **som e anel funcionando**; volume melhorou com os 4 toques novos, falta testar com caixa (`docs/receptor-montagem.md`).
- Firmware: os dois são o programa principal em construção. Receptor: Wi-Fi, página, 4 toques (melodia 3 vezes por aperto), broker, pareamento e vigia contra travamento. Emissor: pareia e entrega o toque pelo Wi-Fi, **sem deep sleep na main** (está na branch `emissor-bateria`, compilado e sem teste na placa). Pareamento e toque **funcionando na bancada, em uns 0,3 s** (`docs/pareamento-e-toque.md`).
- Protoboards do emissor e do receptor desenhadas e conferidas no Cirkit (imagens em `hardware/img/`).

## Decisões que não devem ser revertidas sem falar com o João
- **Broker MQTT local dentro do receptor principal (PicoMQTT)**, achado por mDNS; **HiveMQ Cloud só como reserva** do emissor.
- **Wi-Fi configurado só na página do receptor; o emissor recebe tudo por pareamento** (ESP-NOW cifrado, janela de 2 min aberta no receptor + segurar o botão ~10 s). Nada de Wi-Fi fixo no código. Ler `docs/configuracao-e-pareamento.md` antes de programar. Página programada e testada na placa (`docs/pagina-wifi.md`); pareamento programado (`docs/pareamento-e-toque.md`).
- Áudio por **I2S no MAX98357A** (não DAC interno, não PAM8403). Volume por software lendo o pot no GPIO 34, com mínimo de 10%: a campainha nunca fica muda. Cada aperto toca a melodia **3 vezes** (`tocador.h`), numa tarefa separada do `loop()`.
- Bateria **LiFePO4** direto no **3V3** do C3 (nunca 5V). Recarga pelo **TP5000 no modo LiFePO4 (3,6 V)** dentro da caixa, com USB-C de painel. Na montagem definitiva, **chave liga/desliga** na caixa entre o B+ e o 3V3 (João, 31/12/2026): desligar para carregar e para gravar pela USB.
- LED do emissor no **GPIO 3** (GPIO 8 é strapping e tem LED da placa).
- Sinric Pro (Alexa/Google) é ideia para depois, só no receptor, nunca no emissor.

## Pinagem
| Emissor (C3) | | Receptor (DevKit) | |
|---|---|---|---|
| Botão (wake, pull-up) | GPIO 4 ↔ GND | I2S LRC / BCLK / DIN | GPIO 25 / 26 / 33 |
| LED + 330 Ω | GPIO 3 | Anel WS2812 (12 LEDs, via 330 Ω) | GPIO 27 |
| Buzzer MH-FMD (apita em LOW; repouso em HIGH) | GPIO 5 | Potenciômetro (cursor / alimentação 3,3 V) | GPIO 34 / GPIO 32 |
| Bateria (divisor 100k/100k) | GPIO 1 | MAX98357A VIN e anel | 5 V (VIN) |

Ao mudar um pino: atualizar o `placa_*.h`, este arquivo, o `README.md` e o `hardware/README.md` no mesmo commit.

## Estrutura e onde mexer
- `firmware/comum/include/campainha_config.h` — tópicos MQTT, portas, tempos, limiar de bateria (3050 mV). Tudo que emissor e receptor precisam combinar fica aqui.
- `firmware/comum/include/mensagens.h` — formato de todas as mensagens; `cifra.h` — criptografia. Só API PSA: no mbedTLS 4 deste core, `mbedtls/ecdh.h` e `hkdf.h` não existem.
- `firmware/comum/include/secrets.example.h` — modelo dos segredos (Wi-Fi, canal/BSSID, IPs fixos, broker local, HiveMQ). Segredo novo entra aqui com valor de exemplo.
- `firmware/comum/include/secrets.h` — **nunca versionar** (está no `.gitignore`). Só para testes de desenvolvimento: os sketches de teste não usam e o firmware final guarda os dados na flash (página + pareamento).
- `firmware/emissor/` e `firmware/receptor/` — um projeto PlatformIO por placa. Pinos do emissor em `emissor/include/placa_emissor.h`; pinos e leitura do volume do receptor em `include/placa_receptor.h`.
- `firmware/receptor/testes/` — testes separados, gravados com `-e teste_bancada`, `-e teste_anel` ou `-e teste_toques`; `-e teste_volume` é o teste de bancada no volume máximo. Som alto só com a fonte de 5 V/2 A.
- `hardware/` — links do Cirkit, `img/` (esquemas e protoboard exportados do Cirkit; reexportar quando o desenho mudar), `protoboard-campainha.html` (montagem furo a furo), `caixas/` (cópia do modelo 3D e peça de teste; atualizar junto com o modelo), orçamento (a planilha viva é a do Google Drive).
- `docs/ambiente.md` (remontar o ambiente), `docs/montagem-e-testes.md` (roteiro de bancada), `docs/configuracao-e-pareamento.md` (fluxo de Wi-Fi e pareamento), `docs/emissor-montagem.md` (emissor montado: solda, fios, erros, resultados), `docs/emissor-bateria.md` (carregador, bateria e primeira carga), `docs/receptor-montagem.md` (receptor), `docs/pagina-wifi.md` (código da página, bloco a bloco), `docs/pareamento-e-toque.md` (conversa entre as placas, bloco a bloco), `docs/voltar-versao.md` (o que está em cada placa e como regravar a versão que funciona), `docs/projeto-original.pdf`.

## Tópicos MQTT
- `campainha/toque` — emissor publica `{"id":"portao","seq":N,"bat_mv":3280,"ass":"..."}`, assinado com a chave do par; receptor confere e toca.
- `campainha/entregue` — receptor confirma `{"seq":N,"ass":"..."}`; só aí o emissor dá os 2 bipes.
- O PicoMQTT (broker local) é só QoS 0 e **ignora retained e LWT**: bateria vai dentro do toque, e queda tem de ser percebida por tempo.

## Comandos (da pasta `DoorbellWifi`)
```
py -m platformio run -d firmware/emissor                # compilar
py -m platformio run -d firmware/emissor -t upload      # gravar (C3: se falhar, BOOT + RESET)
py -m platformio device monitor -b 115200               # monitor serial
py -m platformio run -d firmware/receptor               # idem para o receptor
```
- Plataforma fixada em `espressif32 @ 9.0.0` (core Arduino-ESP32 4.x). Nesse core o I2S é `ESP_I2S.h` (`I2SClass`); `driver/i2s.h` não existe.
- C3 usa `-D ARDUINO_USB_MODE=1 -D ARDUINO_USB_CDC_ON_BOOT=1` (Serial pela USB nativa).
- Primeira compilação baixa ~1 GB de toolchain em `%USERPROFILE%\.platformio` e leva uns 10 min.
- Antes de commitar mudança de firmware, compilar **as duas** placas.

## Armadilhas do Wi-Fi já medidas (26/12/2026)
- **Sempre `esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW20)` antes do `WiFi.begin()`**: no padrão (40 MHz), ping de uns 300 ms; em 20 MHz, uns 8 ms (`-e teste_rede` no receptor).
- **DHCP leva mais de 3 s** neste core: o emissor reaproveita o último IP e renova depois do toque (`-e teste_wifi` no emissor).

- **Falha sem causa confirmada (26/12, à noite):** receptor no Wi-Fi e com ping, mas sem receber conexões TCP; voltou no dia seguinte, com tudo religado. Ler
  `docs/pareamento-e-toque.md` antes de investigar. Ambiente `-e diagnostico` lista as conexões na serial.

## Próximos passos
- **Antes de instalar em casa:** apagar `SENHA_PROPRIA_TESTE` do `firmware/receptor/platformio.ini` (senha fixa só para a bancada).
1. Testar o falante numa caixa, para aumentar o volume (`docs/receptor-montagem.md`, item 6).
2. Testar o toque no lugar do portão e com o roteador religado (`docs/pareamento-e-toque.md`).
3. Firmware do receptor: voz na flash (partição `huge_app.csv`), alerta de bateria e de emissor sumido.
4. Firmware do emissor: deep sleep com wake no GPIO 4 (`esp_sleep_enable_gpio_wakeup_on_hp_periph_powerdown`; a antiga `esp_deep_sleep_enable_gpio_wakeup` não existe mais), medir o tempo com DHCP (meta < 600 ms), reserva na nuvem (o programa já ocupa 82% da partição; TLS pode exigir `board_build.partitions = huge_app.csv`). Buzzer apita em LOW: segurar o GPIO 5 em HIGH também no deep sleep (`gpio_hold_en`).
5. Medir latência e consumo; caixa do emissor (pronta ou impressa na Bambu A1).
