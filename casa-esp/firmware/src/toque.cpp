#include "driver/i2c_master.h"
#include "esp_lcd_axs15231b.h"
#include "esp_lcd_panel_io.h"
#include "esp_log.h"
#include "placa.h"
#include "portas_esp.h"

static esp_lcd_touch_handle_t s_toque;

static void ler(lv_indev_t*, lv_indev_data_t* o) {
  static lv_point_t ultimo = {0, 0};
  esp_lcd_touch_point_data_t t[1] = {};
  uint8_t n = 0;
  bool ok = esp_lcd_touch_read_data(s_toque) == ESP_OK && esp_lcd_touch_get_data(s_toque, t, &n, 1) == ESP_OK;
  if (ok && n && t[0].x < 320 && t[0].y < 480) {  // mesma rotação da tela
    ultimo.x = placa::kGirar180 ? 479 - t[0].y : t[0].y;
    ultimo.y = placa::kGirar180 ? t[0].x : 319 - t[0].x;
    o->state = LV_INDEV_STATE_PRESSED;
  } else {
    o->state = LV_INDEV_STATE_RELEASED;
  }
  o->point = ultimo;
}

bool iniciar_toque(lv_display_t* d) {
  i2c_master_bus_config_t b = {};
  b.i2c_port = I2C_NUM_0;
  b.sda_io_num = placa::kToqueSda;
  b.scl_io_num = placa::kToqueScl;
  b.clk_source = I2C_CLK_SRC_DEFAULT;
  b.glitch_ignore_cnt = 7;
  b.flags.enable_internal_pullup = true;
  i2c_master_bus_handle_t bus;
  esp_lcd_panel_io_handle_t io;
  esp_lcd_panel_io_i2c_config_t c = ESP_LCD_TOUCH_IO_I2C_AXS15231B_CONFIG_EX(placa::kToqueHz);
  esp_lcd_touch_config_t t = {};
  t.x_max = 320;
  t.y_max = 480;
  t.rst_gpio_num = GPIO_NUM_NC;
  t.int_gpio_num = GPIO_NUM_NC;
  if (i2c_new_master_bus(&b, &bus) != ESP_OK || esp_lcd_new_panel_io_i2c(bus, &c, &io) != ESP_OK ||
      esp_lcd_touch_new_i2c_axs15231b(io, &t, &s_toque) != ESP_OK) {
    ESP_LOGE("toque", "toque não iniciou");
    return false;
  }
  lv_indev_t* i = lv_indev_create();
  lv_indev_set_type(i, LV_INDEV_TYPE_POINTER);
  lv_indev_set_display(i, d);
  lv_indev_set_read_cb(i, ler);
  return true;
}
