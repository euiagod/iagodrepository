// Liga tudo. Uma única tarefa ("app") usa o núcleo e a LVGL; as outras só
// conversam com ela por na_app().
#include <deque>
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "medidor.h"
#include "portas_esp.h"
#include "registro.h"
#include "ui.h"

namespace {
QueueHandle_t s_fila;
TaskHandle_t s_app;
std::deque<std::function<void()>> s_proprios;  // pedidos da própria tarefa "app"; só ela mexe
casa::Nucleo* s_nucleo;
RelogioEsp s_relogio;
AleatorioEsp s_aleatorio;
TelaEsp s_tela;
SomEsp s_som;
JpegEsp s_jpeg;
CofreNvs s_cofre;
HttpEsp s_http;
WsEsp s_ws;
LanEsp s_lan;
RedeEsp s_rede;

void medir() {  // para acompanhar no "pio device monitor"
  static int64_t prox = 0, memoria = 0;
  int64_t t = s_relogio.agora();
  if (t >= prox) {
    prox = t + 10000;
    if (medidor::ver().quadros >= 5) ESP_LOGI("tela", "%s", medidor::linha().c_str());
    medidor::zerar();
  }
  if (t >= memoria) {
    memoria = t + 60000;
    ESP_LOGI("memoria", "interna livre %u (menor %u, maior bloco %u), PSRAM livre %u, pilha app livre %u", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
             (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL),
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM), (unsigned)uxTaskGetStackHighWaterMark(nullptr));
  }
}

void app(void*) {
  s_app = xTaskGetCurrentTaskHandle();
  casa::definir_registro([](const std::string& s) { ESP_LOGI("casa", "%s", s.c_str()); });  // já vem sem segredos
  s_cofre.iniciar();
  bool tela = s_tela.iniciar();
  lv_init();
  lv_tick_set_cb([]() -> uint32_t { return (uint32_t)(esp_timer_get_time() / 1000); });
  medidor::relogio([]() -> uint64_t { return esp_timer_get_time(); });
  if (tela) {
    iniciar_toque(criar_tela_lvgl());
    ui::iniciar({[](const casa::Intencao& i) { return s_nucleo->executar(i); }, [](const std::string& t) { return s_nucleo->foto(t); },
                 [](bool r) { s_nucleo->definir_repouso(r); }});
    lv_timer_handler();
  }
  s_som.iniciar();
  s_rede.iniciar();
  s_http.iniciar(&s_cofre);
  s_ws.iniciar(&s_cofre);
  s_lan.iniciar();
  s_nucleo = new casa::Nucleo(casa::Portas{s_http, s_ws, s_relogio, s_aleatorio, s_som, s_tela, s_jpeg, s_cofre, s_lan, s_rede});
  s_nucleo->iniciar();
  uint32_t espera = 0;
  ESP_ERROR_CHECK_WITHOUT_ABORT(esp_task_wdt_add(nullptr));  // parada por 60 s = reiniciar sozinho
  for (;;) {
    esp_task_wdt_reset();
    std::function<void()>* f;
    while (xQueueReceive(s_fila, &f, pdMS_TO_TICKS(espera)) == pdTRUE) {
      (*f)();
      delete f;
      espera = 0;
    }
    while (!s_proprios.empty()) {
      auto g = std::move(s_proprios.front());
      s_proprios.pop_front();
      g();
    }
    s_nucleo->passo();
    if (tela) {
      ui::passo(s_nucleo->estado());
      espera = lv_timer_handler();
    }
    if (!tela || espera > 20) espera = 20;
    if (espera < 1 || !s_proprios.empty()) espera = 1;  // deixa a tarefa ociosa respirar
    medir();
  }
}
}  // namespace

void na_app(std::function<void()> f) {
  // A própria "app" esperando lugar na fila que só ela esvazia travaria o painel para sempre.
  if (xTaskGetCurrentTaskHandle() == s_app) { s_proprios.push_back(std::move(f)); return; }
  auto* p = new std::function<void()>(std::move(f));
  xQueueSend(s_fila, &p, portMAX_DELAY);
}
casa::Nucleo& nucleo() { return *s_nucleo; }

extern "C" void app_main() {
  s_fila = xQueueCreate(64, sizeof(std::function<void()>*));
  xTaskCreatePinnedToCore(app, "app", 20480, nullptr, 5, nullptr, 1);
}
