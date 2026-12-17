# ArduinoProjects

Subprojetos de Arduino/ESP32 do João: desde programação simples até funcionalidades para uso em casa.
Cada projeto fica numa pasta própria, com firmware, hardware e documentação juntos.

| Pasta | Projeto | Situação |
|---|---|---|
| [`DoorbellWifi`](DoorbellWifi/) | Campainha inteligente Wi-Fi + MQTT para idosos (botão no portão a bateria + receptores com voz e luz pela casa) | Protótipo de bancada: peças compradas (chegam até 27/12/2026), circuitos desenhados, firmware em esqueleto |

## Convenções

- **Firmware em PlatformIO** (VS Code + extensão PlatformIO). Cada placa é um projeto PlatformIO próprio dentro de `<projeto>/firmware/`.
- **Segredos fora do Git:** senha do Wi-Fi e credenciais vão num `secrets.h`, que está no `.gitignore`. O repositório traz um `secrets.example.h` de modelo.
- **Documentação em pt-BR.** Todo projeto tem um `README.md` (o que é, componentes, decisões) e uma pasta `docs/`.
- **Commit e push ao terminar cada alteração**, com mensagens em português.

Como montar o ambiente do zero num PC novo: [`DoorbellWifi/docs/ambiente.md`](DoorbellWifi/docs/ambiente.md) (vale para todos os projetos).
