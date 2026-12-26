#include "sono.h"
#include <driver/gpio.h>
#include <esp_sleep.h>
#include <sys/time.h>
#include "placa_emissor.h"

namespace {
constexpr uint64_t CONFERIR_BOTAO_US = 60ULL * 1000 * 1000;
constexpr gpio_num_t BOTAO = (gpio_num_t)PINO_BOTAO, BUZZER = (gpio_num_t)PINO_BUZZER;
}  // namespace

Acordou sonoMotivo() {
  const uint32_t causas = esp_sleep_get_wakeup_causes();
  if (causas & (1UL << ESP_SLEEP_WAKEUP_GPIO)) return Acordou::BOTAO;
  if (causas & (1UL << ESP_SLEEP_WAKEUP_TIMER)) return Acordou::RELOGIO;
  return Acordou::LIGOU;
}

// iniciarPlaca() já deixou o pino em repouso; soltar antes disso daria um bipe falso.
void sonoLiberarPinos() { gpio_hold_dis(BUZZER); }

// Só o PC conta: carregador e power bank dão energia, mas não conversam pela USB.
bool caboDoPc() { return Serial.isPlugged(); }

uint64_t relogioMs() {
  timeval agora;
  gettimeofday(&agora, nullptr);
  return (uint64_t)agora.tv_sec * 1000 + agora.tv_usec / 1000;
}

void dormir() {
  digitalWrite(PINO_LED, LOW);
  buzzer(false);
  gpio_hold_en(BUZZER);  // o buzzer apita em LOW: sem travar o pino em HIGH, ele poderia apitar durante o sono

  if (!botaoApertado()) {
    esp_sleep_enable_gpio_wakeup_on_hp_periph_powerdown(1ULL << PINO_BOTAO, ESP_GPIO_WAKEUP_GPIO_LOW);
  } else {
    // Botão travado apertado: acordar por ele seria acordar sem parar e acabar com a pilha. Confere de minuto em minuto.
    esp_sleep_enable_timer_wakeup(CONFERIR_BOTAO_US);
  }
  esp_deep_sleep_start();
}
