# Como remontar o ambiente do zero

Passo a passo para um PC Windows novo (ou formatado). Vale para todos os projetos do repositório
`ArduinoProjects`. Nada aqui precisa de administrador.

## 1. Pré-requisitos

| Ferramenta | Para quê | Como instalar |
|---|---|---|
| Git | Clonar e publicar | `winget install --id Git.Git -e` (ou o `_setup/setup.ps1` do repositório claude-setup, que já faz isso) |
| Python 3 | Roda o PlatformIO Core | `winget install --id Python.Python.3.13 -e --scope user` |
| VS Code | Editor | `winget install --id Microsoft.VisualStudioCode -e --scope user` |
| Extensão PlatformIO IDE | Compilar, gravar e monitor serial pelo VS Code | No VS Code: Extensões → "PlatformIO IDE" |
| PlatformIO Core (linha de comando) | Compilar e gravar pelo terminal (e pelo Claude) | `py -m pip install --user platformio` |

Depois de instalar o PlatformIO Core, o comando é `py -m platformio ...`. Para usar só `pio`, coloque
a pasta de scripts do Python do usuário no PATH (o `pip` mostra qual é no aviso da instalação; algo como
`%APPDATA%\Python\Python3XX\Scripts`).

## 2. Clonar o repositório

```powershell
cd "$HOME\Documents\Claude"
git clone https://github.com/JoaoJoseSilva-Tech/ArduinoProjects.git
```

O repositório é público: clonar não pede login. No primeiro `git push`, o Git abre o login do GitHub (conta JoaoJoseSilva-Tech) pelo
Git Credential Manager.

## 3. Dados do Wi-Fi

**Não é preciso criar o `secrets.h`** para compilar nem para os testes de bancada. O firmware final também não vai usá-lo: o
Wi-Fi será digitado na página do receptor e passado ao emissor por pareamento, sem recompilar. Ver
[`configuracao-e-pareamento.md`](configuracao-e-pareamento.md) e [`pareamento-e-toque.md`](pareamento-e-toque.md).

O `secrets.example.h`, em `firmware/comum/include`, continua como modelo para testes de desenvolvimento. Se for usar, copie
com o nome `secrets.h` na mesma pasta e preencha. Ele está no `.gitignore`: nunca vai para o GitHub.

## 4. Abrir e compilar

No VS Code, abra **a pasta da placa**, não a raiz do repositório: `File → Open Folder` em
`DoorbellWifi\firmware\emissor` (ou `receptor`). A extensão do PlatformIO reconhece o `platformio.ini`
e baixa sozinha a plataforma ESP32 e as bibliotecas na primeira compilação (alguns minutos, ~1 GB em
`%USERPROFILE%\.platformio`).

Pelo terminal, da pasta `DoorbellWifi`:

```powershell
py -m platformio run -d firmware/emissor                 # compilar
py -m platformio run -d firmware/emissor -t upload       # gravar
py -m platformio device monitor -b 115200                # monitor serial
```

### PlatformIO ou Arduino IDE?

O projeto usa **PlatformIO** e não abre direto no Arduino IDE, que espera um arquivo `.ino`. A linguagem é a mesma
(C++ com `setup()` e `loop()`) e o programa gravado não fica melhor nem pior; muda a organização:

| | Arduino IDE | PlatformIO |
|---|---|---|
| Arquivo principal | `.ino` | `src/main.cpp`, começando com `#include <Arduino.h>` |
| Placa e opções | escolhidas nos menus | escritas no `platformio.ini` |
| Bibliotecas | instaladas uma a uma no PC | baixadas sozinhas, na versão definida no projeto |
| Várias placas | um projeto separado para cada | emissor e receptor compartilham `firmware/comum/include` |

Aqui ficou o PlatformIO porque são duas placas que precisam combinar entre si. O Arduino IDE continua ótimo para
experimentos pequenos. Se ele estiver aberto, feche o Monitor Serial antes de gravar pelo PlatformIO.

### Onde fica cada coisa

| Arquivo | O que tem | Editar? |
|---|---|---|
| `firmware/emissor/src/main.cpp` | Programa do botão do portão | Lógica e pinos do emissor |
| `firmware/receptor/src/main.cpp` | Programa do receptor | Lógica e pinos do receptor |
| `firmware/comum/include/campainha_config.h` | Tópicos MQTT, portas e tempos | Só para mudar o comportamento |
| `firmware/comum/include/secrets.h` | Wi-Fi e senhas para testes de desenvolvimento | Opcional; nunca vai para o Git |

## 5. Drivers USB

- **ESP32-C3 SuperMini:** USB nativo, o Windows reconhece sem driver.
- **ESP32 DevKit (CP2102):** o Windows 11 costuma instalar sozinho. Se aparecer "dispositivo desconhecido",
  instale o driver CP210x da Silicon Labs.
- Use cabo USB-C **com dados**. Cabo só de carga liga a placa mas não aparece porta COM.

## 6. Contas e serviços externos

| Serviço | Para quê | Onde fica |
|---|---|---|
| GitHub | Código | `JoaoJoseSilva-Tech/ArduinoProjects` (público) |
| Cirkit Designer | Esquemas e protoboard | Conta do João; links em [`../hardware/README.md`](../hardware/README.md) |
| Google Drive | Orçamento | Planilha linkada em [`../hardware/README.md`](../hardware/README.md) |
| HiveMQ Cloud | Broker MQTT de reserva (plano grátis) | Criar o cluster quando o firmware do emissor estiver pronto; credenciais nunca no Git |

## 7. Conferir que deu certo

```powershell
cd "$HOME\Documents\Claude\ArduinoProjects\DoorbellWifi"
py -m platformio run -d firmware/emissor
py -m platformio run -d firmware/receptor
```

As duas compilações devem terminar com `SUCCESS`.

## Versões

A plataforma está fixada em `espressif32 @ ~9.0.0` (core Arduino-ESP32 4.x) no `platformio.ini` de cada placa,
para uma atualização não quebrar a compilação. Nesse core o I2S é a biblioteca `ESP_I2S` (o antigo
`driver/i2s.h` não existe mais). Para subir de versão, troque nos dois `platformio.ini` e compile os dois.
