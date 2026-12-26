// Portal de configuração: rede própria com senha, no máximo 10 min (o núcleo fecha).
// A página só atende quem está nessa rede e NUNCA devolve a chave guardada.
#include <atomic>
#include <cstring>
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include "portas_esp.h"

namespace {
const char* TAG = "portal";
constexpr uint32_t kIp = 0x0104A8C0;  // 192.168.4.1
httpd_handle_t s_http;
std::string s_rede, s_senha, s_sinal, s_redes;
std::atomic<uint32_t> s_serie{0};     // ímpar = aberto
TaskHandle_t s_tarefa;

std::string html(const std::string& s) {
  std::string r;
  for (char c : s) {
    if (c == '<') r += "&lt;"; else if (c == '>') r += "&gt;"; else if (c == '&') r += "&amp;"; else if (c == '"') r += "&quot;"; else if ((unsigned char)c >= 32) r += c;
  }
  return r;
}
// O servidor escuta em todas as interfaces: recusar quem chega pelo Wi-Fi da casa.
bool pela_rede_do_portal(httpd_req_t* r) {
  sockaddr_in6 a = {};
  socklen_t n = sizeof a;
  if (getsockname(httpd_req_to_sockfd(r), (sockaddr*)&a, &n)) return false;
  uint32_t ip = a.sin6_family == AF_INET ? ((sockaddr_in*)&a)->sin_addr.s_addr : a.sin6_addr.un.u32_addr[3];
  // O lwIP aceita pela interface da casa um pacote endereçado a 192.168.4.1:
  // o endereço de quem chama também tem de ser da rede do portal.
  sockaddr_in6 q = {};
  n = sizeof q;
  if (getpeername(httpd_req_to_sockfd(r), (sockaddr*)&q, &n)) return false;
  uint32_t de = q.sin6_family == AF_INET ? ((sockaddr_in*)&q)->sin_addr.s_addr : q.sin6_addr.un.u32_addr[3];
  return ip == kIp && (de & 0x00FFFFFF) == (kIp & 0x00FFFFFF);
}
bool pelo_nome_certo(httpd_req_t* r) {
  char h[40] = "";
  httpd_req_get_hdr_value_str(r, "Host", h, sizeof h);
  return !strcmp(h, "192.168.4.1") || !strcmp(h, "192.168.4.1:80");
}
void cabecalhos(httpd_req_t* r) {
  httpd_resp_set_type(r, "text/html; charset=utf-8");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  httpd_resp_set_hdr(r, "Content-Security-Policy", "default-src 'none'; style-src 'unsafe-inline'; form-action 'self'; frame-ancestors 'none'");
  httpd_resp_set_hdr(r, "Referrer-Policy", "no-referrer");
}
const char kInicio[] = "<!doctype html><html lang=pt-BR><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>Painel da casa</title>"
    "<style>body{font:17px/1.45 system-ui,sans-serif;max-width:30em;margin:0 auto;padding:20px;background:#0e0f11;color:#f2f3f4}label{display:block;margin:18px 0 4px}"
    "input{width:100%;box-sizing:border-box;font:inherit;padding:12px;border-radius:10px;border:1px solid #555;background:#1b1d20;color:inherit}small{color:#a9aeb5}"
    "button{margin-top:24px;width:100%;font:inherit;font-weight:600;padding:14px;border:0;border-radius:10px;background:#ffb547;color:#1a1205}</style>";

esp_err_t pagina(httpd_req_t* r) {
  if (!pela_rede_do_portal(r)) return httpd_resp_send_err(r, HTTPD_403_FORBIDDEN, "");
  if (!pelo_nome_certo(r) || strcmp(r->uri, "/")) {  // abre sozinha no celular
    httpd_resp_set_status(r, "302 Found");
    httpd_resp_set_hdr(r, "Location", "http://192.168.4.1/");
    return httpd_resp_send(r, nullptr, 0);
  }
  cabecalhos(r);
  std::string p = kInicio;
  p += "<h1>Painel da casa</h1><p>Campo vazio = manter como está.</p><form method=post action=/salvar autocomplete=off><input type=hidden name=sinal value=" + s_sinal +
       "><label for=s>Nome do Wi-Fi (2,4 GHz)</label><input id=s name=ssid maxlength=32 list=redes><datalist id=redes>" + s_redes +
       "</datalist><label for=w>Senha do Wi-Fi</label><input id=w name=senha type=password maxlength=64>"
       "<label for=k>Chave da Tuya</label><input id=k name=chave type=password maxlength=200><small>Começa com sk-. Fica só neste painel.</small>"
       "<label for=c>Ou o código do painel principal</label><input id=c name=codigo maxlength=24 autocapitalize=characters><small>Para um segundo ou terceiro painel, no lugar da chave.</small>"
       "<label for=n>Nome deste painel</label><input id=n name=nome maxlength=30><label for=z>Cidade, para mostrar o clima (opcional)</label><input id=z name=cidade maxlength=60>"
       "<small>Será procurada em Open-Meteo.com. Você escolhe na tela do painel.</small><button>Salvar e testar</button></form></html>";
  return httpd_resp_send(r, p.data(), p.size());
}
std::string campo(const std::string& b, const char* nome) {
  std::string k = std::string(nome) + "=", v;
  size_t i = 0;
  while (b.compare(i, k.size(), k)) {  // começo de cada par nome=valor
    i = b.find('&', i);
    if (i == std::string::npos) return "";
    ++i;
  }
  i += k.size();
  auto hex = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
  for (; i < b.size() && b[i] != '&'; ++i) {
    if (b[i] == '+') v += ' ';
    else if (b[i] == '%' && i + 2 < b.size() && hex(b[i + 1]) >= 0 && hex(b[i + 2]) >= 0) { v += (char)(hex(b[i + 1]) * 16 + hex(b[i + 2])); i += 2; }
    else v += b[i];
  }
  return v;
}
esp_err_t salvar(httpd_req_t* r) {
  if (!pela_rede_do_portal(r) || !pelo_nome_certo(r) || r->content_len > 2048) return httpd_resp_send_err(r, HTTPD_403_FORBIDDEN, "");
  std::string b(r->content_len, '\0');
  size_t n = 0;
  while (n < b.size()) {
    int k = httpd_req_recv(r, &b[n], b.size() - n);
    if (k <= 0) return ESP_FAIL;
    n += k;
  }
  bool ok = !s_sinal.empty() && campo(b, "sinal") == s_sinal;  // só o formulário que saiu daqui
  auto d = std::make_shared<casa::DadosPortal>();
  if (ok) *d = {campo(b, "ssid"), campo(b, "senha"), campo(b, "chave"), campo(b, "codigo"), campo(b, "nome"), campo(b, "cidade")};
  std::fill(b.begin(), b.end(), '\0');
  if (!ok) return httpd_resp_send_err(r, HTTPD_403_FORBIDDEN, "");
  cabecalhos(r);
  std::string p = std::string(kInicio) + "<h1>Testando…</h1><p>Olhe a tela do painel: o resultado aparece lá. Se algo der errado, <a style=color:#ffb547 href=/>volte e corrija</a>.</p></html>";
  httpd_resp_send(r, p.data(), p.size());
  na_app([d] {
    nucleo().ao_portal(*d);
    std::fill(d->chave.begin(), d->chave.end(), '\0');
    std::fill(d->senha.begin(), d->senha.end(), '\0');
  });
  return ESP_OK;
}

// Todo nome vira 192.168.4.1: é o que faz o celular abrir a página sozinho.
void dns(uint32_t serie) {
  int s = socket(AF_INET, SOCK_DGRAM, 0);
  if (s < 0) return;
  sockaddr_in a = {};
  a.sin_family = AF_INET;
  a.sin_port = htons(53);
  a.sin_addr.s_addr = kIp;  // só na rede do portal
  timeval t = {1, 0};
  setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
  if (!bind(s, (sockaddr*)&a, sizeof a)) {
    uint8_t b[320];
    while (serie == s_serie) {
      sockaddr_in de;
      socklen_t dn = sizeof de;
      int n = recvfrom(s, b, 256, 0, (sockaddr*)&de, &dn);
      if (n < 17 || (b[2] & 0x80) || b[4] || b[5] != 1) continue;
      int i = 12;
      while (i < n && b[i]) i += b[i] + 1;
      i += 5;
      if (i > n) continue;
      bool ipv4 = b[i - 3] == 1 && b[i - 4] == 0;
      b[2] = 0x84; b[3] = 0; b[6] = 0; b[7] = ipv4; memset(b + 8, 0, 4);
      if (ipv4) {
        const uint8_t r[] = {0xC0, 12, 0, 1, 0, 1, 0, 0, 0, 10, 0, 4, 192, 168, 4, 1};
        memcpy(b + i, r, sizeof r);
        i += sizeof r;
      }
      sendto(s, b, i, 0, (sockaddr*)&de, dn);
    }
  }
  close(s);
}
void procurar_redes() {
  s_redes.clear();
  if (esp_wifi_scan_start(nullptr, true) != ESP_OK) return;
  uint16_t n = 12;
  std::vector<wifi_ap_record_t> v(n);
  if (esp_wifi_scan_get_ap_records(&n, v.data()) != ESP_OK) return;
  for (int i = 0; i < n; ++i)
    if (v[i].ssid[0]) s_redes += "<option value=\"" + html((const char*)v[i].ssid) + "\">";
}
void parar_http() { if (s_http) { httpd_stop(s_http); s_http = nullptr; } }

void tarefa(void*) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    uint32_t serie = s_serie;
    parar_http();
    if (!(serie & 1)) { esp_wifi_set_mode(WIFI_MODE_STA); s_sinal.clear(); continue; }
    procurar_redes();
    if (serie != s_serie) continue;
    uint8_t x[16];
    esp_fill_random(x, sizeof x);
    s_sinal.clear();
    for (uint8_t k : x) { char h[3]; snprintf(h, 3, "%02x", k); s_sinal += h; }
    wifi_config_t c = {};
    c.ap.ssid_len = s_rede.size();
    memcpy(c.ap.ssid, s_rede.data(), s_rede.size());
    memcpy(c.ap.password, s_senha.data(), s_senha.size());
    c.ap.authmode = WIFI_AUTH_WPA2_PSK;
    c.ap.max_connection = 2;
    if (esp_wifi_set_mode(WIFI_MODE_APSTA) != ESP_OK || esp_wifi_set_config(WIFI_IF_AP, &c) != ESP_OK) { ESP_LOGE(TAG, "rede do portal não subiu"); continue; }
    httpd_config_t h = HTTPD_DEFAULT_CONFIG();
    h.uri_match_fn = httpd_uri_match_wildcard;
    h.lru_purge_enable = true;
    h.max_open_sockets = 4;
    h.stack_size = 6144;
    if (httpd_start(&s_http, &h) != ESP_OK) { ESP_LOGE(TAG, "página do portal não subiu"); s_http = nullptr; continue; }
    httpd_uri_t g = {}, p = {};
    g.uri = "/*"; g.method = HTTP_GET; g.handler = pagina;
    p.uri = "/salvar"; p.method = HTTP_POST; p.handler = salvar;
    httpd_register_uri_handler(s_http, &p);
    httpd_register_uri_handler(s_http, &g);
    dns(serie);  // fica aqui até fechar
    if (serie != s_serie) xTaskNotifyGive(s_tarefa);
  }
}
void acordar() {
  if (!s_tarefa) xTaskCreatePinnedToCore(tarefa, "portal", 5120, nullptr, 3, &s_tarefa, 0);
  xTaskNotifyGive(s_tarefa);
}
}  // namespace

void RedeEsp::abrir_portal(const std::string& rede, const std::string& senha) {
  s_rede = rede;
  s_senha = senha;
  s_serie = (s_serie | 1) + ((s_serie & 1) ? 2 : 0);
  acordar();
}
void RedeEsp::fechar_portal() {
  if (!(s_serie & 1)) return;
  ++s_serie;
  acordar();
}
