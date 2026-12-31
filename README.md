# ArduinoProjects

Subprojetos de Arduino/ESP32 do João: desde programação simples até funcionalidades para uso em casa.
Cada projeto fica numa pasta própria, com firmware, hardware e documentação juntos.

| Pasta | Projeto | Situação |
|---|---|---|
| [`DoorbellWifi`](DoorbellWifi/) | Campainha inteligente Wi-Fi + MQTT para idosos (botão no portão a bateria + receptores com voz e luz pela casa) | Protótipo funcionando na bancada (27/12/2026): botão pareado, toque pelo Wi-Fi em uns 0,3 s e página de configuração. O botão já funciona na bateria; falta dormir entre os toques, para ela durar |

## Convenções

- **Firmware em PlatformIO** (VS Code + extensão PlatformIO). Cada placa é um projeto PlatformIO próprio dentro de `<projeto>/firmware/`.
- **Segredos fora do Git:** senha do Wi-Fi e credenciais nunca vão para o repositório. Na campainha, ficam só na memória das placas (página + pareamento). Se um projeto precisar delas no código, usar um `secrets.h`, que está no `.gitignore`.
- **Documentação em pt-BR.** Todo projeto tem um `README.md` (o que é, componentes, decisões) e uma pasta `docs/`.
- **Commit e push ao terminar cada alteração**, com mensagens em português.

Como montar o ambiente do zero num PC novo: [`DoorbellWifi/docs/ambiente.md`](DoorbellWifi/docs/ambiente.md) (vale para todos os projetos).
