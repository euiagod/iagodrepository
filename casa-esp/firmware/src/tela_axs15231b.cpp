// Tela em QSPI. O chip exige o quadro inteiro, de cima para baixo, e é "em pé":
// a LVGL desenha 480×320 na PSRAM e aqui giramos e enviamos faixa por faixa.
#include <algorithm>
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_lcd_axs15231b.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_timer.h"
#include "medidor.h"
#include "placa.h"
#include "portas_esp.h"

namespace {
const char* TAG = "tela";
constexpr int kL = 480, kA = 320;            // como a LVGL vê
constexpr int kNL = 320, kNA = 480;          // como o chip vê
constexpr int kFaixa = 40;                   // linhas do chip por envio
constexpr size_t kBytesFaixa = kNL * kFaixa * 2;
static_assert(kNA % kFaixa == 0);
esp_lcd_panel_handle_t s_painel;
esp_lcd_panel_io_handle_t s_io;
SemaphoreHandle_t s_livre, s_te;
uint16_t* s_faixa[2];
uint16_t* s_quadro;

bool IRAM_ATTR enviou(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void*) {
  BaseType_t acordou = pdFALSE;
  xSemaphoreGiveFromISR(s_livre, &acordou);
  return acordou == pdTRUE;
}
void IRAM_ATTR te(void*) {
  BaseType_t acordou = pdFALSE;
  xSemaphoreGiveFromISR(s_te, &acordou);
  if (acordou) portYIELD_FROM_ISR();
}
esp_err_t comando(uint8_t c, const uint8_t* d, size_t n) {
  return esp_lcd_panel_io_tx_param(s_io, 0x02 << 24 | c << 8, d, n);
}

// Lê a PSRAM em linhas seguidas (rápido) e espalha na RAM interna, já com os
// bytes na ordem do chip.
void girar(const uint16_t* q, int ny0, uint16_t* o) {
  for (int y = 0; y < kA; ++y) {
    int nx = placa::kGirar180 ? y : kNL - 1 - y;
    const uint16_t* l = q + y * kL;
    if (placa::kGirar180) {
      for (int k = 0; k < kFaixa; ++k) o[k * kNL + nx] = __builtin_bswap16(l[kL - 1 - (ny0 + k)]);
    } else {
      l += ny0;
      for (int k = 0; k < kFaixa; ++k) o[k * kNL + nx] = __builtin_bswap16(l[k]);
    }
  }
}

// Modo DIRECT: a LVGL redesenha só o que mudou no quadro da PSRAM e chama aqui
// uma vez por área. Só na última mandamos o quadro (o chip o quer inteiro).
int s_fim = 0;  // última linha do chip que mudou
void descarregar(lv_display_t* d, const lv_area_t* a, uint8_t*) {
  medidor::area(lv_area_get_width(a), lv_area_get_height(a));
  s_fim = std::max(s_fim, (int)(placa::kGirar180 ? kNA - a->x1 : a->x2 + 1));
  if (!lv_display_flush_is_last(d)) return lv_display_flush_ready(d);
  medidor::fim_desenho();
  int64_t t = esp_timer_get_time();
  int ate = placa::kPararNaUltimaLinha ? std::min(kNA, (s_fim + kFaixa - 1) / kFaixa * kFaixa) : kNA;
  s_fim = 0;
  if (s_te) {  // começa no apagamento vertical, para a imagem não rasgar
    xSemaphoreTake(s_te, 0);
    xSemaphoreTake(s_te, pdMS_TO_TICKS(20));
  }
  static int vez = 0;
  for (int i = 0; i * kFaixa < ate; ++i) {
    xSemaphoreTake(s_livre, portMAX_DELAY);
    uint16_t* f = s_faixa[vez];  // os envios terminam em ordem: a livre é sempre a mais antiga
    girar(s_quadro, i * kFaixa, f);
    if (esp_lcd_panel_draw_bitmap(s_painel, 0, i * kFaixa, kNL, (i + 1) * kFaixa, f) == ESP_OK) vez ^= 1;
    else xSemaphoreGive(s_livre);
  }
  medidor::enviado((uint32_t)(esp_timer_get_time() - t), (uint32_t)(ate * kNL * 2));  // inclui a espera do TE
  lv_display_flush_ready(d);
}
}  // namespace

bool TelaEsp::iniciar() {
  brilho(0);  // sem lixo na tela enquanto liga
  s_livre = xSemaphoreCreateCounting(2, 2);
  for (auto& f : s_faixa) f = (uint16_t*)heap_caps_malloc(kBytesFaixa, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  s_quadro = (uint16_t*)heap_caps_aligned_calloc(64, 1, kL * kA * 2, MALLOC_CAP_SPIRAM);
  if (!s_faixa[0] || !s_faixa[1] || !s_quadro) {
    ESP_LOGE(TAG, "sem memória para a tela (PSRAM ausente?)");
    return false;
  }
  spi_bus_config_t b = {};  // o mesmo que AXS15231B_PANEL_BUS_QSPI_CONFIG, que só compila em C
  b.sclk_io_num = placa::kTelaClk;
  b.data0_io_num = placa::kTelaD0;
  b.data1_io_num = placa::kTelaD1;
  b.data2_io_num = placa::kTelaD2;
  b.data3_io_num = placa::kTelaD3;
  b.data4_io_num = b.data5_io_num = b.data6_io_num = b.data7_io_num = -1;
  b.max_transfer_sz = (int)kBytesFaixa;
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &b, SPI_DMA_CH_AUTO));
  esp_lcd_panel_io_spi_config_t c = AXS15231B_PANEL_IO_QSPI_CONFIG(placa::kTelaCs, enviou, nullptr);
  c.pclk_hz = placa::kTelaHz;
  ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &c, &s_io));
  axs15231b_vendor_config_t v = {};
  v.flags.use_qspi_interface = 1;
  esp_lcd_panel_dev_config_t p = {};
  p.reset_gpio_num = GPIO_NUM_NC;
  p.rgb_ele_order = placa::kTelaBgr ? LCD_RGB_ELEMENT_ORDER_BGR : LCD_RGB_ELEMENT_ORDER_RGB;
  p.bits_per_pixel = 16;
  p.vendor_config = &v;
  ESP_ERROR_CHECK(esp_lcd_new_panel_axs15231b(s_io, &p, &s_painel));
  ESP_ERROR_CHECK(esp_lcd_panel_reset(s_painel));
  ESP_ERROR_CHECK(esp_lcd_panel_init(s_painel));
  if (placa::kTelaCorInvertida) esp_lcd_panel_invert_color(s_painel, true);
  esp_lcd_panel_disp_on_off(s_painel, true);
  if (placa::kTelaTe != GPIO_NUM_NC) {
    const uint8_t so_v = 0;
    comando(0x35, &so_v, 1);  // TEON
    s_te = xSemaphoreCreateBinary();
    gpio_config_t g = {};
    g.pin_bit_mask = 1ULL << placa::kTelaTe;
    g.mode = GPIO_MODE_INPUT;
    g.intr_type = GPIO_INTR_POSEDGE;
    gpio_config(&g);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(placa::kTelaTe, te, nullptr);
  }
  return true;
}

lv_display_t* criar_tela_lvgl() {
  lv_display_t* d = lv_display_create(kL, kA);
  lv_display_set_color_format(d, LV_COLOR_FORMAT_RGB565);
  lv_display_set_flush_cb(d, descarregar);
  lv_display_set_buffers(d, s_quadro, nullptr, kL * kA * 2, LV_DISPLAY_RENDER_MODE_DIRECT);
  return d;
}
