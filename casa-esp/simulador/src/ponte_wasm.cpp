// O que o JavaScript vê (doc 03, 5.4 e extras no README). Um painel por instância.
#include <emscripten.h>
#include <malloc.h>
#include <deque>
#include "contrato_json.h"
#include "lvgl.h"
#include "medidor.h"
#include "mundo_falso.h"
#include "registro.h"
#include "ui.h"
using namespace casa;

namespace {
std::unique_ptr<PainelFalso> P;
alignas(64) uint16_t g_quadro[480 * 320];
std::string g_saida;
std::deque<std::string> g_log;
int g_x = 0, g_y = 0;
bool g_dedo = false;
const char* devolver(std::string s) { g_saida = std::move(s); return g_saida.c_str(); }
std::string em_texto(const JsonDocument& d) { std::string s; serializeJson(d, s); return s; }
uint64_t us() { return (uint64_t)(emscripten_get_now() * 1000); }

void descarregar(lv_display_t* d, const lv_area_t* a, uint8_t*) {
  medidor::area(lv_area_get_width(a), lv_area_get_height(a));
  if (lv_display_flush_is_last(d)) {
    medidor::fim_desenho();
    medidor::enviado(0, sizeof g_quadro);  // na placa vai sempre o quadro inteiro
  }
  lv_display_flush_ready(d);
}
void uma_volta(Ms q) {
  P->passo(q);
  if (!P->ligado) return;
  ui::passo(P->e());
  lv_timer_handler();
}
}  // namespace

extern "C" {
EMSCRIPTEN_KEEPALIVE void casa_iniciar(const char* json) {
  JsonDocument d;
  deserializeJson(d, json);
  OpcoesPainel o;
  o.id = d["painel"] | "p1";
  o.papel = d["papel"] | "sozinho";
  o.nome = d["nome"] | (o.id == "p2" ? "Painel da cozinha" : "Painel da sala");
  o.configurado = d["configurado"] | true;
  o.pede_foto = d["pede_foto"] | true;
  o.semente = d["semente"] | 1u;
  definir_registro([](const std::string& s) { g_log.push_back(s); if (g_log.size() > 500) g_log.pop_front(); });
  P = std::make_unique<PainelFalso>(o);
  lv_init();
  lv_tick_set_cb([]() -> uint32_t { return (uint32_t)P->t; });
  medidor::relogio(us);
  lv_display_t* t = lv_display_create(480, 320);
  lv_display_set_color_format(t, LV_COLOR_FORMAT_RGB565);
  lv_display_set_buffers(t, g_quadro, nullptr, sizeof g_quadro, LV_DISPLAY_RENDER_MODE_DIRECT);
  lv_display_set_flush_cb(t, descarregar);
  lv_indev_t* i = lv_indev_create();
  lv_indev_set_type(i, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(i, [](lv_indev_t*, lv_indev_data_t* o) {
    o->point.x = g_x;
    o->point.y = g_y;
    o->state = g_dedo ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
  });
  ui::iniciar({[](const Intencao& i) { return P->n().executar(i); }, [](const std::string& t) { return P->n().foto(t); }, [](bool r) { P->n().definir_repouso(r); }});
  lv_timer_handler();
}
// Saltos longos usam passos maiores: o núcleo é o mesmo, só se desenha menos.
EMSCRIPTEN_KEEPALIVE void casa_tick(double ms) {
  Ms falta = (Ms)ms, passo = falta > 600000 ? 250 : falta > 60000 ? 100 : 20;
  while (falta > 0) { Ms q = std::min(passo, falta); uma_volta(q); falta -= q; }
}
EMSCRIPTEN_KEEPALIVE uint16_t* casa_quadro() { return g_quadro; }
EMSCRIPTEN_KEEPALIVE void casa_dedo(int x, int y, int apertado) { g_x = x; g_y = y; g_dedo = apertado; }
EMSCRIPTEN_KEEPALIVE const char* casa_estado() { return devolver(estado_para_json(P->e())); }
EMSCRIPTEN_KEEPALIVE const char* casa_tela() { ui::passo(P->e()); return devolver(P->ligado ? ui::tela_json() : R"({"tela":"desligado","alvos":[],"textos":[]})"); }
EMSCRIPTEN_KEEPALIVE const char* casa_intencao(const char* j) {
  Intencao i;
  Erro e = ler_intencao(std::string(j), i);
  return devolver(resposta_json(e == Erro::Nenhum ? P->n().executar(i) : e));
}
EMSCRIPTEN_KEEPALIVE int casa_cenario(const char* j) {
  JsonDocument d;
  if (deserializeJson(d, j)) return 0;
  if ((d["tipo"] | std::string()) == "avancar") { casa_tick(d["ms"] | 0.0); return 1; }
  bool ok = P->cenario(d.as<JsonObjectConst>());
  ui::passo(P->e());  // "casa" e "painel" recriam o núcleo: a tela não pode ficar com o antigo
  return ok;
}
EMSCRIPTEN_KEEPALIVE const char* casa_lan_sair() {
  JsonDocument d;
  JsonArray a = d.to<JsonArray>();
  for (auto& q : P->lan_saida) { JsonObject o = a.add<JsonObject>(); o["de"] = P->e().painel_id; o["para"] = q.para; o["texto"] = q.texto; }
  P->lan_saida.clear();
  if (P->lan_historico.size() > 2000) P->lan_historico.clear();
  return devolver(em_texto(d));
}
EMSCRIPTEN_KEEPALIVE void casa_lan_entrar(const char* j) {
  JsonDocument d;
  if (deserializeJson(d, j) || !P->ligado || !P->wifi) return;
  std::string para = d["para"] | "";
  if (para == P->e().painel_id || (para == "*" && P->servindo)) P->n().ao_lan(d["de"] | "", d["texto"] | "");
}
EMSCRIPTEN_KEEPALIVE const char* casa_nuvem_sair() {
  JsonDocument d;
  JsonArray a = d.to<JsonArray>();
  for (auto& s : P->nuvem.saida) a.add(s);
  P->nuvem.saida.clear();
  return devolver(em_texto(d));
}
EMSCRIPTEN_KEEPALIVE void casa_nuvem_entrar(const char* s) { P->nuvem.entrar(s); }
// Som, brilho, contagem de pedidos, registro e medidas: para conferir nos testes.
EMSCRIPTEN_KEEPALIVE const char* casa_extra() {
  JsonDocument d;
  d["agora_ms"] = P->t;
  d["ligado"] = P->ligado;
  d["brilho"] = P->brilho;
  d["sons"] = P->sons;
  d["tocando"] = P->tocando;
  d["volume"] = P->ultimo_volume;
  d["ws_aberto"] = P->nuvem.ws_aberto();
  auto& c = P->nuvem.cont;
  JsonObject o = d["pedidos"].to<JsonObject>();
  o["total"] = c.total(); o["lista"] = c.lista; o["detalhe"] = c.detalhe; o["modelo"] = c.modelo; o["comando"] = c.comando;
  o["alocar"] = c.alocar; o["resolver"] = c.resolver; o["foto"] = c.foto; o["ws_abrir"] = c.ws_abrir; o["clima"] = c.clima;
  JsonArray l = d["registro"].to<JsonArray>();
  for (auto& s : g_log) l.add(s);
  d["medidas"] = serialized(medidor::json());
  d["memoria"] = (uint32_t)mallinfo().uordblks;  // tudo que está alocado agora: núcleo, casa falsa e tela
  return devolver(em_texto(d));
}
EMSCRIPTEN_KEEPALIVE void casa_zerar_medidas() { medidor::zerar(); }
}
