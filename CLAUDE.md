# CLAUDE.md — ArduinoProjects

Repositório privado `JoaoJoseSilva-Tech/ArduinoProjects`. Projetos de Arduino/ESP32, um por pasta.

- Ler o `README.md` do projeto antes de mexer; ele tem as decisões de hardware e a pinagem.
- Firmware em **PlatformIO**: cada placa é um projeto em `<projeto>/firmware/<placa>/`. Compilar com `pio run -d <pasta>` (PlatformIO Core instalado por usuário via `py -m pip install --user platformio`).
- Configuração compartilhada entre placas do mesmo projeto em `<projeto>/firmware/comum/include/`.
- `secrets.h` **nunca** vai para o Git (está no `.gitignore`); manter o `secrets.example.h` em dia quando surgir um segredo novo.
- Mudou pino, componente ou decisão de projeto: atualizar o `README.md` e o `hardware/README.md` do projeto no mesmo commit.
- Ao terminar: commit em português + `git push`.
