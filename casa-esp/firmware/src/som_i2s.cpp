// "Ding-dong" sintetizado. Sem alto-falante, nada quebra: só não se ouve.
#include <atomic>
#include <cmath>
#include "driver/i2s_std.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "placa.h"
#include "portas_esp.h"

namespace {
constexpr int kHz = 22050, kBloco = 256;
i2s_chan_handle_t s_i2s;
TaskHandle_t s_tarefa;
std::atomic<int> s_volume{0};
std::atomic<uint32_t> s_pedido{0};

void escrever(const int16_t* b, size_t n) {
  size_t w;
  i2s_channel_write(s_i2s, b, n * sizeof(int16_t), &w, pdMS_TO_TICKS(500));
}
void tarefa(void*) {
  static int16_t b[kBloco * 2];
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    uint32_t p = s_pedido;
    if (s_volume <= 0 || i2s_channel_enable(s_i2s) != ESP_OK) continue;
    float ganho = 14000.f * s_volume / 100.f;
    struct { float hz; int ms; } notas[] = {{659.26f, 600}, {523.25f, 1100}};
    for (auto& nt : notas) {
      int total = kHz * nt.ms / 1000;
      for (int i = 0; i < total && p == s_pedido;) {
        for (int k = 0; k < kBloco; ++k, ++i) {
          float t = (float)i / kHz, env = expf(-3.2f * t) * fminf(1.f, i / 60.f) * fminf(1.f, fmaxf(0.f, (total - i) / 400.f));
          float s = sinf(2 * (float)M_PI * nt.hz * t) + 0.35f * sinf(4 * (float)M_PI * nt.hz * t) * expf(-4.f * t);
          b[2 * k] = b[2 * k + 1] = (int16_t)(ganho * env * s);
        }
        escrever(b, kBloco * 2);
      }
    }
    memset(b, 0, sizeof b);
    for (int i = 0; i < 8; ++i) escrever(b, kBloco * 2);  // esvazia o DMA sem estalo
    i2s_channel_disable(s_i2s);
  }
}
}  // namespace

void SomEsp::iniciar() {
  i2s_chan_config_t c = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  c.auto_clear = true;
  i2s_std_config_t s = {};
  s.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(kHz);
  s.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
  s.gpio_cfg.mclk = I2S_GPIO_UNUSED;
  s.gpio_cfg.bclk = placa::kSomBclk;
  s.gpio_cfg.ws = placa::kSomWs;
  s.gpio_cfg.dout = placa::kSomDados;
  s.gpio_cfg.din = I2S_GPIO_UNUSED;
  if (i2s_new_channel(&c, &s_i2s, nullptr) != ESP_OK || i2s_channel_init_std_mode(s_i2s, &s) != ESP_OK) {
    ESP_LOGE("som", "I2S não iniciou; sigo sem som");
    return;
  }
  xTaskCreatePinnedToCore(tarefa, "som", 4096, nullptr, 6, &s_tarefa, 0);
}
void SomEsp::campainha(int volume) {
  s_volume = volume;
  ++s_pedido;
  if (s_tarefa) xTaskNotifyGive(s_tarefa);
}
void SomEsp::parar() { ++s_pedido; }
