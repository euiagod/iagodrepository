// Avisos em tempo real da Tuya. Autorização SEM "Bearer" (02 §6.2).
// Abrir e fechar podem demorar: ficam numa tarefa própria.
#include <atomic>
#include <mutex>
#include "esp_crt_bundle.h"
#include "esp_log.h"
#include "esp_websocket_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "portas_esp.h"
#include "tempos.h"

namespace {
struct Ordem { std::string url; uint32_t serie = 0; bool ha = false; };  // url vazia = fechar
std::mutex s_m;
Ordem s_ordem;  // só a última vale: abrir ou fechar de novo substitui o que esperava
TaskHandle_t s_tarefa;
casa::ICofre* s_cofre;
std::atomic<uint32_t> s_serie{0};
struct Conexao {
  esp_websocket_client_handle_t c = nullptr;
  uint32_t serie = 0;
  std::string texto;
  bool descartar = false, aberto = false, avisou = false;
} s;

void fechou(int codigo) {
  if (s.avisou) return;
  s.avisou = true;
  uint32_t n = s.serie;
  na_app([n, codigo] { if (n == s_serie) nucleo().ao_ws(casa::SituacaoWs::Fechou, codigo); });
}

void evento(void*, esp_event_base_t, int32_t id, void* dados) {
  auto* d = (esp_websocket_event_data_t*)dados;
  uint32_t n = s.serie;
  switch (id) {
    case WEBSOCKET_EVENT_CONNECTED:
      s.aberto = true;
      na_app([n] { if (n == s_serie) nucleo().ao_ws(casa::SituacaoWs::Abriu, 0); });
      break;
    case WEBSOCKET_EVENT_DATA: {
      if (d->op_code == 0x08) break;  // o código vem no evento CLOSED
      if (d->op_code == 0x01 && d->payload_offset == 0) { s.texto.clear(); s.descartar = false; }
      if (d->op_code > 0x02) break;   // ping e pong: o componente responde
      if (!s.descartar && s.texto.size() + d->data_len > casa::tempos::kWsMaxBytes) {
        s.descartar = true;
        s.texto.assign(casa::tempos::kWsMaxBytes + 1, ' ');  // o núcleo conta como descartada
      }
      if (!s.descartar) s.texto.append(d->data_ptr, d->data_len);
      if (d->fin && d->payload_offset + d->data_len >= d->payload_len && !s.texto.empty()) {
        auto t = std::make_shared<std::string>(std::move(s.texto));
        s.texto.clear();
        na_app([n, t] { if (n == s_serie) nucleo().ao_ws_texto(*t); });
      }
      break;
    }
    case WEBSOCKET_EVENT_CLOSED: fechou(d->close_status_code ? d->close_status_code : 1006); break;
    case WEBSOCKET_EVENT_DISCONNECTED:
    case WEBSOCKET_EVENT_FINISH: fechou(d && d->close_status_code ? d->close_status_code : s.aberto ? 1006 : 0); break;
    default: break;
  }
}

void tarefa(void*) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    Ordem o;
    { std::lock_guard<std::mutex> g(s_m); std::swap(o, s_ordem); }
    if (!o.ha) continue;  // já atendida na volta anterior
    if (s.c) {
      s.avisou = true;  // nós é que fechamos
      esp_websocket_client_stop(s.c);
      esp_websocket_client_destroy(s.c);
      s.c = nullptr;
    }
    if (o.url.empty()) continue;
    std::string url = std::move(o.url), cab = "Authorization: " + s_cofre->ler("chave").value_or("") + "\r\n";
    if (o.serie != s_serie) continue;
    s.serie = o.serie;
    s.texto.clear();
    s.aberto = s.avisou = s.descartar = false;
    esp_websocket_client_config_t c = {};
    c.uri = url.c_str();
    c.headers = cab.c_str();
    c.crt_bundle_attach = esp_crt_bundle_attach;
    c.disable_auto_reconnect = true;  // quem decide a hora de voltar é o núcleo
    c.buffer_size = 2048;
    c.task_stack = 8192;
    c.task_prio = 5;
    c.network_timeout_ms = 10000;
    c.ping_interval_sec = 10;
    c.pingpong_timeout_sec = 20;
    s.c = esp_websocket_client_init(&c);
    std::fill(cab.begin(), cab.end(), '\0');
    if (!s.c) { fechou(0); continue; }
    esp_websocket_register_events(s.c, WEBSOCKET_EVENT_ANY, evento, nullptr);
    if (esp_websocket_client_start(s.c) != ESP_OK) fechou(0);
  }
}
void mandar(const std::string& url) {
  { std::lock_guard<std::mutex> g(s_m); s_ordem = {url, ++s_serie, true}; }
  xTaskNotifyGive(s_tarefa);
}
}  // namespace

void WsEsp::iniciar(casa::ICofre* c) {
  s_cofre = c;
  xTaskCreatePinnedToCore(tarefa, "ws_ordens", 5120, nullptr, 4, &s_tarefa, 0);
}
void WsEsp::abrir(const std::string& url) { mandar(url); }
void WsEsp::fechar() { mandar(""); }
