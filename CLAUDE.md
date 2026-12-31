# CLAUDE.md — ArduinoProjects

Repositório **público** (decisão do João, 27/12/2026) `JoaoJoseSilva-Tech/ArduinoProjects`, clonado em `Documents\Claude\ArduinoProjects`.
Tudo o que entra aqui qualquer pessoa pode ler: nada de senhas, endereço ou dados pessoais.
Projetos de Arduino/ESP32 do João, um por pasta, cada um com seu próprio `CLAUDE.md`.

## Projetos
| Pasta | O quê | Situação |
|---|---|---|
| `DoorbellWifi` | Campainha Wi-Fi + MQTT para idosos (botão a bateria no portão + receptores com voz e luz) | Protótipo funcionando na bancada, com o emissor na bateria; falta o deep sleep; ver `DoorbellWifi/CLAUDE.md` |

Projeto novo: criar a pasta com `README.md`, `CLAUDE.md`, `firmware/`, `hardware/`, `docs/` (modelo: `DoorbellWifi`) e registrar na tabela acima e no `README.md` da raiz.

## Convenções
- Ler o `CLAUDE.md` e o `README.md` do projeto antes de mexer.
- Firmware em **PlatformIO**: cada placa é um projeto em `<projeto>/firmware/<placa>/`; configuração compartilhada entre placas do mesmo projeto em `<projeto>/firmware/comum/include/`.
- PlatformIO Core instalado por usuário (`py -m pip install --user platformio`, registrado no `_setup`). Usar `py -m platformio ...` (o `pio` pode não estar no PATH). Compilar: `py -m platformio run -d <pasta-da-placa>`.
- Fixar a versão da plataforma no `platformio.ini` (ex.: `espressif32 @ ~9.0.0`) e compilar todas as placas do projeto antes de commitar.
- `secrets.h` **nunca** vai para o Git (está no `.gitignore`); manter o `secrets.example.h` em dia quando surgir um segredo novo. Nunca escrever senhas reais em `.md`, código ou commit.
- Mudou pino, componente ou decisão de projeto: atualizar `README.md`, `hardware/README.md` e o `CLAUDE.md` do projeto no mesmo commit.
- Documentação e comentários em pt-BR.
- Ao terminar: commit em português + `git push`.
- Gravar placa (`-t upload`) só com a placa conectada e quando o João pedir ou estiver na bancada.

## Recursos externos
- Cirkit Designer (esquemas e protoboard): conta do João, plano grátis com limite diário de edição.
- Orçamentos: planilhas no Google Drive (link no `hardware/README.md` de cada projeto).
- Impressão de caixas: Bambu Lab A1, repositório `impressao-3d` (`Documents\Claude\Impressao_3D`).
