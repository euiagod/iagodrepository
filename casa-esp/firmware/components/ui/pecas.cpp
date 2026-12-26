// Peças usadas por várias telas, feitas com o que arvore.h oferece.
#include <algorithm>
#include <cctype>
#include "ui_interno.h"

namespace ui {
using namespace casa;
namespace mov = tema::mov;
namespace {
int linha_de(const lv_font_t* f) { return (int)lv_font_get_line_height(f); }
lv_point_t medir(const std::string& s, const lv_font_t* f, int l) {
  lv_point_t t;
  lv_text_get_size(&t, s.c_str(), f, 0, 0, l, LV_TEXT_FLAG_NONE);
  return t;
}
bool cabe(const std::string& s, const lv_font_t* f, int l, int linhas) {
  // cada palavra precisa caber inteira: a LVGL parte palavras longas no meio
  size_t i = 0;
  while (i < s.size()) {
    size_t k = s.find(' ', i);
    if (k == std::string::npos) k = s.size();
    if (medir(s.substr(i, k - i), f, LV_COORD_MAX).x > l) return false;
    i = k + 1;
  }
  return medir(s, f, l).y <= linhas * linha_de(f);
}
}  // namespace

Nome caber(const std::string& s, int l, int a, const lv_font_t* maior) {
  if (cabe(s, maior, l, 1)) return {maior, linha_de(maior)};
  const lv_font_t* fs[] = {tema::corpo(), tema::apoio()};
  for (auto* f : fs) if (cabe(s, f, l, 1)) return {f, linha_de(f)};
  for (auto* f : fs) if (2 * linha_de(f) <= a && cabe(s, f, l, 2)) return {f, 2 * linha_de(f)};
  const lv_font_t* f = tema::apoio();
  return {f, 2 * linha_de(f) <= a ? 2 * linha_de(f) : linha_de(f)};
}

Nome caber_inteiro(const std::string& s, int l, int a) {
  int h = medir(s, tema::nome(), l).y;
  if (h <= std::min(a, 3 * linha_de(tema::nome()))) return {tema::nome(), h};
  h = medir(s, tema::corpo(), l).y;
  if (h <= a) return {tema::corpo(), h};
  return {tema::apoio(), std::min<int>(a, medir(s, tema::apoio(), l).y)};
}

lv_obj_t* botao(lv_obj_t* pai, int x, int y, int l, int a, const std::string& id, const std::string& r, Cb cb, bool pr, int32_t fundo, uint32_t letra, const char* ic) {
  Visual v;
  v.fundo = fundo;
  v.raio = tema::kRaioMenor + 2;
  lv_obj_t* o = carta(pai, id, x, y, l, a, v);
  int util = l - 8 - (ic ? 34 : 0);
  auto n = caber(r, util, a - 8, tema::corpo());
  if (ic) {
    int t = std::min<int>(medir(r, n.fonte, util).x, util), x0 = (l - t - 34) / 2;
    simbolo(o, ic, x0 + 12, a / 2, letra, tema::icone_menor());
    texto(o, r, x0 + 34, (a - n.altura) / 2, t + 2, n.fonte, letra, LV_TEXT_ALIGN_LEFT, n.altura);
  } else {
    texto(o, r, 4, (a - n.altura) / 2, l - 8, n.fonte, letra, LV_TEXT_ALIGN_CENTER, n.altura);
  }
  alvo(o, id, std::move(cb), pr);
  return o;
}
lv_obj_t* botao_icone(lv_obj_t* pai, int x, int y, int l, int a, const std::string& id, const char* ic, Cb cb, bool pr, int32_t fundo, uint32_t letra) {
  Visual v;
  v.fundo = fundo;
  v.raio = tema::kRaioMenor + 2;
  lv_obj_t* o = carta(pai, id, x, y, l, a, v);
  simbolo(o, ic, l / 2, a / 2, letra);
  alvo(o, id, std::move(cb), pr);
  return o;
}
void topo(lv_obj_t* pai, const std::string& t, int direita) {
  botao_icone(pai, 0, 0, tema::kAlvoPrincipal, tema::kAlvo, "voltar", tema::kVoltar, voltar, false, -1);
  int l = tema::kL - tema::kAlvoPrincipal - tema::kMargem - direita - (direita ? 8 : 0);
  auto n = caber(t, l, tema::kAlvo);
  texto(pai, t, tema::kAlvoPrincipal, (tema::kAlvo - n.altura) / 2, l, n.fonte, tema::kTexto, LV_TEXT_ALIGN_LEFT, n.altura);
}

// ------------------------------------------------------------------ listas
namespace {
constexpr int kLinhaL = tema::kL - 2 * tema::kMargem;
constexpr int kLinhaA = tema::kAlvoPrincipal;
lv_obj_t* fila(lv_obj_t* l, const std::string& chave, const Visual& v, int a = kLinhaA) {
  int& y = fluxo(l);
  lv_obj_t* o = carta(l, chave, tema::kMargem, y, kLinhaL, a, v);
  lv_obj_set_snappable(o, true);
  y += a + 6;
  return o;
}
Visual v_fila(bool toca) {
  Visual v;
  v.raio = tema::kRaioMenor + 2;
  if (!toca) v.fundo = -1;  // só informa: sem superfície de botão
  return v;
}
}  // namespace
lv_obj_t* lista(lv_obj_t* pai, int y) {
  lv_obj_t* o = caixa(pai, 0, y, tema::kL, tema::kA - y, -1, 0, "lista");
  lv_obj_set_scrollable(o, true);
  lv_obj_set_clickable(o, true);
  lv_obj_set_scroll_dir(o, LV_DIR_VER);
  lv_obj_set_scroll_snap_y(o, LV_SCROLL_SNAP_START);
  lv_obj_set_scrollbar_mode(o, LV_SCROLLBAR_MODE_OFF);
  if (lv_obj_get_style_pad_bottom(o, LV_PART_MAIN) != tema::kMargem) lv_obj_set_style_pad_bottom(o, tema::kMargem, 0);
  return o;
}
lv_obj_t* linha(lv_obj_t* l, const std::string& id, const std::string& t, const std::string& v, Cb cb, const char* ic, bool marcado) {
  bool toca = (bool)cb;
  lv_obj_t* o = fila(l, id.empty() ? "i/" + t : id, v_fila(toca));
  int x = tema::kRecuo + 2;
  if (ic) { simbolo(o, ic, 30, kLinhaA / 2, marcado ? tema::d().realce : tema::kTextoFraco); x = 58; }
  int util = kLinhaL - x - (toca ? 40 : tema::kRecuo);
  if (v.empty()) {
    auto n = caber(t, util, kLinhaA - 8, tema::corpo());
    texto(o, t, x, (kLinhaA - n.altura) / 2, util, n.fonte, tema::kTexto, LV_TEXT_ALIGN_LEFT, n.altura);
  } else {
    texto(o, t, x, 8, util, tema::corpo());
    texto(o, v, x, 34, util, tema::apoio(), tema::kTextoFraco);
  }
  if (toca) { simbolo(o, tema::kSeta, kLinhaL - 24, kLinhaA / 2, tema::kTextoFraco, tema::icone_menor()); alvo(o, id, std::move(cb)); }
  return o;
}
void linha_liga(lv_obj_t* l, const std::string& id, const std::string& t, bool on, Cb cb, const std::string& detalhe) {
  lv_obj_t* o = fila(l, id, v_fila(true));
  int util = kLinhaL - tema::kRecuo - 96;
  auto n = caber(t, util, detalhe.empty() ? kLinhaA - 8 : 28, tema::corpo());
  texto(o, t, tema::kRecuo + 2, detalhe.empty() ? (kLinhaA - n.altura) / 2 : 8, util, n.fonte, tema::kTexto, LV_TEXT_ALIGN_LEFT, n.altura);
  if (!detalhe.empty()) texto(o, detalhe, tema::kRecuo + 2, 34, util, tema::apoio(), tema::kTextoFraco);
  Visual p;
  p.pilula = true;
  p.aceso = on;
  carta(o, "pilula", kLinhaL - 72, (kLinhaA - 32) / 2, 58, 32, p);
  alvo(o, id, std::move(cb));
}
void linha_escolha(lv_obj_t* l, const std::string& id, const std::string& t, bool esta, Cb cb, const char* ic, const std::string& detalhe) {
  Visual v = v_fila(true);
  if (esta) { v.borda = tema::d().realce; v.fundo = tema::kCartao; }
  lv_obj_t* o = fila(l, id, v);
  int x = tema::kRecuo + 2;
  if (ic) { simbolo(o, ic, 30, kLinhaA / 2, esta ? tema::d().realce : tema::kTextoFraco); x = 58; }
  int util = kLinhaL - x - 52;
  auto n = caber(t, util, detalhe.empty() ? kLinhaA - 8 : 28, tema::corpo());
  texto(o, t, x, detalhe.empty() ? (kLinhaA - n.altura) / 2 : 8, util, n.fonte, tema::kTexto, LV_TEXT_ALIGN_LEFT, n.altura);
  if (!detalhe.empty()) texto(o, detalhe, x, 34, util, tema::apoio(), tema::kTextoFraco);
  if (esta) simbolo(o, tema::kCerto, kLinhaL - 28, kLinhaA / 2, tema::d().realce);
  alvo(o, id, std::move(cb));
}
void linha_ajuste(lv_obj_t* l, const std::string& id, const std::string& t, const std::string& v, Cb menos, Cb mais) {
  lv_obj_t* o = fila(l, "a/" + id, v_fila(false));
  texto(o, t, tema::kRecuo + 2, (kLinhaA - linha_de(tema::corpo())) / 2, 220, tema::corpo());
  botao_icone(o, kLinhaL - 214, 0, 66, kLinhaA, id + "_menos", tema::kMenos, std::move(menos));
  texto(o, v, kLinhaL - 148, (kLinhaA - linha_de(tema::corpo())) / 2, 82, tema::corpo(), tema::kTexto, LV_TEXT_ALIGN_CENTER);
  botao_icone(o, kLinhaL - 66, 0, 66, kLinhaA, id + "_mais", tema::kMais, std::move(mais));
}
void paragrafo(lv_obj_t* l, const std::string& s, uint32_t c) {
  int& y = fluxo(l);
  int util = kLinhaL - 2 * tema::kRecuo, a = medir(s, tema::apoio(), util).y;
  texto(l, s, tema::kMargem + tema::kRecuo + 2, y + 6, util, tema::apoio(), c, LV_TEXT_ALIGN_LEFT, a);
  y += a + 16;
}
void vazio(lv_obj_t* p, int y, int a, const char* ic, const std::string& s) {
  int h = medir(s, tema::corpo(), 360).y, t = y + (a - h - 64) / 2;
  simbolo(p, ic, tema::kL / 2, t + 22, tema::kTextoFraco, tema::icone_grande());
  texto(p, s, (tema::kL - 360) / 2, t + 64, 360, tema::corpo(), tema::kTexto, LV_TEXT_ALIGN_CENTER, h);
}

// ------------------------------------------------------------------ ícones
const char* icone_de(const std::string& s) {
  if (s == "sensor") return tema::kTermometro;
  return s == "lampada" ? tema::kLampada : s == "tomada" ? tema::kTomada : s == "ar" ? tema::kAr : s == "campainha" ? tema::kSino : tema::kEnergia;
}
const char* icone_comodo(const std::string& nome) {
  std::string s;  // minúsculas, com os acentos que importam já trocados
  for (size_t i = 0; i < nome.size(); ++i) {
    unsigned char c = nome[i];
    if (c == 0xC3 && i + 1 < nome.size()) {
      unsigned char k = (unsigned char)nome[++i] | 0x20;
      s += k >= 0xA0 && k <= 0xA5 ? 'a' : k == 0xA7 ? 'c' : k >= 0xA8 && k <= 0xAB ? 'e' : k >= 0xAC && k <= 0xAF ? 'i' : k >= 0xB2 && k <= 0xB6 ? 'o' : k >= 0xB9 && k <= 0xBC ? 'u' : '?';
    } else s += (char)std::tolower(c);
  }
  static const struct { const char *parte, *icone; } t[] = {
      {"jantar", tema::kTalheres}, {"sala", tema::kSofa}, {"estar", tema::kSofa}, {"tv", tema::kSofa}, {"cozinha", tema::kTalheres}, {"copa", tema::kCafe},
      {"crianca", tema::kBrinquedo}, {"bebe", tema::kBrinquedo}, {"filh", tema::kBrinquedo}, {"quarto", tema::kCama}, {"suite", tema::kCama}, {"escritorio", tema::kMesa},
      {"estudo", tema::kMesa}, {"trabalho", tema::kMesa}, {"banh", tema::kBanho}, {"lavabo", tema::kBanho}, {"garagem", tema::kCarro}, {"varanda", tema::kPlanta},
      {"sacada", tema::kPlanta}, {"quintal", tema::kArvore}, {"jardim", tema::kArvore}, {"servico", tema::kLavar}, {"lavanderia", tema::kLavar},
      {"entrada", tema::kPorta}, {"corredor", tema::kPorta}, {"hall", tema::kPorta}, {"outros", tema::kGrade}, {"aparelhos", tema::kGrade}};
  for (auto& k : t) if (s.find(k.parte) != std::string::npos) return k.icone;
  return tema::kCasa;
}
const char* icone_ceu(TempoCeu c, bool dia) {
  switch (c) {
    case TempoCeu::Limpo: return dia ? tema::kSol : tema::kLua;
    case TempoCeu::Neblina: return tema::kNevoa;
    case TempoCeu::Garoa:
    case TempoCeu::Chuva: return tema::kChuva;
    case TempoCeu::Neve: return tema::kFloco;
    case TempoCeu::Tempestade: return tema::kRaioCeu;
    default: return tema::kNuvem;
  }
}

// ------------------------------------------------------------------ foto
namespace {
// Amplia uma vez só, com média entre vizinhos. Depois disso desenhar é copiar.
void ampliar(const Imagem& o, uint16_t* d, int l, int a) {
  int px = ((o.largura - 1) << 8) / std::max(1, l - 1), py = ((o.altura - 1) << 8) / std::max(1, a - 1);
  auto abre = [](uint32_t c) { return (c | c << 16) & 0x07E0F81Fu; };
  for (int y = 0; y < a; ++y) {
    int sy = y * py, y0 = sy >> 8, fy = (sy & 255) >> 3;
    const uint16_t* a0 = &o.pixels[y0 * o.largura];
    const uint16_t* a1 = y0 + 1 < o.altura ? a0 + o.largura : a0;
    for (int x = 0; x < l; ++x) {
      int sx = x * px, x0 = sx >> 8, fx = (sx & 255) >> 3, x1 = std::min(x0 + 1, o.largura - 1);
      uint32_t c0 = ((abre(a0[x0]) * (32 - fx) + abre(a0[x1]) * fx) >> 5) & 0x07E0F81Fu;
      uint32_t c1 = ((abre(a1[x0]) * (32 - fx) + abre(a1[x1]) * fx) >> 5) & 0x07E0F81Fu;
      uint32_t c = ((c0 * (32 - fy) + c1 * fy) >> 5) & 0x07E0F81Fu;
      *d++ = (uint16_t)(c | c >> 16);
    }
  }
}
void ex_cortina(void* o, int32_t v) {  // a foto se abre do meio para as bordas, sem transparência
  auto* q = (lv_obj_t*)o;
  int a = lv_obj_get_height(lv_obj_get_parent(q));
  lv_obj_set_height(q, a * v / 256);
  lv_obj_set_y(q, (a - a * v / 256) / 2);
}
}  // namespace
int desenhar_foto(lv_obj_t* p, int x, int y, int l, int a, const ToqueUi& t) {
  auto img = foto(t.id);
  if (!img || img->largura <= 0 || img->altura <= 0) return 0;
  int fl = l, fa = l * img->altura / img->largura;
  if (fa > a) { fa = a; fl = a * img->largura / img->altura; }
  // No máximo 1,5 vez: acima disso só amplia o borrão.
  if (fl * 2 > img->largura * 3) { fl = img->largura * 3 / 2; fa = img->altura * 3 / 2; }
  lv_obj_t* j = caixa(p, x + (l - fl) / 2, y, fl, fa, tema::kFundo, 0, "foto/" + t.id);  // a janela por onde a foto se abre
  bool novo;
  // A imagem fica viva enquanto o objeto existir.
  struct Guarda { std::shared_ptr<const Imagem> img; uint16_t* maior; lv_image_dsc_t d; };
  lv_obj_t* corte = caixa(j, 0, 0, fl, fa, tema::kFundo, 0, "corte");
  lv_obj_t* o = objeto(corte, "imagem", 0, 0, novo, [&](lv_obj_t* pai) {
    auto* g = new Guarda{img, nullptr, {}};
    if (fl != img->largura || fa != img->altura) {
      g->maior = (uint16_t*)lv_malloc((size_t)fl * fa * 2);
      if (g->maior) ampliar(*img, g->maior, fl, fa);
    }
    g->d.header.magic = LV_IMAGE_HEADER_MAGIC;
    g->d.header.cf = LV_COLOR_FORMAT_RGB565;
    g->d.header.w = g->maior ? fl : img->largura;
    g->d.header.h = g->maior ? fa : img->altura;
    g->d.header.stride = g->d.header.w * 2;
    g->d.data = g->maior ? (const uint8_t*)g->maior : (const uint8_t*)img->pixels.data();
    g->d.data_size = g->d.header.stride * g->d.header.h;
    if (g->maior) g->img.reset();  // a cópia maior basta
    lv_obj_t* i = lv_image_create(pai);
    lv_image_set_src(i, &g->d);
    lv_obj_add_event_cb(i, [](lv_event_t* e) {
      auto* k = (Guarda*)lv_event_get_user_data(e);
      lv_image_cache_drop(&k->d);
      lv_free(k->maior);
      delete k;
    }, LV_EVENT_DELETE, g);
    return i;
  });
  if (novo) {
    lv_obj_align(o, LV_ALIGN_CENTER, 0, 0);
    animar(corte, ex_cortina, 12, 256, mov::kFoto);
  }
  return fa;
}

// ------------------------------------------------------------------ luz
LuzUi ler_luz(const Aparelho& a) {
  LuzUi u;
  u.l = luz(a);
  u.modo = achar_controle(a, "work_mode");
  if (u.modo && u.modo->tipo != TipoControle::Opcao) u.modo = nullptr;
  auto* c = u.modo;
  auto& v = c && c->desejado ? c->desejado : c ? c->confirmado : std::optional<Valor>{};
  if (v) if (auto* s = std::get_if<std::string>(&*v)) u.em = *s;
  return u;
}
std::optional<int> intensidade_pct(const Aparelho& a) {
  auto u = ler_luz(a);
  if (u.cor()) if (auto c = cor_atual(*u.l.cor)) return std::max(1, c->v);
  return brilho_pct(a);
}
uint32_t cor_da_luz(const Aparelho& a) {
  auto u = ler_luz(a);
  if (u.cor()) {
    auto c = u.l.cor->desejado ? ler_cor(*u.l.cor, *u.l.cor->desejado) : std::nullopt;
    if (!c) c = cor_atual(*u.l.cor);
    lv_color_t k = lv_color_hsv_to_rgb((uint16_t)c->h, (uint8_t)c->s, 100);
    return (uint32_t)k.red << 16 | (uint32_t)k.green << 8 | k.blue;
  }
  if (!u.l.branco || (!u.em.empty() && u.em != "white")) return tema::d().cheio;
  auto& b = *u.l.branco;
  auto& v = b.desejado ? b.desejado : b.confirmado;
  auto* n = v ? std::get_if<int64_t>(&*v) : nullptr;
  if (!n) return tema::d().cheio;
  int k = para_pct(b, *n) * 512 / 100;
  return k < 256 ? misturar(tema::kLuzQuente, tema::kLuzNeutra, k) : misturar(tema::kLuzNeutra, tema::kLuzFria, k - 256);
}

// ------------------------------------------------------------------ cartão de aparelho
std::string o_que_couber(const std::string& longo, const std::string& curto, int l, int a) {
  return cabe(longo, tema::apoio(), l, a >= 2 * linha_de(tema::apoio()) ? 2 : 1) ? longo : curto;
}
int altura_estado(const std::string& s, int l, int a) {
  int lh = linha_de(tema::apoio());
  return 2 * lh <= a && !cabe(s, tema::apoio(), l, 1) ? 2 * lh : lh;
}
void cartao_controle(lv_obj_t* pai, int x, int y, int l, int a, const Aparelho& ap, const Controle* c, const std::string& id) {
  const auto& d = tema::d();
  auto* v = c && c->confirmado ? std::get_if<bool>(&*c->confirmado) : nullptr;
  bool aceso = v && *v && ap.online, mini = l < 170, alto = a >= 190, deitado = !mini && a < 108;
  bool detalhe = !mini && !deitado && c;  // sem controle, o cartão todo já abre a tela
  std::string e = txt::estado(ap, c);
  std::string curto = txt::estado(ap, c, true);  // "Ligada?" onde a frase não cabe
  if (mini) e = curto;
  bool falhou = c && ap.online && ciclo(*c) == Ciclo::Falhou;
  int pct = aceso ? intensidade_pct(ap).value_or(-1) : -1;  // -1: não tem
  bool varias = c && interruptores(ap).size() > 1;
  if (varias && !mini) { e = txt::nome_controle(*c) + " · " + e; curto = txt::nome_controle(*c) + " · " + curto; }
  else if (pct >= 0 && !alto && !mini && e == "Ligada") e += " · " + std::to_string(pct) + "%";
  Visual vis;
  vis.aceso = aceso;
  vis.pendente = c && c->desejado.has_value();
  vis.erro = falhou;
  bool justo = a < 130;
  vis.ir = mini ? 0 : std::min(justo && !deitado ? 20 : tema::kCirculo, a / 2 - 8);
  int rec = deitado ? 8 : justo ? 10 : tema::kRecuo;
  if (mini) { vis.ix = 24; vis.iy = 21; vis.raio = tema::kRaioMenor + 2; }
  else if (deitado) { vis.ix = rec + vis.ir; vis.iy = a / 2; }
  else { vis.ix = rec + vis.ir; vis.iy = rec + vis.ir; }
  lv_obj_t* o = carta(pai, id, x, y, l, a, vis);
  const char* ic = !ap.online ? tema::kSemWifi : icone_de(ap.icone);
  uint32_t fraco = falhou || !ap.online ? tema::kProblema : tema::kTextoFraco;
  simbolo(o, ic, vis.ix, vis.iy, ap.online ? tema::kTexto : tema::kTextoFraco, tema::icone(), d.sobre);
  int lh = linha_de(tema::apoio());
  if (mini) {
    texto(o, ap.nome, 10, a - 2 * lh - 2, l - 16, tema::apoio(), tema::kTexto, LV_TEXT_ALIGN_LEFT, 0, d.sobre);
    texto(o, e, 10, a - lh - 3, l - 16, tema::apoio(), fraco, LV_TEXT_ALIGN_LEFT, 0, d.sobre_fraco);
  } else if (deitado) {
    int tx = vis.ix + vis.ir + 12, util = l - tx - 10;
    auto n = caber(ap.nome, util, a - lh - 6);
    e = o_que_couber(e, curto, util, a - n.altura - 4);
    int eh = altura_estado(e, util, a - n.altura - 4), t = (a - n.altura - eh) / 2;
    texto(o, ap.nome, tx, t, util, n.fonte, tema::kTexto, LV_TEXT_ALIGN_LEFT, n.altura, d.sobre);
    texto(o, e, tx, t + n.altura, util, tema::apoio(), fraco, LV_TEXT_ALIGN_LEFT, eh, d.sobre_fraco);
  } else {
    int util = l - 2 * rec, livre = a - vis.iy - vis.ir - rec - 28;
    e = o_que_couber(e, curto, l - rec - 6, livre);
    int eh = altura_estado(e, l - rec - 6, livre), ye = a - rec - eh + 4;
    auto n = caber(ap.nome, util, ye - (vis.iy + vis.ir) - 2);
    texto(o, ap.nome, rec, ye - n.altura, util, n.fonte, tema::kTexto, LV_TEXT_ALIGN_LEFT, n.altura, d.sobre);
    std::string valor = pct >= 0 && !vis.pendente ? std::to_string(pct) + "%" : "";
    if (!c && ap.online) {  // sensor: a temperatura é o que interessa
      auto ls = leituras(ap);
      auto* t = achar_leitura(ls, TipoLeitura::Temperatura);
      auto* um = achar_leitura(ls, TipoLeitura::Umidade);
      if (alto && t && !t->velha) { e = um ? "Umidade " + um->texto : "Temperatura"; valor = t->texto; if (auto k = valor.find(" °C"); k != std::string::npos) valor = valor.substr(0, k) + "°"; }
    }
    texto(o, e, rec, ye, l - rec - 6, tema::apoio(), fraco, LV_TEXT_ALIGN_LEFT, eh, d.sobre_fraco);
    if (alto && !valor.empty()) texto(o, valor, rec, ye - n.altura - 50, util, tema::grande(), tema::kTexto, LV_TEXT_ALIGN_LEFT, 0, d.sobre);
  }
  std::string aid = ap.id, cod = c ? c->codigo : "";
  alvo(o, id, [aid, cod] {
    const Aparelho* k = achar_aparelho(est().aparelhos, aid);
    const Controle* q = k ? achar_controle(*k, cod) : nullptr;
    if (q) alternar(*k, *q); else if (k) ir(T::Aparelho, aid);
  }, true);
  if (detalhe) {
    Visual b;
    b.fundo = -1;
    b.raio = tema::kRaio;
    lv_obj_t* q = carta(o, "detalhes", l - tema::kAlvo, 0, tema::kAlvo, tema::kAlvo, b);
    simbolo(q, tema::kControles, tema::kAlvo / 2, tema::kAlvo / 2, tema::kTextoFraco, tema::icone_menor(), d.sobre);
    alvo(q, id + "/detalhes", [aid] { ir(T::Aparelho, aid); });
  }
}

// ------------------------------------------------------------------ distribuição e páginas
std::vector<int> por_pagina(int n) {
  int p = std::max(1, (n + 3) / 4);
  std::vector<int> v;
  for (int i = 0; i < p; ++i) v.push_back(n / p + (i < n % p));
  return v;
}
Distribuicao lugar_cartao(int i, int n, int l, int a) {
  int e = tema::kEspaco, ml = (l - e) / 2, ma = (a - e) / 2;
  if (n == 1) return {0, 0, l, a};
  if (n == 2) return {i * (ml + e), 0, ml, a};
  if (n == 3) return i ? Distribuicao{ml + e, (i - 1) * (ma + e), ml, ma} : Distribuicao{0, 0, ml, a};
  return {(i % 2) * (ml + e), (i / 2) * (ma + e), ml, ma};
}
namespace {
struct Paginas { int n = 1, atual = 0; bool livre = true; std::function<void(int)> mudou; };
void ao_rolar(lv_event_t* e) {
  auto* o = (lv_obj_t*)lv_event_get_current_target(e);
  if (lv_event_get_target(e) != o) return;
  auto* g = (Paginas*)lv_event_get_user_data(e);
  switch (lv_event_get_code(e)) {
    case LV_EVENT_DELETE: delete g; return;
    case LV_EVENT_SCROLL_BEGIN:
      if (auto* a = (lv_anim_t*)lv_event_get_param(e)) { lv_anim_set_duration(a, mov::kPagina); lv_anim_set_path_cb(a, mov::suave); }
      else if (g->mudou && lv_indev_active()) g->mudou(-1);  // o dedo assumiu
      return;
    case LV_EVENT_SCROLL_END:
      if (g->mudou && !lv_indev_get_scroll_obj(lv_indev_active())) g->mudou(g->atual);
      return;
    case LV_EVENT_SCROLL: {
      int k = std::clamp((int)(lv_obj_get_scroll_x(o) + tema::kL / 2) / tema::kL, 0, g->n - 1);
      if (k != g->atual) { g->atual = k; if (g->mudou) g->mudou(k); }
      return;
    }
    case LV_EVENT_GESTURE: {  // sem deslizar: o gesto troca de uma vez
      auto* d = lv_indev_active();
      auto k = g->atual + (lv_indev_get_gesture_dir(d) == LV_DIR_LEFT ? 1 : lv_indev_get_gesture_dir(d) == LV_DIR_RIGHT ? -1 : 0);
      if (g->livre || k == g->atual || k < 0 || k >= g->n) return;
      lv_indev_wait_release(d);
      lv_obj_scroll_to_x(o, k * tema::kL, LV_ANIM_OFF);
      return;
    }
    default: return;
  }
}
}  // namespace
lv_obj_t* paginador(lv_obj_t* pai, const char* chave, int y, int a, int n, int atual, std::function<void(int)> mudou) {
  lv_obj_t* o = caixa(pai, 0, y, tema::kL, a, -1, 0, chave);
  Paginas* g = nullptr;
  for (uint32_t i = 0; i < lv_obj_get_event_count(o); ++i) {
    auto* d = lv_obj_get_event_dsc(o, i);
    if (lv_event_dsc_get_cb(d) == ao_rolar) g = (Paginas*)lv_event_dsc_get_user_data(d);
  }
  bool novo = !g;
  if (novo) {
    g = new Paginas;
    g->atual = atual;
    lv_obj_add_event_cb(o, ao_rolar, LV_EVENT_ALL, g);
    lv_obj_set_scroll_dir(o, LV_DIR_HOR);
    lv_obj_set_scroll_snap_x(o, LV_SCROLL_SNAP_START);
    lv_obj_set_scroll_one(o, true);
    lv_obj_set_scrollbar_mode(o, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_gesture_bubble(o, false);
    lv_obj_set_clickable(o, true);
  }
  g->n = n;
  g->mudou = std::move(mudou);
  g->livre = n > 1 && mov::duracao(1, mov::Tipo::TelaInteira);
  lv_obj_set_scrollable(o, g->livre);
  return o;
}
lv_obj_t* pagina(lv_obj_t* p, int i) {
  lv_obj_t* o = caixa(p, i * tema::kL, 0, tema::kL, lv_obj_get_style_height(p, LV_PART_MAIN), -1, 0, "p" + std::to_string(i));
  lv_obj_set_snappable(o, true);
  return o;
}
int pagina_na_tela(lv_obj_t* o) { return (int)(lv_obj_get_scroll_x(o) + tema::kL / 2) / tema::kL; }
void levar_pagina(lv_obj_t* o, int i, bool desliza) {
  if (lv_anim_get(o, nullptr)) return;
  for (lv_indev_t* d = lv_indev_get_next(nullptr); d; d = lv_indev_get_next(d)) if (lv_indev_get_scroll_obj(d) == o) return;
  if (lv_obj_get_scroll_x(o) == i * tema::kL) return;
  lv_obj_update_layout(o);
  lv_obj_scroll_to_x(o, i * tema::kL, desliza && mov::duracao(1, mov::Tipo::TelaInteira) ? LV_ANIM_ON : LV_ANIM_OFF);
}
void pontos(lv_obj_t* p, int y, int n, int atual) {
  if (n < 2) return;
  int l = 22 + (n - 1) * 14, x = (tema::kL - l) / 2;
  for (int i = 0; i < n; ++i) {
    int k = i == atual ? 22 : 8;
    caixa(p, x, y, k, 5, i == atual ? tema::kTexto : tema::kBorda, 3, "ponto" + std::to_string(i));
    x += k + 6;
  }
}
}  // namespace ui
