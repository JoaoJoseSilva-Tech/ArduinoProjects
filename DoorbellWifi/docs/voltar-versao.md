# Voltar para a versão que funciona

Ponto de retorno registrado em **31/12/2026**, antes de gravar o programa que dorme entre os toques. É o conjunto que João testou na bancada, com o
emissor na bateria: 5 de 5 toques.

## O que estava em cada placa

| Placa | Commit | Ambiente |
|---|---|---|
| Emissor (ESP32-C3) | `87aeebb` | `emissor` |
| Receptor (ESP32 DevKit) | `54d2f6d` | `diagnostico` |

- Os dois commits fazem parte da história da `main`, então não se perdem mesmo que alguma branch seja apagada.
- Para voltar o emissor, usar o commit `6f3c384`: é o mesmo programa do `87aeebb`, com as versões da plataforma e das bibliotecas fixadas.
- Conferido em 31/12/2026 no PC do João: o `6f3c384` compila sem erros nem avisos para as duas placas. Ainda não foi regravado.
- Versões usadas: PlatformIO Core 6.2.0, `espressif32` 9.0.0, PubSubClient 2.8.0, PicoMQTT 1.3.0, Adafruit NeoPixel 1.16.0.
- **No receptor, para o uso normal, prefira a `main` no ambiente padrão.** O `diagnostico` serve para achar travamentos e não reinicia sozinho. Não
  gravar o ambiente padrão do `54d2f6d`: nele a vigia tinha um erro que podia reiniciar a placa sem motivo (corrigido na `main`).

## Como voltar

Uma placa por vez, com o Monitor Serial fechado. No emissor, **tirar a bateria do suporte antes de ligar o USB**.
Os comandos criam uma pasta separada, então nada do trabalho atual é apagado. No PowerShell, dentro da pasta `ArduinoProjects`:

```powershell
git fetch

# Emissor
git worktree add ..\volta-emissor 6f3c384
py -m platformio run -d ..\volta-emissor\DoorbellWifi\firmware\emissor -e emissor -t upload

# Receptor (com a correção da vigia)
git worktree add ..\volta-receptor 6f3c384
py -m platformio run -d ..\volta-receptor\DoorbellWifi\firmware\receptor -e receptor -t upload
```

Se as duas placas estiverem ligadas, acrescentar a porta certa: `--upload-port COM6` (emissor) ou `--upload-port COM7` (receptor). A porta pode mudar
em outro PC. Depois do teste, apagar a pasta com `git worktree remove ..\volta-emissor`.

**Se o emissor com o programa que dorme não aparecer no USB:** segurar o BOOT da placa, apertar e soltar o RST, soltar o BOOT e gravar de novo.

## O que não se perde e o que não está no git

- Gravar o programa **não apaga** o Wi-Fi, o toque escolhido nem o pareamento, que ficam em outra parte da memória da placa. Só se perdem com
  "apagar a flash" (`-t erase`): **não usar**. Se acontecer, configurar pela [página](pagina-wifi.md) e [parear de novo](configuracao-e-pareamento.md).
- A senha do Wi-Fi e a chave do pareamento existem só dentro das placas, de propósito: o repositório é público.
- Os programas compilados (`.bin`) também ficam fora; o PlatformIO os refaz a partir do código.

