#include "arvore.h"
#include "dedo.h"
#include <ArduinoJson.h>
#include <algorithm>
#include <cmath>
#include <new>

namespace ui {
namespace mov = tema::mov;
namespace {
enum class Tipo : uint8_t { Caixa, Carta, Texto, Simbolo, Regua, Objeto };

struct Carta {
  Visual v;
  int16_t luz = 0, aperto = 0, erro = 0, giro = 0;  // 0..256; giro em graus
  bool apertada = false, cola_cima = false, cola_baixo = false;
};
struct Trato {  // uma régua em uso
  Regua r;
  int16_t mostra = 0, inicio = 0;
  bool dedo = false;
  dedo::Arrasto arrasto;
  uint32_t espera_ate = 0;  // logo após soltar, o estado ainda não sabe do novo valor
};
struct No {
  Tipo tipo;
  bool eh_alvo = false, principal = false;
  uint8_t bl = 0;
  int16_t nevoa = 256;
  uint16_t passe = 0;
  int16_t cursor = 0, x = 0, y = 0, l = -1, a = -1, dx = 0, dy = 0, raio = 0;
  int fluxo = 0;
  int32_t fundo = -1, letra = -1, letra_luz = -1;
  int32_t ap_fundo = -2, ap_letra = -2;  // o que já está aplicado
  const lv_font_t* fonte = nullptr;
  Str chave, id, inteiro;
  Cb cb;
  Carta* carta = nullptr;
  Trato* trato = nullptr;
};
uint16_t g_passe = 0;
int g_transicoes = 0;
uint32_t g_nevoa_cor = tema::kFundo;
Origem g_tocada;

template <class X, class... A> X* novo_lv(A&&... a) { return new (lv_malloc(sizeof(X))) X{std::forward<A>(a)...}; }
template <class X> void apagar_lv(X* p) { if (p) { p->~X(); lv_free(p); } }
No* no(const lv_obj_t* o) { return o ? (No*)lv_obj_get_user_data((lv_obj_t*)o) : nullptr; }
int entre(int a, int b, int k) { return a + (b - a) * k / 256; }

// Quanto a luz do cartão já alcançou este objeto: 0..256.
int luz_em(lv_obj_t* o) {
  int cx = no(o)->l / 2, cy = no(o)->a / 2;
  for (lv_obj_t* p = o; p; p = lv_obj_get_parent(p)) {
    No* n = no(p);
    if (!n) return 0;
    if (p != o && n->carta && n->carta->v.fundo >= 0) {
      auto& c = *n->carta;
      if (c.luz <= 0) return 0;
      if (c.luz >= 256) return c.luz;
      auto falta = [](int v, int de, int ate, int fim) { return v < de ? (de ? (de - v) * 256 / de : 0) : v > ate ? (v - ate) * 256 / std::max(1, fim - ate) : 0; };
      int k = std::max(falta(cx, c.v.ix - c.v.ir, c.v.ix + c.v.ir, n->l), falta(cy, c.v.iy - c.v.ir, c.v.iy + c.v.ir, n->a));
      return std::clamp((c.luz - k * 200 / 256) * 5, 0, 256);
    }
    cx += n->x;
    cy += n->y;
  }
  return 0;
}
uint32_t com_nevoa(uint32_t c, int k) {
  if (k >= 256) return c;
  return arredondar(misturar(g_nevoa_cor, c, k));
}
void pintar(lv_obj_t* o) {
  No& n = *no(o);
  if (n.letra >= 0) {
    uint32_t c = n.letra;
    if (n.letra_luz >= 0) c = misturar(c, n.letra_luz, luz_em(o));
    c = com_nevoa(c, n.nevoa);
    if ((int32_t)c != n.ap_letra) { n.ap_letra = c; lv_obj_set_style_text_color(o, cor(c), 0); }
  }
  if (n.carta || n.trato) {
    if (n.ap_fundo != n.nevoa) { n.ap_fundo = n.nevoa; lv_obj_invalidate(o); }
  } else if (n.tipo == Tipo::Objeto) {  // a foto também escurece com o resto
    if (n.ap_fundo != n.nevoa && (n.nevoa < 256 || n.ap_fundo >= 0)) {
      n.ap_fundo = n.nevoa;
      lv_obj_set_style_image_recolor(o, cor(g_nevoa_cor), 0);
      lv_obj_set_style_image_recolor_opa(o, (lv_opa_t)(255 - std::min<int>(n.nevoa, 255)), 0);
    }
  } else if (n.fundo >= 0) {
    int32_t c = com_nevoa(n.fundo, n.nevoa);
    if (c != n.ap_fundo) {
      if (n.ap_fundo < 0) lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
      n.ap_fundo = c;
      lv_obj_set_style_bg_color(o, cor(c), 0);
    }
  } else if (n.ap_fundo >= 0) {
    n.ap_fundo = -1;
    lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, 0);
  }
}
void pintar_filhos(lv_obj_t* o) {
  for (uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) {
    lv_obj_t* f = lv_obj_get_child(o, i);
    if (no(f)) { pintar(f); pintar_filhos(f); }
  }
}
void posicionar(lv_obj_t* o, int x, int y, int l, int a) {
  No& n = *no(o);
  if (n.x != x || n.y != y || n.l < 0) { n.x = x; n.y = y; lv_obj_set_pos(o, x + n.dx, y + n.dy); }
  if (n.l != l || n.a != a) { n.l = l; n.a = a; lv_obj_set_size(o, l, a); }
}
void ao_apagar(lv_event_t* e) {
  auto* o = (lv_obj_t*)lv_event_get_target(e);
  if (No* n = no(o)) {
    lv_obj_set_user_data(o, nullptr);
    apagar_lv(n->carta);
    apagar_lv(n->trato);
    apagar_lv(n);
  }
}
void vestir(lv_obj_t* o, Tipo t, const char* chave, int nevoa) {
  No* n = novo_lv<No>();
  n->tipo = t;
  n->chave = chave;
  n->nevoa = nevoa;
  lv_obj_set_user_data(o, n);
  lv_obj_set_clickable(o, false);
  lv_obj_set_scrollable(o, false);
  lv_obj_add_event_cb(o, ao_apagar, LV_EVENT_DELETE, nullptr);
}
lv_obj_t* achar(lv_obj_t* pai, Tipo t, const std::string& chave, bool& novo, lv_obj_t* (*criar)(lv_obj_t*)) {
  No& p = *no(pai);
  int i = p.cursor++, n = (int)lv_obj_get_child_count(pai);
  novo = false;
  for (int k = i; k < n; ++k) {
    lv_obj_t* f = lv_obj_get_child(pai, k);
    No* c = no(f);
    if (!c || c->tipo != t || c->chave.compare(0, Str::npos, chave.c_str()) != 0) { if (chave.empty()) break; continue; }
    if (k != i) lv_obj_move_to_index(f, i);
    c->passe = g_passe;
    c->cursor = 0;
    c->fluxo = 0;
    return f;
  }
  novo = true;
  lv_obj_t* f = criar(pai);
  vestir(f, t, chave.c_str(), p.nevoa);
  no(f)->passe = g_passe;
  if (i != n) lv_obj_move_to_index(f, i);
  return f;
}
lv_obj_t* criar_vazio(lv_obj_t* p) {
  lv_obj_t* o = lv_obj_create(p);
  lv_obj_remove_style_all(o);
  return o;
}

// ------------------------------------------------------------------ cartão
void area_icone(lv_obj_t* o, lv_area_t& r) {
  auto& v = no(o)->carta->v;
  lv_obj_get_coords(o, &r);
  int k = (v.ir ? v.ir : 16) + 6;
  r = {r.x1 + v.ix - k, r.y1 + v.iy - k, r.x1 + v.ix + k, r.y1 + v.iy + k};
}
void ex_luz(void* o, int32_t v) {
  auto* q = (lv_obj_t*)o;
  no(q)->carta->luz = v;
  lv_obj_invalidate(q);
  pintar_filhos(q);
}
void ex_aperto(void* o, int32_t v) { no((lv_obj_t*)o)->carta->aperto = v; lv_obj_invalidate((lv_obj_t*)o); }
void ex_erro(void* o, int32_t v) {  // o anel fica vermelho e o cartão balança de leve
  auto* q = (lv_obj_t*)o;
  No& n = *no(q);
  n.carta->erro = v;
  int s = v >= 256 || mov::parado() ? 0 : (int)(std::sin(v * 0.0736f) * 5 * (256 - v) / 256);  // três idas e voltas
  if (n.dx != s) { n.dx = s; lv_obj_set_x(q, n.x + n.dx); }
  lv_obj_invalidate(q);
}
void ex_giro(void* o, int32_t v) {
  auto* q = (lv_obj_t*)o;
  v = v / 15 * 15;  // em degraus: metade dos quadros, mesma leitura
  auto& c = *no(q)->carta;
  if (c.giro == v) return;
  c.giro = v;
  lv_area_t r;
  area_icone(q, r);
  lv_obj_invalidate_area(q, &r);
}
void girar(lv_obj_t* o, bool sim) {
  lv_anim_delete(o, ex_giro);
  if (!sim) { lv_obj_invalidate(o); return; }
  no(o)->carta->giro = 0;
  lv_obj_invalidate(o);
  if (mov::parado()) return;  // o anel aparece parado
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, o);
  lv_anim_set_exec_cb(&a, ex_giro);
  lv_anim_set_values(&a, 0, 360);
  lv_anim_set_duration(&a, mov::kGiro);
  lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
  lv_anim_start(&a);
}
void ret(lv_layer_t* c, const lv_area_t& r, int raio, uint32_t f, int32_t f2 = -1, bool lado = false) {  // f2: embaixo (ou à direita), em degradê
  lv_draw_rect_dsc_t d;
  lv_draw_rect_dsc_init(&d);
  d.radius = raio;
  d.bg_color = cor(f);
  if (f2 >= 0) {
    d.bg_grad.dir = lado ? LV_GRAD_DIR_HOR : LV_GRAD_DIR_VER;
    d.bg_grad.stops_count = 2;
    d.bg_grad.stops[0] = {cor(f), LV_OPA_COVER, 0};
    d.bg_grad.stops[1] = {cor((uint32_t)f2), LV_OPA_COVER, 255};
  }
  lv_draw_rect(c, &d, &r);
}
// Só o pedaço de r que está em janela: cantos redondos de um lado e retos do outro.
void ret_em(lv_layer_t* c, const lv_area_t& janela, const lv_area_t& r, int raio, uint32_t f, int32_t f2 = -1) {
  lv_area_t antes = c->_clip_area, k = {std::max(antes.x1, janela.x1), std::max(antes.y1, janela.y1), std::min(antes.x2, janela.x2), std::min(antes.y2, janela.y2)};
  if (k.x1 > k.x2 || k.y1 > k.y2) return;
  c->_clip_area = k;
  ret(c, r, raio, f, f2);
  c->_clip_area = antes;
}
void arco(lv_layer_t* c, int x, int y, int raio, int esp, int de, int ate, uint32_t f, bool redondo = true) {
  if (ate <= de) return;
  lv_draw_arc_dsc_t d;
  lv_draw_arc_dsc_init(&d);
  d.center = {x, y};
  d.radius = raio;
  d.width = esp;
  d.start_angle = de;
  d.end_angle = ate;
  d.color = cor(f);
  d.rounded = redondo;
  lv_draw_arc(c, &d);
}
void disco(lv_layer_t* c, int x, int y, int r, uint32_t f) { ret(c, {x - r, y - r, x + r - 1, y + r - 1}, LV_RADIUS_CIRCLE, f); }

void desenhar_carta(lv_event_t* e) {
  auto* o = (lv_obj_t*)lv_event_get_target(e);
  No& n = *no(o);
  auto& c = *n.carta;
  auto& v = c.v;
  lv_layer_t* cam = lv_event_get_layer(e);
  auto nv = [&](uint32_t k) { return com_nevoa(k, n.nevoa); };
  const auto& d = tema::d();
  lv_area_t r;
  lv_obj_get_coords(o, &r);
  if (v.pilula) {
    int m = (r.y1 + r.y2 + 1) / 2, ra = (r.y2 - r.y1 + 1) / 2, x = entre(r.x1 + ra, r.x2 + 1 - ra, c.luz);
    ret(cam, r, LV_RADIUS_CIRCLE, nv(misturar(tema::kBolha, tema::kVerde, c.luz)));
    disco(cam, x, m, ra - 2, nv(tema::kBranco));
    return;
  }
  int ix = r.x1 + v.ix, iy = r.y1 + v.iy, raio = std::min<int>(v.raio, lv_area_get_height(&r) / 2);
  if (v.item) {  // linha de lista: não recua, só clareia
    lv_area_t g = {r.x1, r.y1 - (c.cola_cima ? 40 : 0), r.x2, r.y2 + (c.cola_baixo ? 40 : 0)};
    if (v.fundo >= 0) ret_em(cam, r, g, raio, nv(misturar((uint32_t)v.fundo, tema::kBolha, c.aperto)));
    if (c.cola_baixo) ret(cam, {r.x1 + v.divisa, r.y2, r.x2, r.y2}, 0, nv(tema::kDivisa));
    return;
  }
  // recua proporcionalmente ao aperto
  int k = tema::kAperto * c.aperto / 256 + v.folga;
  lv_area_increase(&r, -k, -k);
  int32_t f = v.fundo;
  if (f < 0 && c.aperto) f = misturar(tema::kFundo, tema::kCartaoAlto, c.aperto);
  else if (f >= 0) f = misturar(f, tema::kBranco, c.aperto * 22 / 256);
  if (f >= 0 && c.luz < 256) ret(cam, r, raio, nv(f), v.fundo2 >= 0 ? (int32_t)nv(v.fundo2) : -1, v.lado);
  if (c.luz > 0) {  // a luz: da bolha do ícone até as bordas do cartão, sempre opaca
    lv_area_t q = {ix - v.ir, iy - v.ir, ix + v.ir - 1, iy + v.ir - 1};
    q = {entre(q.x1, r.x1, c.luz), entre(q.y1, r.y1, c.luz), entre(q.x2, r.x2, c.luz), entre(q.y2, r.y2, c.luz)};
    ret(cam, q, entre(std::max(v.ir, 1), raio, c.luz), nv(misturar(d.peca, tema::kPreto, c.aperto * 30 / 256)));
  }
  if (v.ir && v.circulo >= 0) disco(cam, ix, iy, v.ir, nv(misturar((uint32_t)v.circulo, misturar(tema::kPreto, (uint32_t)v.tom, d.selo), c.luz)));
  int ra = v.ir ? v.ir + 5 : 18;
  if (v.pendente) {
    uint32_t p = c.luz >= 256 ? tema::kPreto : tema::kBranco;
    if (mov::parado()) for (int g = 0; g < 360; g += 60) arco(cam, ix, iy, ra, 3, g, g + 30, nv(p), false);
    else arco(cam, ix, iy, ra, 3, c.giro + 270, c.giro + 270 + 100, nv(p));
  } else if (c.erro > 0) {
    arco(cam, ix, iy, ra, 3, 0, 360, nv(misturar(c.luz >= 256 ? d.peca : tema::kCartao, tema::kVermelho, c.erro)), false);
  }
}
void cobre_carta(lv_event_t* e) {  // evita pintar por baixo do que o cartão já tapa
  auto* o = (lv_obj_t*)lv_event_get_target(e);
  auto& c = *no(o)->carta;
  if (c.v.fundo < 0 || c.v.pilula) return;
  lv_area_t r;
  lv_obj_get_coords(o, &r);
  const lv_area_t* q = lv_event_get_cover_area(e);
  if (c.v.item && c.cola_cima && c.cola_baixo) return lv_event_set_cover_res(e, q->x1 >= r.x1 && q->x2 <= r.x2 && q->y1 >= r.y1 && q->y2 <= r.y2 ? LV_COVER_RES_COVER : LV_COVER_RES_NOT_COVER);
  int m = tema::kAperto + 1 + c.v.folga, x = m - 1 + std::min<int>(c.v.raio, lv_area_get_height(&r) / 2);
  auto dentro = [&](int mx, int my) { return q->x1 >= r.x1 + mx && q->x2 <= r.x2 - mx && q->y1 >= r.y1 + my && q->y2 <= r.y2 - my; };
  lv_event_set_cover_res(e, dentro(m, x) || dentro(x, m) ? LV_COVER_RES_COVER : LV_COVER_RES_NOT_COVER);
}
void dedo_carta(lv_event_t* e) {
  auto* o = (lv_obj_t*)lv_event_get_current_target(e);
  No& n = *no(o);
  auto& c = *n.carta;
  auto cod = lv_event_get_code(e);
  bool quer = c.apertada;
  if (cod == LV_EVENT_PRESSED) quer = !n.eh_alvo || !dedo::engolir(n.id.c_str());
  else if (cod == LV_EVENT_RELEASED || cod == LV_EVENT_PRESS_LOST) quer = false;
  else if (cod == LV_EVENT_PRESSING) { if (lv_indev_get_scroll_obj(lv_indev_active())) quer = false; }  // virou arrasto
  if (quer == c.apertada) return;
  c.apertada = quer;
  animar(o, ex_aperto, c.aperto, quer ? 256 : 0, quer ? mov::kToque : mov::kSoltar, mov::suave, 0, nullptr, false);
}
void ao_clicar(lv_event_t* e) {
  auto* o = (lv_obj_t*)lv_event_get_current_target(e);
  No* n = no(o);
  if (!n || !n->eh_alvo) return;
  if (lv_event_get_code(e) == LV_EVENT_PRESSED) { dedo::engolir(n->id.c_str()); return; }
  if (dedo::engolido()) return;
  lv_obj_t* cartao = no(lv_obj_get_parent(o)) && no(lv_obj_get_parent(o))->carta ? lv_obj_get_parent(o) : o;  // botão dentro do cartão: vale o cartão
  lv_obj_get_coords(cartao, &g_tocada.area);
  auto* c = no(cartao)->carta;
  g_tocada.tom = c && c->luz > 128 ? tema::d().peca : c && c->v.fundo >= 0 ? (uint32_t)c->v.fundo : tema::kCartao;
  Cb cb = n->cb;  // cópia: o clique pode trocar a tela
  if (cb) cb();
}

// ------------------------------------------------------------------ régua
constexpr int kPonta = 22;  // Deitada: raio do trilho e o quanto sobra de cada lado
int pct_regua(const Trato& t, int v) { return (v - t.r.minimo) * 1000 / std::max(1, t.r.maximo - t.r.minimo); }
int borda_regua(const Trato& t, const lv_area_t& q, int v) {  // até onde vai o preenchimento
  if (t.r.desenho == Regua::EmPe) return q.y2 + 1 - lv_area_get_height(&q) * pct_regua(t, v) / 1000;
  return q.x1 + 2 * kPonta - 1 + (lv_area_get_width(&q) - 2 * kPonta) * pct_regua(t, v) / 1000;
}
void invalidar_regua(lv_obj_t* o, int de, int ate) {  // só o pedaço que mudou
  Trato& t = *no(o)->trato;
  lv_area_t q;
  lv_obj_get_coords(o, &q);
  int a = borda_regua(t, q, de), b = borda_regua(t, q, ate);
  if (a > b) std::swap(a, b);
  lv_area_t s = t.r.desenho == Regua::EmPe ? lv_area_t{q.x1, a - 2, q.x2, b + 2} : lv_area_t{a - kPonta, q.y1, b + 2, q.y2};
  lv_obj_invalidate_area(o, &s);
}
void ex_mostra(void* o, int32_t v) {
  Trato& t = *no((lv_obj_t*)o)->trato;
  if (t.mostra == v) return;
  invalidar_regua((lv_obj_t*)o, t.mostra, v);
  t.mostra = v;
  if (t.r.ao_mover) t.r.ao_mover(v);
}
void desenhar_regua(lv_event_t* e) {
  auto* o = (lv_obj_t*)lv_event_get_target(e);
  No& n = *no(o);
  Trato& t = *n.trato;
  lv_layer_t* cam = lv_event_get_layer(e);
  auto nv = [&](uint32_t k) { return com_nevoa(k, n.nevoa); };
  bool ha = t.r.valor.has_value();
  uint32_t c = t.r.apagado ? tema::kInativo : t.r.cor;
  lv_area_t q;
  lv_obj_get_coords(o, &q);
  int k = borda_regua(t, q, t.mostra);
  if (t.r.desenho == Regua::EmPe) {
    constexpr int kR = 28;
    ret(cam, q, kR, nv(tema::kCartaoAlto));
    if (ha) ret_em(cam, {q.x1, k, q.x2, q.y2}, q, kR, nv(t.r.apagado ? c : t.r.cor2), nv(c));
    return;
  }
  int m = (q.y1 + q.y2 + 1) / 2;
  lv_area_t tr = {q.x1, m - kPonta, q.x2, m + kPonta - 1};
  ret(cam, tr, kPonta, nv(tema::kCartaoAlto));
  if (!ha) return;
  tr.x2 = k;
  ret(cam, tr, kPonta, nv(c));
  disco(cam, k - kPonta + 1, m, 4, nv(misturar(c, tema::kPreto, 110)));
}
int valor_do_dedo(lv_obj_t* o) {
  Trato& t = *no(o)->trato;
  lv_point_t p;
  lv_indev_get_point(lv_indev_active(), &p);
  lv_area_t q;
  lv_obj_get_coords(o, &q);
  int k = t.r.desenho == Regua::EmPe ? (int)(q.y2 + 1 - p.y) * 1000 / std::max<int>(1, lv_area_get_height(&q))
                                     : (int)(p.x - q.x1 - kPonta) * 1000 / std::max<int>(1, lv_area_get_width(&q) - 2 * kPonta);
  return t.r.minimo + (std::clamp(k, 0, 1000) * (t.r.maximo - t.r.minimo) + 500) / 1000;
}
void pegar(lv_obj_t* o) {  // a partir daqui o dedo manda no valor
  Trato& t = *no(o)->trato;
  t.dedo = true;
  t.inicio = t.r.valor ? t.mostra : -1;
  lv_anim_delete(o, ex_mostra);
  if (!t.r.valor) { t.r.valor = t.r.minimo; lv_obj_invalidate(o); }
  if (t.r.desenho == Regua::Deitada) lv_obj_set_scroll_chain_ver(o, false);
  ex_mostra(o, valor_do_dedo(o));
}
bool largar(lv_obj_t* o) {  // falso: nem chegou a pegar
  Trato& t = *no(o)->trato;
  t.arrasto.eixo = dedo::Eixo::Nenhum;
  if (!t.dedo) return false;
  t.dedo = false;
  if (t.r.desenho == Regua::Deitada) lv_obj_set_scroll_chain_ver(o, true);
  return true;
}
void dedo_regua(lv_event_t* e) {
  auto* o = (lv_obj_t*)lv_event_get_target(e);
  Trato& t = *no(o)->trato;
  switch (lv_event_get_code(e)) {
    case LV_EVENT_PRESSED:
      largar(o);
      if (dedo::engolir(no(o)->id.c_str())) return;
      if (t.r.desenho == Regua::EmPe) pegar(o); else t.arrasto.comecar();
      return;
    case LV_EVENT_PRESSING:
      if (t.dedo) ex_mostra(o, valor_do_dedo(o));
      else if (t.arrasto.decidir()) pegar(o);
      return;
    case LV_EVENT_PRESS_LOST:  // a campainha tocou ou a tela mudou: não é um pedido
      if (largar(o) && t.inicio >= 0) animar(o, ex_mostra, t.mostra, t.inicio, mov::kFalha);
      return;
    case LV_EVENT_RELEASED: {
      if (t.arrasto.eixo == dedo::Eixo::Espera && !lv_indev_get_scroll_obj(lv_indev_active())) pegar(o);  // um toque, sem arrastar
      if (!largar(o)) return;
      if (t.mostra == t.inicio && !t.r.apagado) return;
      auto soltar = t.r.ao_soltar;
      int v = t.mostra, volta = t.inicio;
      t.espera_ate = lv_tick_get() + 300;
      if (soltar && !soltar(v) && volta >= 0) { t.espera_ate = 0; animar(o, ex_mostra, v, volta, mov::kFalha); }
      return;
    }
    default: return;
  }
}
void ex_desloca_x(void* o, int32_t v) { deslocar((lv_obj_t*)o, v, no((lv_obj_t*)o)->dy); }
void ex_desloca_y(void* o, int32_t v) { deslocar((lv_obj_t*)o, no((lv_obj_t*)o)->dx, v); }
}  // namespace

// ------------------------------------------------------------------ descrição
lv_color_t cor(uint32_t c) { return lv_color_hex(c); }
uint32_t misturar(uint32_t a, uint32_t b, int k) {
  uint32_t r = 0;
  for (int s = 0; s <= 16; s += 8) { int x = a >> s & 255, y = b >> s & 255; r |= (uint32_t)(x + (y - x) * k / 256) << s; }
  return r;
}
uint32_t arredondar(uint32_t c) {
  auto d = [](uint32_t v, uint32_t meio, uint32_t mascara) { return std::min<uint32_t>((v & 255) + meio, 255) & mascara; };
  return d(c >> 16, 4, 0xF8) << 16 | d(c >> 8, 2, 0xFC) << 8 | d(c, 4, 0xF8);
}
void comecar(lv_obj_t* raiz) {
  ++g_passe;
  No& n = *no(raiz);
  n.passe = g_passe;
  n.cursor = 0;
}
void terminar(lv_obj_t* raiz) {
  No* n = no(raiz);
  if (!n || n->passe != g_passe) return;
  while ((int)lv_obj_get_child_count(raiz) > n->cursor) lv_obj_delete(lv_obj_get_child(raiz, -1));
  for (uint32_t i = 0; i < lv_obj_get_child_count(raiz); ++i) terminar(lv_obj_get_child(raiz, i));
}
lv_obj_t* raiz_nova(lv_obj_t* pai, int x, int y, int l, int a, int32_t fundo) {
  lv_obj_t* o = criar_vazio(pai);
  vestir(o, Tipo::Caixa, "", 256);
  posicionar(o, x, y, l, a);
  no(o)->fundo = fundo;
  pintar(o);
  return o;
}
lv_obj_t* caixa(lv_obj_t* pai, int x, int y, int l, int a, int32_t fundo, int raio, const std::string& chave) {
  bool novo;
  lv_obj_t* o = achar(pai, Tipo::Caixa, chave, novo, criar_vazio);
  No& n = *no(o);
  posicionar(o, x, y, l, a);
  if (n.raio != raio) { n.raio = raio; lv_obj_set_style_radius(o, raio, 0); }
  n.fundo = fundo;
  pintar(o);
  return o;
}
lv_obj_t* carta(lv_obj_t* pai, const std::string& chave, int x, int y, int l, int a, const Visual& v) {
  bool novo;
  lv_obj_t* o = achar(pai, Tipo::Carta, chave, novo, criar_vazio);
  No& n = *no(o);
  posicionar(o, x, y, l, a);
  if (novo) {
    n.carta = novo_lv<Carta>();
    n.carta->v = v;
    n.carta->luz = v.aceso ? 256 : 0;  // já estava assim: sem teatro
    n.carta->erro = v.erro ? 256 : 0;
    lv_obj_add_event_cb(o, desenhar_carta, LV_EVENT_DRAW_MAIN, nullptr);
    lv_obj_add_event_cb(o, cobre_carta, LV_EVENT_COVER_CHECK, nullptr);
    if (v.pendente) girar(o, true);
    return o;
  }
  Visual antes = n.carta->v;
  auto& c = *n.carta;
  c.v = v;
  if (antes.fundo != v.fundo || antes.raio != v.raio || antes.fundo2 != v.fundo2 || antes.tom != v.tom || antes.divisa != v.divisa || antes.ix != v.ix || antes.iy != v.iy || antes.ir != v.ir || antes.circulo != v.circulo) lv_obj_invalidate(o);
  if (antes.pendente != v.pendente) girar(o, v.pendente);
  if (antes.aceso != v.aceso) animar(o, ex_luz, c.luz, v.aceso ? 256 : 0, v.pilula ? mov::kInterruptor : v.aceso ? mov::kLigar : mov::kDesligar, mov::suave, 0, nullptr, false);
  if (antes.erro != v.erro) {
    if (v.erro) animar(o, ex_erro, 0, 256, mov::kFalha, mov::direto(), 0, nullptr, false);
    else { lv_anim_delete(o, ex_erro); ex_erro(o, 256); c.erro = 0; }
  }
  return o;
}
void mudar_texto(lv_obj_t* o, const std::string& s) {
  No& n = *no(o);
  if (n.inteiro.compare(0, Str::npos, s.c_str()) == 0 && !s.empty()) return;
  n.inteiro = s.c_str();
  lv_label_set_text(o, s.c_str());
}
lv_obj_t* texto(lv_obj_t* pai, const std::string& s, int x, int y, int l, const lv_font_t* f, uint32_t c, lv_text_align_t al, int a, int32_t c_luz) {
  bool novo;
  lv_obj_t* o = achar(pai, Tipo::Texto, "", novo, lv_label_create);
  No& n = *no(o);
  if (novo) lv_label_set_long_mode(o, LV_LABEL_LONG_MODE_DOTS);
  if (n.fonte != f) { n.fonte = f; lv_obj_set_style_text_font(o, f, 0); }
  if (n.raio != (int)al) { n.raio = al; lv_obj_set_style_text_align(o, al, 0); }  // rótulo não tem canto: o campo guarda o alinhamento
  int l0 = n.l, a0 = n.a;
  posicionar(o, x, y, l, a > 0 ? a : (int)lv_font_get_line_height(f));
  if (l0 != n.l || a0 != n.a) n.inteiro.clear();  // as reticências dependem do tamanho
  mudar_texto(o, s);
  n.letra = c;
  n.letra_luz = c_luz;
  pintar(o);
  return o;
}
lv_obj_t* simbolo(lv_obj_t* pai, const char* s, int cx, int cy, uint32_t c, const lv_font_t* f, int32_t c_luz) {
  bool novo;
  lv_obj_t* o = achar(pai, Tipo::Simbolo, "", novo, lv_label_create);
  No& n = *no(o);
  if (n.fonte != f) { n.fonte = f; lv_obj_set_style_text_font(o, f, 0); }
  // Todo ícone ocupa um quadrado; centrar pelo traço o deixaria torto no círculo.
  int a = (int)lv_font_get_line_height(f), l = lv_font_get_glyph_width(f, 0xF02DC, 0);
  posicionar(o, cx - l / 2, cy - a / 2, l + 2, a);
  mudar_texto(o, s);
  n.letra = c;
  n.letra_luz = c_luz;
  pintar(o);
  return o;
}
lv_obj_t* regua(lv_obj_t* pai, const std::string& chave, int x, int y, int l, int a, const Regua& r) {
  bool novo;
  lv_obj_t* o = achar(pai, Tipo::Regua, chave, novo, criar_vazio);
  No& n = *no(o);
  posicionar(o, x, y, l, a);
  if (novo) {
    n.trato = novo_lv<Trato>();
    n.trato->r = r;
    n.trato->mostra = r.valor.value_or(r.minimo);
    lv_obj_add_event_cb(o, desenhar_regua, LV_EVENT_DRAW_MAIN, nullptr);
    lv_obj_add_event_cb(o, dedo_regua, LV_EVENT_ALL, nullptr);
    lv_obj_set_scroll_chain(o, false);
    if (r.desenho == Regua::Deitada) lv_obj_set_scroll_chain_ver(o, true);  // na vertical, quem rola é a lista
    lv_obj_set_gesture_bubble(o, false);
    if (r.valor && r.ao_mover) r.ao_mover(n.trato->mostra);
    return o;
  }
  Trato& t = *n.trato;
  bool ha = t.r.valor.has_value(), muda = t.r.cor != r.cor || t.r.cor2 != r.cor2 || t.r.apagado != r.apagado || t.r.pendente != r.pendente || t.r.desenho != r.desenho;
  auto fica = t.r.valor;
  t.r = r;
  if (muda) lv_obj_invalidate(o);
  if (r.pendente) t.espera_ate = 0;
  if (t.dedo) {  // o dedo manda: o estado não puxa o valor de volta
    if (!t.r.valor) t.r.valor = fica;
  } else if (!t.espera_ate || (int32_t)(t.espera_ate - lv_tick_get()) <= 0) {
    if (ha != r.valor.has_value()) lv_obj_invalidate(o);
    if (r.valor && *r.valor != t.mostra) {
      lv_anim_t* k = lv_anim_get(o, ex_mostra);
      if (!k || k->end_value != *r.valor) animar(o, ex_mostra, t.mostra, *r.valor, mov::kValor, mov::suave, 0, nullptr, false);
    }
  }
  if (t.r.valor && t.r.ao_mover) t.r.ao_mover(t.mostra);  // o número escrito é sempre o que o desenho mostra
  return o;
}
void agrupar(lv_obj_t* l) {
  No* antes = nullptr;
  lv_obj_t* oa = nullptr;
  auto por = [](lv_obj_t* o, bool& k, bool v) { if (k != v) { k = v; lv_obj_invalidate(o); } };
  for (int i = 0; i < no(l)->cursor; ++i) {
    lv_obj_t* o = lv_obj_get_child(l, i);
    No* n = no(o);
    bool item = n->carta && n->carta->v.item, junto = item && antes && antes->y + antes->a == n->y;
    if (antes) por(oa, antes->carta->cola_baixo, junto);
    if (item) por(o, n->carta->cola_cima, junto);
    antes = item ? n : nullptr;
    oa = o;
  }
  if (antes) por(oa, antes->carta->cola_baixo, false);
}
bool arrastando(lv_obj_t* o) { return no(o)->trato && no(o)->trato->dedo; }
void acender_do_zero(lv_obj_t* o) {
  Trato& t = *no(o)->trato;
  if (t.r.valor && !t.dedo) animar(o, ex_mostra, t.r.minimo, *t.r.valor, mov::kValor, mov::suave, 40);
}
void alvo(lv_obj_t* o, const std::string& id, Cb cb, bool principal) {
  No& n = *no(o);
  n.cb = std::move(cb);
  n.principal = principal;
  if (n.eh_alvo) {
    if (n.id.compare(0, Str::npos, id.c_str()) == 0) return;
    n.id = id.c_str();  // virou outra coisa: quem estava apertando não aciona a nova
    for (lv_indev_t* i = lv_indev_get_next(nullptr); i; i = lv_indev_get_next(i))
      if (lv_indev_get_state(i) == LV_INDEV_STATE_PRESSED) lv_indev_reset(i, o);
    return;
  }
  n.eh_alvo = true;
  n.id = id.c_str();
  lv_obj_set_clickable(o, true);
  lv_obj_set_press_lock(o, n.trato != nullptr);  // arrastar para fora desiste; a régua segura o dedo
  if (n.carta) lv_obj_add_event_cb(o, dedo_carta, LV_EVENT_ALL, nullptr);
  lv_obj_add_event_cb(o, ao_clicar, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(o, ao_clicar, LV_EVENT_CLICKED, nullptr);
}
lv_obj_t* objeto(lv_obj_t* pai, const std::string& chave, int x, int y, bool& novo, const std::function<lv_obj_t*(lv_obj_t*)>& criar) {
  static const std::function<lv_obj_t*(lv_obj_t*)>* g_criar;
  g_criar = &criar;
  lv_obj_t* o = achar(pai, Tipo::Objeto, chave, novo, [](lv_obj_t* p) { return (*g_criar)(p); });
  No& n = *no(o);
  if (novo || n.x != x || n.y != y) { n.x = x; n.y = y; lv_obj_set_pos(o, x + n.dx, y + n.dy); }
  return o;
}
int& fluxo(lv_obj_t* l) { return no(l)->fluxo; }
void proibir(lv_obj_t* o) {
  lv_obj_set_clickable(o, false);
  lv_obj_set_scrollable(o, false);
  for (uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) proibir(lv_obj_get_child(o, i));
}
Origem origem_tocada() { return g_tocada; }

// ------------------------------------------------------------------ movimento
void animar(lv_obj_t* o, Exec f, int de, int ate, int ms, lv_anim_path_cb_t curva, int atraso, lv_anim_completed_cb_t fim, bool transicao) {
  lv_anim_delete(o, f);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, o);
  if (ms <= 0 || mov::parado()) {
    f(o, ate);
    if (fim) fim(&a);
    return;
  }
  lv_anim_set_exec_cb(&a, f);
  lv_anim_set_values(&a, de, ate);
  lv_anim_set_duration(&a, ms);
  lv_anim_set_delay(&a, atraso);
  lv_anim_set_early_apply(&a, true);
  lv_anim_set_path_cb(&a, curva);
  if (fim) lv_anim_set_completed_cb(&a, fim);
  if (transicao) {
    ++g_transicoes;
    lv_anim_set_deleted_cb(&a, [](lv_anim_t*) { --g_transicoes; });
  }
  lv_anim_start(&a);
}
int transicoes() { return g_transicoes; }
void nevoa_para(uint32_t c) { g_nevoa_cor = c; }
void enevoar(lv_obj_t* o, int k) {
  No* n = no(o);
  if (!n) return;
  n->nevoa = k;
  pintar(o);
  for (uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) enevoar(lv_obj_get_child(o, i), k);
}
void deslocar(lv_obj_t* o, int dx, int dy) {
  No& n = *no(o);
  if (n.dx == dx && n.dy == dy) return;
  n.dx = dx;
  n.dy = dy;
  lv_obj_set_pos(o, n.x + dx, n.y + dy);
}
void entrar_filhos(lv_obj_t* o, int dx, int dy) {
  int n = (int)lv_obj_get_child_count(o);
  for (int i = 0; i < n; ++i) {
    lv_obj_t* f = lv_obj_get_child(o, i);
    if (!no(f)) continue;
    int atraso = std::min(i, 4) * mov::kEntradaPasso;
    if (dx) animar(f, ex_desloca_x, dx, 0, mov::duracao(mov::kEntrada, mov::Tipo::TelaInteira), mov::suave, atraso);
    if (dy) animar(f, ex_desloca_y, dy, 0, mov::duracao(mov::kEntrada, mov::Tipo::TelaInteira), mov::suave, atraso);
  }
}

// ------------------------------------------------------------------ o que está na tela, para testes e automação
namespace {
bool visivel(lv_obj_t* o, lv_area_t& r) {
  lv_obj_get_coords(o, &r);
  if (lv_obj_is_hidden(o)) return false;
  for (lv_obj_t* p = lv_obj_get_parent(o); p; p = lv_obj_get_parent(p)) {
    if (lv_obj_is_hidden(p)) return false;
    lv_area_t q;
    lv_obj_get_coords(p, &q);
    r.x1 = LV_MAX(r.x1, q.x1); r.y1 = LV_MAX(r.y1, q.y1); r.x2 = LV_MIN(r.x2, q.x2); r.y2 = LV_MIN(r.y2, q.y2);
    if (r.x1 > r.x2 || r.y1 > r.y2) return false;
  }
  return true;
}
void por_area(JsonObject j, const lv_area_t& r) { j["x"] = r.x1; j["y"] = r.y1; j["l"] = r.x2 - r.x1 + 1; j["a"] = r.y2 - r.y1 + 1; }
std::string letras(lv_obj_t* o) {  // tudo que está escrito dentro
  std::string s;
  if (No* n = no(o); n && n->tipo == Tipo::Texto) s = n->inteiro.c_str();
  for (uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) {
    std::string f = letras(lv_obj_get_child(o, i));
    if (!f.empty()) s += (s.empty() ? "" : " | ") + f;
  }
  return s;
}
void andar(lv_obj_t* o, JsonArray as, JsonArray ts) {
  No* n = no(o);
  if (!n) return;
  lv_area_t r, t;
  bool v = visivel(o, r);
  lv_obj_get_coords(o, &t);
  bool parcial = v && (lv_area_get_width(&r) != lv_area_get_width(&t) || lv_area_get_height(&r) != lv_area_get_height(&t));
  if (v && n->eh_alvo) {
    JsonObject j = as.add<JsonObject>();
    j["id"] = std::string(n->id.c_str());
    por_area(j, r);
    j["texto"] = letras(o);
    j["principal"] = n->principal;
    j["parcial"] = parcial;  // meio escondido por rolagem
    if (n->carta) { j["luz"] = n->carta->luz; j["pendente"] = n->carta->v.pendente; }
    if (n->trato) { j["valor"] = n->trato->mostra; j["dedo"] = n->trato->dedo; }
  }
  if (v && n->tipo == Tipo::Texto && !n->inteiro.empty()) {
    JsonObject j = ts.add<JsonObject>();
    j["t"] = std::string(n->inteiro.c_str());
    por_area(j, r);
    j["fonte"] = lv_font_get_line_height(n->fonte);
    j["reticencias"] = n->inteiro.compare(0, Str::npos, lv_label_get_text(o)) != 0;  // não coube inteiro
    j["parcial"] = parcial;
  }
  for (uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) andar(lv_obj_get_child(o, i), as, ts);
}
}  // namespace
std::string alvos_e_textos(lv_obj_t* raiz) {
  JsonDocument d;
  JsonArray as = d["alvos"].to<JsonArray>(), ts = d["textos"].to<JsonArray>();
  andar(raiz, as, ts);
  std::string s;
  serializeJson(d, s);
  return s;
}
}  // namespace ui
