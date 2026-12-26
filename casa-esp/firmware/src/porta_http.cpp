// HTTPS com certificado, nome e validade conferidos. Duas tarefas: a foto lenta
// (outro domínio, SEM a chave) não segura a luz.
#include <cstring>
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "portas_esp.h"

using casa::PedidoHttp;
using casa::RespostaHttp;

namespace {
const char* TAG = "http";
// Quem esperou na fila além do prazo já foi dado como perdido pelo núcleo: não
// pode sair depois, ou a luz acende sozinha após "Não deu certo".
struct Item { PedidoHttp p; int64_t vence; };
QueueHandle_t s_fila[2];
casa::ICofre* s_cofre;
constexpr int64_t kOcioso = 20 * 1000000LL;  // servidor costuma fechar antes; refazer é mais seguro

int64_t ms() { return esp_timer_get_time() / 1000; }

struct Cabecalhos { int retry = -1; std::string destino; bool fechar = false; };
esp_err_t evento(esp_http_client_event_t* e) {
  if (e->event_id == HTTP_EVENT_ON_HEADER && e->user_data) {
    auto& c = *(Cabecalhos*)e->user_data;
    if (!strcasecmp(e->header_key, "Retry-After") && e->header_value[0] >= '0' && e->header_value[0] <= '9') c.retry = atoi(e->header_value);
    if (!strcasecmp(e->header_key, "Connection") && !strcasecmp(e->header_value, "close")) c.fechar = true;
    if (!strcasecmp(e->header_key, "Location")) c.destino = e->header_value;
  }
  return ESP_OK;
}

esp_http_client_handle_t criar(const std::string& url, Cabecalhos* c, int limite) {
  esp_http_client_config_t h = {};
  h.url = url.c_str();
  h.crt_bundle_attach = esp_crt_bundle_attach;
  h.event_handler = evento;
  h.user_data = c;
  h.disable_auto_redirect = true;
  h.keep_alive_enable = true;
  h.timeout_ms = limite;
  h.buffer_size = 2048;
  h.buffer_size_tx = 2048;
  h.transport_type = HTTP_TRANSPORT_OVER_SSL;
  return esp_http_client_init(&h);
}

// Uma troca. Status 0 = rede/TLS falhou, estourou o prazo ou o tamanho.
int trocar(esp_http_client_handle_t c, const PedidoHttp& p, std::vector<uint8_t>& corpo) {
  int64_t fim = ms() + p.limite_ms;
  esp_err_t e = esp_http_client_open(c, p.corpo.size());
  if (e != ESP_OK) { ESP_LOGW(TAG, "não abriu: %s", esp_err_to_name(e)); return 0; }
  if (!p.corpo.empty() && esp_http_client_write(c, p.corpo.data(), p.corpo.size()) != (int)p.corpo.size()) return 0;
  int64_t n = esp_http_client_fetch_headers(c);
  if (n < 0) return 0;
  int st = esp_http_client_get_status_code(c);
  if (n > (int64_t)p.max_bytes) return 0;
  if (n > 0) corpo.reserve(n);
  uint8_t b[1024];
  for (;;) {
    if (ms() > fim) return 0;
    int k = esp_http_client_read(c, (char*)b, sizeof b);
    if (k < 0) return 0;
    if (k == 0) break;
    if (corpo.size() + k > p.max_bytes) return 0;
    corpo.insert(corpo.end(), b, b + k);
  }
  return esp_http_client_is_complete_data_received(c) ? st : 0;
}

bool so_https(const std::string& u) { return !u.compare(0, 8, "https://"); }

void tarefa_api(void*) {
  esp_http_client_handle_t c = nullptr;
  Cabecalhos cab;
  int64_t usado = 0;
  for (;;) {
    Item* item;
    xQueueReceive(s_fila[0], &item, portMAX_DELAY);
    PedidoHttp* p = &item->p;
    auto r = std::make_shared<RespostaHttp>();
    r->id = p->id;
    std::string chave = s_cofre->ler("chave").value_or("");
    if (ms() < item->vence && so_https(p->url) && !chave.empty()) {
      if (c && esp_timer_get_time() - usado > kOcioso) { esp_http_client_cleanup(c); c = nullptr; }
      for (int vez = 0; vez < 2; ++vez) {
        bool nova = !c;
        cab = {};
        r->corpo.clear();
        if (nova) c = criar(p->url, &cab, p->limite_ms);
        if (!c) break;
        esp_http_client_set_url(c, p->url.c_str());
        esp_http_client_set_timeout_ms(c, p->limite_ms);
        esp_http_client_set_method(c, p->post ? HTTP_METHOD_POST : HTTP_METHOD_GET);
        esp_http_client_set_header(c, "Authorization", ("Bearer " + chave).c_str());
        if (p->post) esp_http_client_set_header(c, "Content-Type", "application/json");
        else esp_http_client_delete_header(c, "Content-Type");
        r->status = trocar(c, *p, r->corpo);
        r->retry_after_s = cab.retry;
        if (r->status && !cab.fechar) break;
        bool veio = r->status;  // com "Connection: close", reaproveitar faria o próximo comando falhar
        esp_http_client_cleanup(c);
        c = nullptr;
        // Conexão velha que morreu: só leitura pode repetir sem risco.
        if (veio || nova || p->post) break;
      }
      usado = esp_timer_get_time();
    }
    std::fill(chave.begin(), chave.end(), '\0');
    delete item;
    na_app([r] { nucleo().ao_http(std::move(*r)); });
  }
}

void tarefa_foto(void*) {
  for (;;) {
    Item* item;
    xQueueReceive(s_fila[1], &item, portMAX_DELAY);
    PedidoHttp* p = &item->p;
    auto r = std::make_shared<RespostaHttp>();
    r->id = p->id;
    for (int salto = 0; salto <= 2 && ms() < item->vence && so_https(p->url); ++salto) {  // no máximo 2 redirecionamentos
      Cabecalhos cab;
      esp_http_client_handle_t c = criar(p->url, &cab, p->limite_ms);
      if (!c) break;
      r->corpo.clear();
      r->status = trocar(c, *p, r->corpo);
      if (!r->status) {
        int tls = 0, marcas = 0;
        esp_http_client_get_and_clear_last_tls_error(c, &tls, &marcas);
        if (marcas) ESP_LOGW(TAG, "certificado do domínio da foto recusado (0x%x)", marcas);
      }
      esp_http_client_cleanup(c);
      if (r->status < 300 || r->status >= 400) break;
      p->url = cab.destino;
      r->status = 0;
    }
    delete item;
    na_app([r] { nucleo().ao_http(std::move(*r)); });
  }
}
}  // namespace

void HttpEsp::iniciar(casa::ICofre* c) {
  s_cofre = c;
  for (auto& f : s_fila) f = xQueueCreate(8, sizeof(Item*));
  xTaskCreatePinnedToCore(tarefa_api, "http_api", 10240, nullptr, 5, nullptr, 0);
  xTaskCreatePinnedToCore(tarefa_foto, "http_imagem", 10240, nullptr, 4, nullptr, 0);
}
void HttpEsp::enviar(PedidoHttp p) {
  int64_t vence = ms() + p.limite_ms;
  auto* x = new Item{std::move(p), vence};
  // Fila cheia: o núcleo percebe pelo prazo e segue.
  if (xQueueSend(s_fila[x->p.com_chave ? 0 : 1], &x, 0) != pdTRUE) delete x;
}
void HttpEsp::cancelar(casa::IdPedido) {}  // o núcleo só cancela depois do prazo, e aí "vence" já barrou
