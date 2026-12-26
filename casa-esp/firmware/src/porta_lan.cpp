// Transporte entre painéis: WebSocket na rede local, achado por mDNS.
// Aqui só passam quadros já cifrados pelo núcleo; esta porta não os entende.
#include <atomic>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include "esp_heap_caps.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_websocket_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/task.h"
#include "mdns.h"
#include "portas_esp.h"
#include "tempos.h"

namespace {
const char* TAG = "lan";
constexpr uint16_t kPorta = 8377;
constexpr size_t kMax = 64 * 1024, kFila = 64;
struct Cliente {  // ligação a um principal ou reserva
  esp_websocket_client_handle_t c = nullptr;
  std::string id, texto;
  std::atomic<bool> aberto{false}, morto{false};
};
std::mutex s_q;         // o que o núcleo pediu: s_seguir, s_servir, s_id, s_fila. Nunca preso durante rede.
std::mutex s_m;         // s_cli e s_http; preso durante um envio (o núcleo não o usa)
std::map<std::string, std::unique_ptr<Cliente>> s_cli;
std::vector<std::string> s_seguir;
bool s_servir = false;
std::string s_id;
std::deque<std::pair<std::string, std::string>> s_fila;
httpd_handle_t s_http;  // só a tarefa "lan" cria e destrói, com s_m preso
TaskHandle_t s_lan, s_envio;

void chegou(const std::string& de, std::string t) {
  auto p = std::make_shared<std::string>(std::move(t));
  na_app([de, p] { nucleo().ao_lan(de, *p); });
}

// ---- servidor ----
std::map<int, std::string> s_partes;  // mensagens que chegam em pedaços; só a tarefa do servidor mexe
esp_err_t ws(httpd_req_t* r) {
  int fd = httpd_req_to_sockfd(r);
  if (r->method == HTTP_GET) { s_partes.erase(fd); return ESP_OK; }  // aperto de mão
  httpd_ws_frame_t f = {};
  esp_err_t e = httpd_ws_recv_frame(r, &f, 0);
  if (e != ESP_OK) return e;
  if (f.len > kMax) return ESP_FAIL;  // derruba
  std::string t(f.len, '\0');
  f.payload = (uint8_t*)t.data();
  if (f.len && (e = httpd_ws_recv_frame(r, &f, f.len)) != ESP_OK) return e;
  if (f.type != HTTPD_WS_TYPE_TEXT && f.type != HTTPD_WS_TYPE_CONTINUE) return ESP_OK;
  if (f.type == HTTPD_WS_TYPE_TEXT) s_partes.erase(fd);
  else if (!s_partes.count(fd)) return ESP_OK;  // continuação de algo que não é texto
  if (!f.final || f.type == HTTPD_WS_TYPE_CONTINUE) {
    std::string& x = s_partes[fd];
    if (x.size() + t.size() > kMax) { s_partes.erase(fd); return ESP_FAIL; }
    x += t;
    if (!f.final) return ESP_OK;
    t = std::move(x);
    s_partes.erase(fd);
  }
  if (!t.empty()) chegou("#" + std::to_string(fd), std::move(t));
  return ESP_OK;
}
void ajustar_servidor() {
  bool quer;
  std::string id;
  { std::lock_guard<std::mutex> g(s_q); quer = s_servir; id = s_id; }
  if (quer == (s_http != nullptr)) return;
  if (!quer) {
    mdns_service_remove("_casaesp", "_tcp");
    httpd_handle_t h = s_http;
    { std::lock_guard<std::mutex> g(s_m); s_http = nullptr; }
    httpd_stop(h);
    return;
  }
  httpd_config_t h = HTTPD_DEFAULT_CONFIG();
  h.server_port = kPorta;
  h.ctrl_port = ESP_HTTPD_DEF_CTRL_PORT + 1;  // o portal usa a outra
  h.max_open_sockets = 4;
  h.lru_purge_enable = true;
  h.stack_size = 5120;
  h.keep_alive_enable = true;
  h.task_caps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;  // esta tarefa não lê nem grava a flash
  s_partes.clear();
  httpd_handle_t n = nullptr;
  if (httpd_start(&n, &h) != ESP_OK) { ESP_LOGE(TAG, "servidor não subiu"); return; }
  httpd_uri_t u = {};
  u.uri = "/lan";
  u.method = HTTP_GET;
  u.handler = ws;
  u.is_websocket = true;
  httpd_register_uri_handler(n, &u);
  mdns_txt_item_t x[] = {{"id", id.c_str()}};
  mdns_service_add(nullptr, "_casaesp", "_tcp", kPorta, x, 1);
  std::lock_guard<std::mutex> g(s_m);
  s_http = n;
}

// ---- cliente ----
void evento(void* arg, esp_event_base_t, int32_t id, void* dados) {
  auto* c = (Cliente*)arg;
  auto* d = (esp_websocket_event_data_t*)dados;
  if (id == WEBSOCKET_EVENT_CONNECTED) c->aberto = true;
  if (id == WEBSOCKET_EVENT_DISCONNECTED || id == WEBSOCKET_EVENT_CLOSED || id == WEBSOCKET_EVENT_FINISH) { c->aberto = false; c->morto = true; }
  if (id != WEBSOCKET_EVENT_DATA || d->op_code > 1) return;
  if (d->payload_offset == 0 && d->op_code == 1) c->texto.clear();
  if (c->texto.size() + d->data_len > kMax) { c->morto = true; return; }
  c->texto.append(d->data_ptr, d->data_len);
  if (d->fin && d->payload_offset + d->data_len >= d->payload_len && !c->texto.empty()) chegou(c->id, std::move(c->texto));
}
bool quero(const std::vector<std::string>& seguir, const std::string& id) {
  for (auto& x : seguir) if (x == "*" || x == id) return true;
  return false;
}
void largar(std::unique_ptr<Cliente> c) {
  esp_websocket_client_stop(c->c);
  esp_websocket_client_destroy(c->c);
}
void ajustar_clientes() {
  std::vector<std::unique_ptr<Cliente>> fora;
  bool procurar;
  std::vector<std::string> seguir;
  std::string eu;
  { std::lock_guard<std::mutex> g(s_q); seguir = s_seguir; eu = s_id; }
  {
    std::lock_guard<std::mutex> g(s_m);
    for (auto it = s_cli.begin(); it != s_cli.end();) {
      if (it->second->morto || !quero(seguir, it->first)) { fora.push_back(std::move(it->second)); it = s_cli.erase(it); }
      else ++it;
    }
    procurar = false;
    for (auto& x : seguir) if (x == "*" || !s_cli.count(x)) procurar = true;
  }
  for (auto& c : fora) largar(std::move(c));
  if (!procurar) return;
  mdns_result_t* v = nullptr;
  if (mdns_query_ptr("_casaesp", "_tcp", 1500, 8, &v) != ESP_OK) return;
  for (auto* r = v; r; r = r->next) {
    std::string id;
    for (size_t i = 0; i < r->txt_count; ++i) if (!strcmp(r->txt[i].key, "id") && r->txt[i].value) id = r->txt[i].value;
    uint32_t ip = 0;
    for (auto* a = r->addr; a; a = a->next) if (a->addr.type == ESP_IPADDR_TYPE_V4) ip = a->addr.u_addr.ip4.addr;
    std::lock_guard<std::mutex> g(s_m);
    if (id.empty() || id.size() > 32 || !ip || id == eu || !quero(seguir, id) || s_cli.count(id) || s_cli.size() >= 4) continue;
    esp_ip4_addr_t e = {ip};
    char u[48];
    snprintf(u, sizeof u, "ws://" IPSTR ":%u/lan", IP2STR(&e), r->port);
    esp_websocket_client_config_t c = {};
    c.uri = u;
    c.disable_auto_reconnect = true;  // o endereço pode mudar: melhor procurar de novo
    c.buffer_size = 2048;
    c.task_stack = 5120;
    c.network_timeout_ms = 4000;
    c.ping_interval_sec = 5;
    c.pingpong_timeout_sec = 15;
    auto n = std::make_unique<Cliente>();
    n->id = id;
    n->c = esp_websocket_client_init(&c);
    if (!n->c) continue;
    esp_websocket_register_events(n->c, WEBSOCKET_EVENT_ANY, evento, n.get());
    if (esp_websocket_client_start(n->c) != ESP_OK) n->morto = true;
    s_cli[id] = std::move(n);
  }
  mdns_query_results_free(v);
}

void tarefa_lan(void*) {
  for (;;) {
    ajustar_servidor();
    ajustar_clientes();
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(3000));
  }
}
void tarefa_envio(void*) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    for (;;) {
      std::string para, t;
      {
        std::lock_guard<std::mutex> q(s_q);
        if (s_fila.empty()) break;
        para = std::move(s_fila.front().first);
        t = std::move(s_fila.front().second);
        s_fila.pop_front();
      }
      std::unique_lock<std::mutex> g(s_m);
      if (para[0] == '#') {
        httpd_handle_t h = s_http;  // s_m continua preso: httpd_stop não corre no meio do envio
        if (!h) continue;
        httpd_ws_frame_t f = {};
        f.final = true;
        f.type = HTTPD_WS_TYPE_TEXT;
        f.payload = (uint8_t*)t.data();
        f.len = t.size();
        int fd = atoi(para.c_str() + 1);
        if (httpd_ws_get_fd_info(h, fd) == HTTPD_WS_CLIENT_WEBSOCKET && httpd_ws_send_data(h, fd, &f) != ESP_OK) httpd_sess_trigger_close(h, fd);
        continue;
      }
      for (auto& [id, c] : s_cli)  // preso: ninguém destrói o cliente no meio do envio
        if ((para == "*" || para == id) && c->aberto && esp_websocket_client_send_text(c->c, t.data(), t.size(), pdMS_TO_TICKS(1500)) < 0) c->morto = true;
    }
  }
}
void acordar() { if (s_lan) xTaskNotifyGive(s_lan); }
}  // namespace

void LanEsp::iniciar() {
  uint32_t r;
  AleatorioEsp().preencher((uint8_t*)&r, sizeof r);
  char h[24];
  snprintf(h, sizeof h, "painel-%06lx", (unsigned long)(r & 0xFFFFFF));
  if (mdns_init() == ESP_OK) mdns_hostname_set(h);
  // Pilhas na PSRAM: só pode quem nunca lê nem grava a flash (cofre incluído).
  xTaskCreatePinnedToCoreWithCaps(tarefa_lan, "lan", 5120, nullptr, 3, &s_lan, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  xTaskCreatePinnedToCoreWithCaps(tarefa_envio, "lan_envio", 4096, nullptr, 4, &s_envio, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
}
void LanEsp::enviar(const std::string& para, const std::string& q) {
  if (para.empty()) return;
  {
    std::lock_guard<std::mutex> g(s_q);
    if (s_fila.size() >= kFila) s_fila.pop_front();  // a sessão percebe o buraco e se refaz
    s_fila.push_back({para, q});
  }
  xTaskNotifyGive(s_envio);
}
void LanEsp::servir(bool l, const std::string& id) {
  { std::lock_guard<std::mutex> g(s_q); if (s_servir == l && (!l || s_id == id)) return; s_servir = l; if (!id.empty()) s_id = id; }
  acordar();
}
void LanEsp::seguir(const std::vector<std::string>& v) {
  { std::lock_guard<std::mutex> g(s_q); if (s_seguir == v) return; s_seguir = v; }
  acordar();
}
