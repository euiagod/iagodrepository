#include <ArduinoJson.h>
#include <map>
#include "ui_interno.h"

namespace ui {
using namespace casa;
namespace {
struct Alvo { std::string id; Cb cb; bool principal; };
std::map<lv_obj_t*, Alvo> g_alvos;
std::map<lv_obj_t*, std::string> g_inteiros;  // a LVGL troca o fim do texto por "..."
void ao_clicar(lv_event_t* e) {
  auto it = g_alvos.find((lv_obj_t*)lv_event_get_current_target(e));
  if (it == g_alvos.end()) return;
  Cb cb = it->second.cb;
  if (cb) cb();
}
}  // namespace
lv_color_t cor(uint32_t c) { return lv_color_hex(c); }
void limpar_alvos() { g_alvos.clear(); g_inteiros.clear(); }

lv_obj_t* caixa(lv_obj_t* pai, int x, int y, int l, int a, uint32_t fundo, int raio) {
  lv_obj_t* o = lv_obj_create(pai);
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, l, a);
  lv_obj_set_style_bg_color(o, cor(fundo), 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(o, raio, 0);
  lv_obj_set_scrollable(o, false);
  lv_obj_set_clickable(o, false);
  return o;
}
lv_obj_t* texto(lv_obj_t* pai, const std::string& s, int x, int y, int l, const lv_font_t* f, uint32_t c, lv_text_align_t al, int a) {
  lv_obj_t* o = lv_label_create(pai);
  lv_label_set_text(o, s.c_str());
  lv_obj_set_style_text_font(o, f, 0);
  lv_obj_set_style_text_color(o, cor(c), 0);
  lv_obj_set_style_text_align(o, al, 0);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, l, a > 0 ? a : (int)lv_font_get_line_height(f));
  lv_label_set_long_mode(o, LV_LABEL_LONG_MODE_DOTS);
  g_inteiros[o] = s;
  return o;
}
lv_obj_t* simbolo(lv_obj_t* pai, const char* s, int x, int y, uint32_t c, const lv_font_t* f) {
  lv_obj_t* o = lv_label_create(pai);
  lv_label_set_text_static(o, s);
  lv_obj_set_style_text_font(o, f, 0);
  lv_obj_set_style_text_color(o, cor(c), 0);
  lv_obj_set_pos(o, x, y);
  return o;
}
void alvo(lv_obj_t* o, const std::string& id, Cb cb, bool principal) {
  g_alvos[o] = {id, std::move(cb), principal};
  lv_obj_set_clickable(o, true);
  lv_obj_set_press_lock(o, false);  // arrastar para fora desiste
  lv_obj_set_style_border_width(o, 2, LV_STATE_PRESSED);
  lv_obj_set_style_border_color(o, cor(tema::kTexto), LV_STATE_PRESSED);
  lv_obj_add_event_cb(o, ao_clicar, LV_EVENT_CLICKED, nullptr);
}
lv_obj_t* botao(lv_obj_t* pai, int x, int y, int l, int a, const std::string& id, const std::string& r, Cb cb, bool pr, uint32_t fundo, uint32_t letra) {
  lv_obj_t* o = caixa(pai, x, y, l, a, fundo);
  lv_obj_t* t = lv_label_create(o);
  lv_label_set_text(t, r.c_str());
  lv_obj_set_style_text_font(t, tema::apoio(), 0);
  lv_obj_set_style_text_color(t, cor(letra), 0);
  lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_width(t, l - 8);
  lv_obj_center(t);
  alvo(o, id, std::move(cb), pr);
  return o;
}
lv_obj_t* topo(lv_obj_t* pai, const std::string& t, int direita) {
  lv_obj_t* v = caixa(pai, 0, 0, tema::kAlvoPrincipal, tema::kTopo, tema::kFundo);
  lv_obj_center(simbolo(v, tema::kVoltar, 0, 0, tema::kTexto));
  alvo(v, "voltar", voltar);
  texto(pai, t, 72, 14, tema::kL - 72 - tema::kMargem - direita, tema::nome());
  return v;
}
lv_obj_t* lista(lv_obj_t* pai, int y) {
  lv_obj_t* o = caixa(pai, 0, y, tema::kL, tema::kA - y, tema::kFundo, 0);
  lv_obj_set_scrollable(o, true);
  lv_obj_set_clickable(o, true);
  lv_obj_set_scroll_dir(o, LV_DIR_VER);
  lv_obj_set_flex_flow(o, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(o, tema::kEspaco, 0);
  lv_obj_set_style_pad_hor(o, tema::kMargem, 0);
  lv_obj_set_style_pad_bottom(o, tema::kMargem, 0);
  return o;
}
namespace {
constexpr int kLinhaL = tema::kL - 2 * tema::kMargem;
lv_obj_t* base(lv_obj_t* l, int a = tema::kAlvoPrincipal) { return caixa(l, 0, 0, kLinhaL, a); }
}
lv_obj_t* linha(lv_obj_t* l, const std::string& id, const std::string& t, const std::string& v, Cb cb, const char* ic) {
  lv_obj_t* o = base(l);
  int x = 14;
  if (ic) { simbolo(o, ic, 14, 18, tema::kTextoFraco); x = 58; }
  int util = kLinhaL - x - (cb ? 40 : 14);
  if (v.empty()) texto(o, t, x, 20, util, tema::corpo());
  else { texto(o, t, x, 8, util, tema::corpo()); texto(o, v, x, 35, util, tema::apoio(), tema::kTextoFraco); }
  if (cb) { simbolo(o, tema::kSeta, kLinhaL - 32, 18, tema::kTextoFraco); alvo(o, id, std::move(cb)); }
  return o;
}
void linha_liga(lv_obj_t* l, const std::string& id, const std::string& t, bool on, Cb cb) {
  lv_obj_t* o = base(l);
  texto(o, t, 14, 20, kLinhaL - 100, tema::corpo());
  texto(o, on ? "Sim" : "Não", kLinhaL - 76, 20, 60, tema::corpo(), on ? tema::kLigado : tema::kTextoFraco, LV_TEXT_ALIGN_RIGHT);
  alvo(o, id, std::move(cb));
}
void linha_ajuste(lv_obj_t* l, const std::string& id, const std::string& t, const std::string& v, Cb menos, Cb mais) {
  lv_obj_t* o = base(l);
  texto(o, t, 14, 20, 210, tema::corpo());
  for (int i = 0; i < 2; ++i) {
    lv_obj_t* b = caixa(o, i ? kLinhaL - 68 : kLinhaL - 220, 0, 68, tema::kAlvoPrincipal, tema::kCartaoAlto);
    lv_obj_center(simbolo(b, i ? tema::kMais : tema::kMenos, 0, 0, tema::kTexto));
    alvo(b, id + (i ? "_mais" : "_menos"), i ? mais : menos);
  }
  texto(o, v, kLinhaL - 150, 20, 80, tema::corpo(), tema::kTexto, LV_TEXT_ALIGN_CENTER);
}
void paragrafo(lv_obj_t* l, const std::string& s, uint32_t c) {
  lv_obj_t* t = lv_label_create(l);
  lv_label_set_text(t, s.c_str());
  lv_obj_set_width(t, kLinhaL);
  lv_obj_set_style_text_font(t, tema::apoio(), 0);
  lv_obj_set_style_text_color(t, cor(c), 0);
}
const char* icone_de(const std::string& s) {
  if (s == "sensor") return tema::kTermometro;
  return s == "lampada" ? tema::kLampada : s == "tomada" ? tema::kTomada : s == "ar" ? tema::kFloco : s == "campainha" ? tema::kSino : tema::kEnergia;
}
const char* icone_ceu(TempoCeu c, bool dia) {
  switch (c) {
    case TempoCeu::Limpo: return dia ? tema::kSol : tema::kLua;
    case TempoCeu::Parcial: return dia ? tema::kNuvemSol : tema::kNuvem;
    case TempoCeu::Neblina: return tema::kNevoa;
    case TempoCeu::Garoa:
    case TempoCeu::Chuva: return tema::kChuva;
    case TempoCeu::Neve: return tema::kFloco;
    case TempoCeu::Tempestade: return tema::kRaioCeu;
    default: return tema::kNuvem;
  }
}
void desenhar_foto(lv_obj_t* pai, int x, int y, const ToqueUi& t) {
  lv_obj_t* q = caixa(pai, x, y, kFotoMaxL, kFotoMaxA, tema::kCartao, 0);
  auto img = t.foto.estado == EstadoFoto::Pronta ? foto(t.id) : nullptr;
  if (!img) {
    bool espera = t.foto.estado == EstadoFoto::Pedindo || t.foto.estado == EstadoFoto::Aguardando || t.foto.estado == EstadoFoto::Baixando;
    lv_obj_align(simbolo(q, tema::kCamera, 0, 0, tema::kTextoFraco, tema::icone_grande()), LV_ALIGN_CENTER, 0, -50);
    texto(q, espera ? "Buscando foto…" : txt::sem_foto(t.foto.motivo), 20, 125, kFotoMaxL - 40, tema::nome(), tema::kTexto, LV_TEXT_ALIGN_CENTER, 120);
    return;
  }
  // A imagem fica viva enquanto o objeto existir.
  struct Guarda { std::shared_ptr<const Imagem> img; lv_image_dsc_t d; };
  auto* g = new Guarda{img, {}};
  g->d.header.magic = LV_IMAGE_HEADER_MAGIC;
  g->d.header.cf = LV_COLOR_FORMAT_RGB565;
  g->d.header.w = img->largura;
  g->d.header.h = img->altura;
  g->d.header.stride = img->largura * 2;
  g->d.data = (const uint8_t*)img->pixels.data();
  g->d.data_size = img->pixels.size() * 2;
  lv_obj_t* o = lv_image_create(q);
  lv_image_set_src(o, &g->d);
  lv_obj_center(o);
  lv_obj_add_event_cb(o, [](lv_event_t* e) {
    auto* k = (Guarda*)lv_event_get_user_data(e);
    lv_image_cache_drop(&k->d);
    delete k;
  }, LV_EVENT_DELETE, g);
}

void alternar(const Aparelho& a, const Controle& c) {
  if (!a.online) return avisar(txt::erro(Erro::AparelhoSemSinal));
  auto atual = c.desejado ? c.desejado : c.confirmado;
  auto* b = atual ? std::get_if<bool>(&*atual) : nullptr;
  definir(a.id, c.codigo, Valor(!(b && *b)));
}
void cartao_controle(lv_obj_t* pai, int x, int y, int l, int a, const Aparelho& ap, const Controle* c, const std::string& id) {
  auto* v = c && c->confirmado ? std::get_if<bool>(&*c->confirmado) : nullptr;
  bool aceso = v && *v && ap.online;
  uint32_t t1 = aceso ? tema::kSobreLigado : tema::kTexto, t2 = aceso ? tema::kSobreLigado : tema::kTextoFraco;
  lv_obj_t* o = caixa(pai, x, y, l, a, aceso ? tema::kLigado : tema::kCartao);
  bool detalhe = l >= 200;
  int util = l - 24 - (detalhe ? tema::kAlvo : 0);
  std::string e = txt::estado(ap, c);
  if (c && interruptores(ap).size() > 1) {
    std::string t = txt::nome_controle(*c);
    e = detalhe ? t + " · " + e : e;
  } else if (auto p = brilho_pct(ap); p && aceso && e == "Ligada") {
    e += " · " + std::to_string(*p) + "%";
  }
  if (detalhe) {
    lv_point_t t;  // nome em até duas linhas; o estado vem logo abaixo
    lv_text_get_size(&t, ap.nome.c_str(), tema::nome(), 0, 0, util, LV_TEXT_FLAG_NONE);
    int lh = (int)lv_font_get_line_height(tema::nome()), hn = t.y > lh ? 2 * lh : lh;
    texto(o, ap.nome, 12, 8, util, tema::nome(), t1, LV_TEXT_ALIGN_LEFT, hn);
    texto(o, e, 12, LV_MAX(12 + hn, tema::kAlvo + 4), l - 24, tema::apoio(), t2);  // abaixo do botão, na largura toda
  } else {
    int la = (int)lv_font_get_line_height(tema::apoio());
    lv_obj_align(simbolo(o, icone_de(ap.icone), 0, 0, t1), LV_ALIGN_TOP_LEFT, 10, 4);
    texto(o, ap.nome, 8, a - 2 * la - 2, l - 14, tema::apoio(), t1);
    texto(o, e, 8, a - la - 2, l - 14, tema::apoio(), t2);
  }
  std::string aid = ap.id, cod = c ? c->codigo : "";
  alvo(o, id, [aid, cod] {
    const Aparelho* k = achar_aparelho(est().aparelhos, aid);
    const Controle* q = k ? achar_controle(*k, cod) : nullptr;
    if (q) alternar(*k, *q); else if (k) ir(T::Aparelho, aid);
  }, true);
  if (detalhe) {
    lv_obj_t* d = caixa(o, l - tema::kAlvo, 0, tema::kAlvo, tema::kAlvo, tema::kCartaoAlto);
    lv_obj_set_style_bg_opa(d, aceso ? LV_OPA_20 : LV_OPA_COVER, 0);
    lv_obj_center(simbolo(d, icone_de(ap.icone), 0, 0, t1));
    alvo(d, id + "/detalhes", [aid] { ir(T::Aparelho, aid); });
  }
}

namespace {
bool visivel(lv_obj_t* o, lv_area_t& r) {
  lv_obj_get_coords(o, &r);
  if (lv_obj_is_hidden(o)) return false;
  for (lv_obj_t* p = lv_obj_get_parent(o); p; p = lv_obj_get_parent(p)) {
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
  if (lv_obj_check_type(o, &lv_label_class) && lv_obj_get_style_text_font(o, LV_PART_MAIN) != tema::icone() &&
      lv_obj_get_style_text_font(o, LV_PART_MAIN) != tema::icone_grande())
    s = g_inteiros.count(o) ? g_inteiros[o] : lv_label_get_text(o);
  for (uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) {
    std::string f = letras(lv_obj_get_child(o, i));
    if (!f.empty()) s += (s.empty() ? "" : " | ") + f;
  }
  return s;
}
void andar(lv_obj_t* o, JsonArray as, JsonArray ts) {
  lv_area_t r, t;
  bool v = visivel(o, r);
  lv_obj_get_coords(o, &t);
  bool parcial = v && (lv_area_get_width(&r) != lv_area_get_width(&t) || lv_area_get_height(&r) != lv_area_get_height(&t));
  if (v) {
    if (auto it = g_alvos.find(o); it != g_alvos.end()) {
      JsonObject j = as.add<JsonObject>();
      j["id"] = it->second.id;
      por_area(j, r);
      j["texto"] = letras(o);
      j["principal"] = it->second.principal;
      j["parcial"] = parcial;  // meio escondido por rolagem
    }
    if (lv_obj_check_type(o, &lv_label_class)) {
      const lv_font_t* f = lv_obj_get_style_text_font(o, LV_PART_MAIN);
      if (f != tema::icone() && f != tema::icone_grande() && lv_label_get_text(o)[0]) {
        auto in = g_inteiros.find(o);
        std::string todo = in == g_inteiros.end() ? lv_label_get_text(o) : in->second;
        JsonObject j = ts.add<JsonObject>();
        j["t"] = todo;
        por_area(j, r);
        j["fonte"] = lv_font_get_line_height(f);
        j["reticencias"] = todo != lv_label_get_text(o);  // não coube inteiro
        j["parcial"] = parcial;
      }
    }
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
