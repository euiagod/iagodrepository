#include <algorithm>
#include "driver/ledc.h"
#include "placa.h"
#include "portas_esp.h"

void TelaEsp::brilho(int pct) {
  static bool pronto = false;
  if (!pronto) {
    ledc_timer_config_t t = {};
    t.speed_mode = LEDC_LOW_SPEED_MODE;
    t.duty_resolution = LEDC_TIMER_10_BIT;
    t.timer_num = LEDC_TIMER_0;
    t.freq_hz = 5000;
    t.clk_cfg = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&t));
    ledc_channel_config_t c = {};
    c.gpio_num = placa::kLuz;
    c.speed_mode = LEDC_LOW_SPEED_MODE;
    c.channel = LEDC_CHANNEL_0;
    c.timer_sel = LEDC_TIMER_0;
    c.flags.output_invert = placa::kLuzAtivaEmBaixo;
    ESP_ERROR_CHECK(ledc_channel_config(&c));
    pronto = true;
  }
  pct = std::clamp(pct, 0, 100);
  // Quadrático: o olho percebe melhor os degraus baixos.
  uint32_t d = pct ? std::max(4, 1023 * pct * pct / 10000) : 0;
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, d);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}
