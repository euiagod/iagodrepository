// Peças usadas por várias telas, feitas com o que arvore.h oferece.
#include <algorithm>
#include <cctype>
#include <cstring>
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

int largura_de(const std::string& s, const lv_font_t* f) { return (int)medir(s, f, LV_COORD_MAX).x; }

Nome caber(const std::string& s, int l, int a, const lv_font_t* maior) {
  if (cabe(s, maior, l, 1)) return {maior, linha_de(maior)};
  const lv_font_t* fs[] = {tema::nome(), tema::apoio()};
  for (auto* f : fs) {
    if (linha_de(f) > linha_de(maior)) continue;
    if (cabe(s, f, l, 1)) return {f, linha_de(f)};
    if (2 * linha_de(f) <= a && cabe(s, f, l, 2)) return {f, 2 * linha_de(f)};
  }
  const lv_font_t* f = tema::apoio();
  int q = std::clamp(a / linha_de(f), 1, 3);
  return {f, q * linha_de(f)};
}

Nome caber_inteiro(const std::string& s, int l, int a) {
  int h = medir(s, tema::corpo(), l).y;
  if (h <= a) return {tema::corpo(), h};
  return {tema::apoio(), std::min<int>(a, medir(s, tema::apoio(), l).y)};
}

lv_obj_t* botao(lv_obj_t* pai, int x, int y, int l, int a, const std::string& id, const std::string& r, Cb cb, bool pr, int32_t fundo, uint32_t letra, const char* ic) {
  Visual v;
  v.fundo = fundo;
  v.raio = std::min(a / 2, 28);
  lv_obj_t* o = carta(pai, id, x, y, l, a, v);
  int util = l - 16 - (ic ? 32 : 0);
  auto n = caber(r, util, a - 8, tema::nome());
  if (ic) {
    int t = std::min<int>(medir(r, n.fonte, util).x, util), x0 = (l - t - 32) / 2;
    simbolo(o, ic, x0 + 11, a / 2, letra, tema::icone_menor());
    texto(o, r, x0 + 32, (a - n.altura) / 2, t + 2, n.fonte, letra, LV_TEXT_ALIGN_LEFT, n.altura);
  } else {
    texto(o, r, 8, (a - n.altura) / 2, l - 16, n.fonte, letra, LV_TEXT_ALIGN_CENTER, n.altura);
  }
  alvo(o, id, std::move(cb), pr);
  return o;
}
lv_obj_t* botao_icone(lv_obj_t* pai, int x, int y, int l, int a, const std::string& id, const char* ic, Cb cb, int folga, int32_t fundo, uint32_t letra) {
  Visual v;
  v.fundo = fundo;
  v.raio = a / 2;
  v.folga = folga;
  lv_obj_t* o = carta(pai, id, x, y, l, a, v);
  simbolo(o, ic, l / 2, a / 2, letra, tema::icone_menor());
  alvo(o, id, std::move(cb));
  return o;
}
void topo(lv_obj_t* pai, const std::string& t, int direita) {
  std::string de = nome_anterior();
  int tl = largura_de(t, tema::titulo()), dl = largura_de(de, tema::corpo()), m = tema::kTopo / 2 + 2;
  auto sobra = [&](int esq) { return tema::kL - esq - std::max(direita, 12) - 12; };
  if (dl > 120 || tl > sobra(dl + 40)) { de = "Voltar"; dl = largura_de(de, tema::corpo()); }
  if (tl > sobra(dl + 40)) { de.clear(); dl = 12; }  // só a seta: o título vale mais
  int esq = dl + 40;
  Visual v;
  v.fundo = -1;
  v.raio = tema::kRaioMenor;
  lv_obj_t* o = carta(pai, "voltar", 2, 0, std::max(esq, 64), tema::kTopo, v);
  simbolo(o, tema::kVoltar, 20, m, tema::kAcao);
  texto(o, de, 32, m - linha_de(tema::corpo()) / 2, dl + 4, tema::corpo(), tema::kAcao);
  alvo(o, "voltar", voltar);
  int x = esq + 6, l = sobra(esq) + 4, meio = std::min(tema::kL / 2 - x, tema::kL / 2 - std::max(direita, 12) - 6);
  if (tl <= 2 * meio) { x = tema::kL / 2 - meio; l = 2 * meio; }
  auto n = caber(t, l, 44, tema::titulo());
  texto(pai, t, x, m - n.altura / 2, l, n.fonte, tema::kTexto, LV_TEXT_ALIGN_CENTER, n.altura);
}

// ------------------------------------------------------------------ peça: bolha do ícone, nome e estado
lv_obj_t* peca(lv_obj_t* pai, const std::string& chave, int x, int y, int l, int a, const Peca& p) {
  const auto& d = tema::d();
  int lh = linha_de(tema::apoio());
  bool mini = l < 150, alto = a >= 140 || (mini && a >= 90), aceso = p.aceso;
  Visual v;
  v.aceso = aceso;
  v.tom = (int32_t)p.tom;
  v.circulo = p.colorida ? misturar(tema::kPreto, p.tom, d.selo) : tema::kBolha;
  v.pendente = p.pendente;
  v.erro = p.ruim && p.erro;
  v.ir = std::min(tema::kCirculo, a / 2 - 6);
  v.ix = (alto ? tema::kRecuo : 12) + v.ir;
  v.iy = alto ? tema::kRecuo + v.ir : a / 2;
  lv_obj_t* o = carta(pai, chave, x, y, l, a, v);
  simbolo(o, p.icone, v.ix, v.iy, p.colorida ? tema::kBranco : p.apagada ? tema::kInativo : tema::kSimbolo, tema::icone_menor(), tema::kBranco);
  uint32_t fraco = p.ruim ? tema::kProblema : tema::kTextoFraco;
  int32_t aceso_fraco = p.ruim ? 0xB3261E : (int32_t)d.sobre_fraco;
  if (!alto) {
    int tx = v.ix + v.ir + 11, util = l - tx - std::max(p.livre, 10);
    auto n = caber(p.nome, util, a - lh - 4);
    std::string e = o_que_couber(p.estado, p.curto.empty() ? p.estado : p.curto, util, a - n.altura - 10);
    int eh = e.empty() ? 0 : altura_estado(e, util, a - n.altura - 10), t = (a - n.altura - eh) / 2;
    texto(o, p.nome, tx, t, util, n.fonte, tema::kTexto, LV_TEXT_ALIGN_LEFT, n.altura, d.sobre);
    texto(o, e, tx, t + n.altura, util, tema::apoio(), fraco, LV_TEXT_ALIGN_LEFT, eh, aceso_fraco);
    return o;
  }
  int rec = tema::kRecuo, util = l - 2 * rec, cima = v.iy + v.ir + 4, livre = a - cima - rec - linha_de(tema::nome());
  std::string e = o_que_couber(p.estado, p.curto.empty() ? p.estado : p.curto, util, livre);
  int eh = e.empty() ? 0 : altura_estado(e, util, livre), ye = a - rec - eh + 2;
  auto n = caber(p.nome, util, ye - cima);
  texto(o, p.nome, rec, ye - n.altura, util, n.fonte, tema::kTexto, LV_TEXT_ALIGN_LEFT, n.altura, d.sobre);
  texto(o, e, rec, ye, util, tema::apoio(), fraco, LV_TEXT_ALIGN_LEFT, eh, aceso_fraco);
  int hv = linha_de(tema::grande());
  if (!p.valor.empty() && ye - n.altura - hv >= cima) texto(o, p.valor, rec, ye - n.altura - hv - 2, util, tema::grande(), tema::kTexto, LV_TEXT_ALIGN_LEFT, 0, d.sobre);
  return o;
}

// ------------------------------------------------------------------ listas
namespace {
constexpr int kLinhaL = tema::kL - 2 * tema::kMargem;
constexpr int kLinhaA = tema::kAlvo;
lv_obj_t* fila(lv_obj_t* l, const std::string& chave, bool icone, int a = kLinhaA) {
  int& y = fluxo(l);
  Visual v;
  v.item = true;
  v.raio = tema::kRaioMenor;
  v.divisa = icone ? 58 : 16;
  lv_obj_t* o = carta(l, chave, tema::kMargem, y, kLinhaL, a, v);
  lv_obj_set_snappable(o, true);
  y += a;
  return o;
}
int selo(lv_obj_t* o, const char* ic) {  // o quadrinho colorido; devolve onde o texto começa
  if (!ic) return 16;
  lv_obj_t* q = caixa(o, 14, (kLinhaA - 32) / 2, 32, 32, (int32_t)cor_do_icone(ic), 9, "selo");
  simbolo(q, ic, 16, 16, tema::kBranco, tema::icone_menor());
  return 58;
}
// Nome à esquerda; o valor vai à direita se couber, senão embaixo.
void nome_valor(lv_obj_t* o, const std::string& t, const std::string& v, int x, int util, uint32_t c = tema::kTexto) {
  if (v.empty()) {
    auto n = caber(t, util, kLinhaA - 8);
    texto(o, t, x, (kLinhaA - n.altura) / 2, util, n.fonte, c, LV_TEXT_ALIGN_LEFT, n.altura);
    return;
  }
  int tl = largura_de(t, tema::nome()), vl = largura_de(v, tema::apoio());
  if (tl + vl + 20 <= util) {
    texto(o, t, x, (kLinhaA - linha_de(tema::nome())) / 2, tl + 2, tema::nome(), c);
    texto(o, v, x + util - vl - 2, (kLinhaA - linha_de(tema::apoio())) / 2, vl + 2, tema::apoio(), tema::kTextoFraco, LV_TEXT_ALIGN_RIGHT);
    return;
  }
  auto n = caber(t, util, 20), k = caber(v, util, 18, tema::apoio());
  texto(o, t, x, 9, util, n.fonte, c);
  texto(o, v, x, 30, util, k.fonte, tema::kTextoFraco);
}
}  // namespace
lv_obj_t* lista(lv_obj_t* pai, int y, int a) {
  lv_obj_t* o = caixa(pai, 0, y, tema::kL, a > 0 ? a : tema::kA - y, -1, 0, "lista");
  lv_obj_set_scrollable(o, true);
  lv_obj_set_clickable(o, true);
  lv_obj_set_scroll_dir(o, LV_DIR_VER);
  lv_obj_set_scroll_snap_y(o, LV_SCROLL_SNAP_START);
  lv_obj_set_scrollbar_mode(o, LV_SCROLLBAR_MODE_OFF);
  if (lv_obj_get_style_pad_bottom(o, LV_PART_MAIN) != tema::kMargem) lv_obj_set_style_pad_bottom(o, tema::kMargem, 0);
  return o;
}
lv_obj_t* linha(lv_obj_t* l, const std::string& id, const std::string& t, const std::string& v, Cb cb, const char* ic, bool perigo) {
  bool toca = (bool)cb;
  lv_obj_t* o = fila(l, id.empty() ? "i/" + t : id, ic);
  int x = selo(o, ic);
  nome_valor(o, t, v, x, kLinhaL - x - (toca ? 38 : 16), perigo ? tema::kProblema : tema::kTexto);
  if (toca) { simbolo(o, tema::kSeta, kLinhaL - 20, kLinhaA / 2, tema::kInativo, tema::icone_menor()); alvo(o, id, std::move(cb)); }
  return o;
}
void linha_liga(lv_obj_t* l, const std::string& id, const std::string& t, bool on, Cb cb, const std::string& detalhe, const char* ic) {
  lv_obj_t* o = fila(l, id, ic);
  int x = selo(o, ic);
  nome_valor(o, t, detalhe, x, kLinhaL - x - 84);
  Visual p;
  p.pilula = true;
  p.aceso = on;
  carta(o, "pilula", kLinhaL - 66, (kLinhaA - 32) / 2, 52, 32, p);
  alvo(o, id, std::move(cb));
}
void linha_escolha(lv_obj_t* l, const std::string& id, const std::string& t, bool esta, Cb cb, const char* ic, const std::string& detalhe) {
  lv_obj_t* o = fila(l, id, ic);
  int x = selo(o, ic);
  nome_valor(o, t, detalhe, x, kLinhaL - x - 50);
  simbolo(o, esta ? tema::kCerto : "", kLinhaL - 26, kLinhaA / 2, tema::kAcao, tema::icone_menor());
  alvo(o, id, std::move(cb));
}
void linha_ajuste(lv_obj_t* l, const std::string& id, const std::string& t, const std::string& v, Cb menos, Cb mais) {
  lv_obj_t* o = fila(l, "a/" + id, false);
  texto(o, t, 16, (kLinhaA - linha_de(tema::nome())) / 2, 220, tema::nome());
  botao_icone(o, kLinhaL - 204, 0, 64, kLinhaA, id + "_menos", tema::kMenos, std::move(menos), 8, tema::kBolha);
  texto(o, v, kLinhaL - 140, (kLinhaA - linha_de(tema::nome())) / 2, 76, tema::nome(), tema::kTexto, LV_TEXT_ALIGN_CENTER);
  botao_icone(o, kLinhaL - 64, 0, 64, kLinhaA, id + "_mais", tema::kMais, std::move(mais), 8, tema::kBolha);
}
void paragrafo(lv_obj_t* l, const std::string& s, uint32_t c) {
  int& y = fluxo(l);
  int util = kLinhaL - 32, a = medir(s, tema::apoio(), util).y;
  if (y) y += 6;
  texto(l, s, tema::kMargem + 16, y + 6, util, tema::apoio(), c, LV_TEXT_ALIGN_LEFT, a);
  y += a + 14;
}
void vazio(lv_obj_t* p, int y, int a, const char* ic, const std::string& s, const char* id, const char* rotulo, Cb cb) {
  int h = medir(s, tema::corpo(), 380).y, b = id ? tema::kAlvo + 18 : 0, t = y + std::max(0, (a - h - 58 - b) / 2);
  simbolo(p, ic, tema::kL / 2, t + 22, tema::kInativo, tema::icone_grande());
  texto(p, s, (tema::kL - 380) / 2, t + 58, 380, tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER, h);
  if (id) botao(p, tema::kL / 2 - 120, t + 58 + h + 18, 240, tema::kAlvo, id, rotulo, std::move(cb), false, tema::kAcao, tema::kBranco);
}

// ------------------------------------------------------------------ ícones
uint32_t cor_do_icone(const char* ic) {
  static const struct { const char* i; uint32_t c; } t[] = {
      {tema::kLampada, tema::kLaranja}, {tema::kFita, tema::kLaranja}, {tema::kTomada, tema::kVerde}, {tema::kAr, tema::kCiano}, {tema::kTv, tema::kAzul}, {tema::kSino, tema::kVermelho}, {tema::kEnergia, tema::kVerde},
      {tema::kSofa, tema::kLaranja}, {tema::kTalheres, tema::kVerde}, {tema::kCafe, tema::kVerde}, {tema::kMesa, tema::kAzul}, {tema::kCama, tema::kAnil}, {tema::kBrinquedo, tema::kRoxo},
      {tema::kBanho, tema::kCiano}, {tema::kLavar, tema::kCiano}, {tema::kPlanta, tema::kVerde}, {tema::kArvore, tema::kVerde}, {tema::kPorta, tema::kRoxo}, {tema::kCasa, tema::kAzul},
      {tema::kWifi, tema::kAzul}, {tema::kSol, tema::kLaranja}, {tema::kGota, tema::kAzul}, {tema::kTermometro, tema::kCiano}, {tema::kBateria, tema::kVerde}, {tema::kMais, tema::kAcao},
      {tema::kAtualizar, tema::kAnil}, {tema::kGrade, tema::kAnil}, {tema::kXis, tema::kVermelho}, {tema::kAtencao, tema::kVermelho}, {tema::kCamera, tema::kVerde}, {tema::kOlho, tema::kAnil}};
  for (auto& k : t) if (!std::strcmp(k.i, ic)) return k.c == tema::kCiano ? 0x32ADE6 : k.c;  // branco sobre ciano claro não se lê
  return tema::kCinza;
}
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
      {"jantar", tema::kTalheres}, {"sala", tema::kSofa}, {"estar", tema::kSofa}, {"tv", tema::kTv}, {"cozinha", tema::kTalheres}, {"copa", tema::kCafe},
      {"crianca", tema::kBrinquedo}, {"bebe", tema::kBrinquedo}, {"filh", tema::kBrinquedo}, {"quarto", tema::kCama}, {"suite", tema::kCama}, {"escritorio", tema::kMesa},
      {"estudo", tema::kMesa}, {"trabalho", tema::kMesa}, {"banh", tema::kBanho}, {"lavabo", tema::kBanho}, {"garagem", tema::kCarro}, {"varanda", tema::kPlanta},
      {"sacada", tema::kPlanta}, {"quintal", tema::kArvore}, {"jardim", tema::kArvore}, {"servico", tema::kLavar}, {"lavanderia", tema::kLavar},
      {"entrada", tema::kPorta}, {"corredor", tema::kPorta}, {"hall", tema::kPorta}, {"outros", tema::kGrade}, {"aparelhos", tema::kGrade}};
  for (auto& k : t) if (s.find(k.parte) != std::string::npos) return k.icone;
  return tema::kCasa;
}
const char* icone_do_aparelho(const Aparelho& a) {
  std::string n = a.nome;
  for (auto& c : n) c = (char)std::tolower((unsigned char)c);
  if (a.icone == "lampada" && (n.find("fita") != std::string::npos || n.find("led") != std::string::npos)) return tema::kFita;
  if ((a.icone == "outro" || a.icone == "tomada") && (" " + n + " ").find(" tv ") != std::string::npos) return tema::kTv;
  return icone_de(a.icone);
}
const char* icone_ceu(TempoCeu c, bool dia) {
  switch (c) {
    case TempoCeu::Limpo: return dia ? tema::kSol : tema::kLua;
    case TempoCeu::Parcial: return dia ? tema::kSolNuvem : tema::kLuaNuvem;
    case TempoCeu::Neblina: return tema::kNevoa;
    case TempoCeu::Garoa:
    case TempoCeu::Chuva: return tema::kChuva;
    case TempoCeu::Neve: return tema::kFloco;
    case TempoCeu::Tempestade: return tema::kRaioCeu;
    default: return tema::kNuvem;
  }
}
uint32_t cor_ceu(TempoCeu c, bool dia) { return c == TempoCeu::Limpo || c == TempoCeu::Parcial ? dia ? tema::kAmarelo : tema::kSimbolo : c == TempoCeu::Chuva || c == TempoCeu::Garoa ? tema::kCiano : tema::kSimbolo; }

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
  // No máximo o dobro: acima disso só amplia o borrão.
  if (fl > img->largura * 2) { fl = img->largura * 2; fa = img->altura * 2; }
  lv_obj_t* j = caixa(p, x + (l - fl) / 2, y + (a - fa) / 2, fl, fa, tema::kFundo, 0, "foto/" + t.id);  // a janela por onde a foto se abre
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
uint32_t cor_do_tom(int pct) { return pct < 50 ? misturar(0xFFB340, 0xFFF1DC, pct * 256 / 50) : misturar(0xFFF1DC, 0xBBD9FF, (pct - 50) * 256 / 50); }

// ------------------------------------------------------------------ cartão de aparelho
std::string o_que_couber(const std::string& longo, const std::string& curto, int l, int a) {
  return cabe(longo, tema::apoio(), l, a >= 2 * linha_de(tema::apoio()) ? 2 : 1) ? longo : curto;
}
int altura_estado(const std::string& s, int l, int a) {
  int lh = linha_de(tema::apoio());
  return 2 * lh <= a && !cabe(s, tema::apoio(), l, 1) ? 2 * lh : lh;
}
void cartao_controle(lv_obj_t* pai, int x, int y, int l, int a, const Aparelho& ap, const Controle* c, const std::string& id) {
  auto* v = c && c->confirmado ? std::get_if<bool>(&*c->confirmado) : nullptr;
  Peca p;
  p.aceso = v && *v && ap.online;
  p.nome = ap.nome;
  p.estado = txt::estado(ap, c);
  p.curto = txt::estado(ap, c, true);  // "Ligada?" onde a frase não cabe
  p.erro = c && ap.online && ciclo(*c) == Ciclo::Falhou;
  p.ruim = p.erro || !ap.online;
  p.pendente = c && c->desejado.has_value();
  p.apagada = !ap.online;
  p.icone = !ap.online ? tema::kSemWifi : icone_do_aparelho(ap);
  p.tom = cor_do_icone(p.icone);
  int pct = p.aceso ? intensidade_pct(ap).value_or(-1) : -1;  // -1: não tem
  if (c && interruptores(ap).size() > 1) { p.estado = txt::nome_controle(*c) + " · " + p.estado; p.curto = txt::nome_controle(*c) + " · " + p.curto; }
  else if (pct >= 0 && p.estado == "Ligada") {
    if (a >= 140) p.valor = std::to_string(pct) + "%"; else p.estado = p.curto = std::to_string(pct) + "%";
  }
  if (!c && ap.online) {  // sensor: a temperatura é o que interessa
    auto ls = leituras(ap);
    auto* t = achar_leitura(ls, TipoLeitura::Temperatura);
    auto* um = achar_leitura(ls, TipoLeitura::Umidade);
    if (a >= 140 && t && !t->velha) { p.estado = um ? "Umidade " + um->texto : "Temperatura"; p.valor = t->texto; if (auto k = p.valor.find(" °C"); k != std::string::npos) p.valor = p.valor.substr(0, k) + "°"; }
  }
  // Só há o que ajustar se o aparelho declara mais do que ligar e desligar.
  size_t mexe = std::count_if(ap.controles.begin(), ap.controles.end(), [](auto& k) { return k.tipo != TipoControle::SoLeitura; });
  bool detalhe = c && l >= 150 && mexe > interruptores(ap).size();
  if (detalhe) p.livre = tema::kAlvoMenor - 4;
  lv_obj_t* o = peca(pai, id, x, y, l, a, p);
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
    int h = a >= 140 ? tema::kAlvo : a;
    lv_obj_t* q = carta(o, "detalhes", l - tema::kAlvoMenor, 0, tema::kAlvoMenor, h, b);
    simbolo(q, tema::kControles, tema::kAlvoMenor / 2 - 2, a >= 140 ? 34 : h / 2, tema::kCinza, tema::icone_menor(), tema::d().sobre_fraco);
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
  int l = 6 + (n - 1) * 14, x = (tema::kL - l) / 2;
  for (int i = 0; i < n; ++i) {
    caixa(p, x + i * 14, y, 6, 6, i == atual ? tema::kTexto : tema::kInativo, 3, "ponto" + std::to_string(i));
  }
}
}  // namespace ui
