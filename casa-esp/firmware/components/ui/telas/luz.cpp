// A lâmpada: um arco grande para a intensidade e, ao lado, o tom do branco ou a cor.
#include <algorithm>
#include <cstdlib>
#include "../ui_interno.h"
namespace ui {
using namespace casa;
namespace {
constexpr int kArco = 252, kCx = 8 + kArco / 2, kCy = 60 + kArco / 2;  // centro do arco
constexpr int kX = 280, kLc = tema::kL - kX - tema::kMargem;            // coluna da direita

int numero(const Controle& c, int falta) {
  auto& v = c.desejado ? c.desejado : c.confirmado;
  auto* n = v ? std::get_if<int64_t>(&*v) : nullptr;
  return n ? para_pct(c, *n) : falta;
}
std::string em_cor(int h, int s, int v) { return std::to_string(h) + "," + std::to_string(s) + "," + std::to_string(v); }
const char* nome_tom(int pct) { return pct < 34 ? "Quente" : pct < 67 ? "Neutro" : "Frio"; }
std::string falha(const Controle& c) { return c.fase == FaseComando::Falhou ? "Não deu certo" : c.fase == FaseComando::SemConfirmacao ? "Sem confirmação" : ""; }
// Mexer na luz apagada acende: é o que se espera de um dimmer.
void acender(const std::string& aid) {
  const Aparelho* a = achar_aparelho(est().aparelhos, aid);
  auto l = a ? luz(*a) : Luz{};
  if (!l.liga) return;
  auto& v = l.liga->desejado ? l.liga->desejado : l.liga->confirmado;
  auto* b = v ? std::get_if<bool>(&*v) : nullptr;
  if (b && !*b) definir(aid, l.liga->codigo, Valor(true));
}
bool mudar(const std::string& aid, const std::string& cod, Valor v) {
  const Aparelho* a = achar_aparelho(est().aparelhos, aid);
  if (!a || !a->online) { avisar(txt::erro(Erro::AparelhoSemSinal)); return false; }
  if (!definir(aid, cod, std::move(v))) return false;
  acender(aid);
  return true;
}
}  // namespace

bool tela_luz(lv_obj_t* p, const Aparelho& a) {
  auto u = ler_luz(a);
  const auto& d = tema::d();
  std::optional<Cor> cor_ok;
  if (u.l.cor) {
    cor_ok = u.l.cor->desejado ? ler_cor(*u.l.cor, *u.l.cor->desejado) : std::nullopt;
    if (!cor_ok && u.l.cor->desejado) if (auto* s = std::get_if<std::string>(&*u.l.cor->desejado)) cor_ok = cor_pedida(Valor(*s));
    if (!cor_ok) cor_ok = cor_atual(*u.l.cor);
  }
  if (!u.l.brilho && !cor_ok) return false;
  std::string aid = a.id;
  auto* certo = u.l.liga && u.l.liga->confirmado ? std::get_if<bool>(&*u.l.liga->confirmado) : nullptr;
  bool acesa = a.online && (!u.l.liga || (certo && *certo));
  bool na_cor = cor_ok && (u.cor() || !u.l.brilho), outro = !u.em.empty() && u.em != "white" && u.em != "colour";

  // --- alto: nome, liga/desliga e o que não coube aqui
  bool sobra = std::any_of(a.controles.begin(), a.controles.end(), [&](auto& c) {
    if (&c == u.l.liga || &c == u.l.brilho || &c == u.l.branco || &c == u.l.cor) return false;
    if (&c == u.modo) return std::any_of(c.opcoes.begin(), c.opcoes.end(), [](auto& o) { return o != "white" && o != "colour"; });
    return c.tipo != TipoControle::SoLeitura && c.tipo != TipoControle::Cor;
  });
  int pl = u.l.liga ? 152 : 0, ml = sobra ? 64 : 0;
  topo(p, a.nome, pl + ml);
  if (sobra) botao_icone(p, tema::kL - tema::kMargem - pl - (pl ? 8 : 0) - tema::kAlvo, 2, tema::kAlvo, tema::kAlvo, "mais", tema::kControles, [aid] { ir(T::Aparelho, aid, "mais"); });
  if (u.l.liga) {
    std::string cod = u.l.liga->codigo, id = "controle/" + cod;
    Visual v;
    v.raio = tema::kAlvo / 2;
    v.ix = tema::kAlvo / 2;
    v.iy = tema::kAlvo / 2;
    v.ir = 20;
    v.aceso = acesa;
    v.pendente = u.l.liga->desejado.has_value();
    v.erro = a.online && ciclo(*u.l.liga) == Ciclo::Falhou;
    lv_obj_t* o = carta(p, id, tema::kL - tema::kMargem - pl, 2, pl, tema::kAlvo, v);
    simbolo(o, a.online ? tema::kEnergia : tema::kSemWifi, 28, 28, a.online ? tema::kTexto : tema::kProblema, tema::icone_menor(), d.sobre);
    std::string s = txt::estado(a, u.l.liga);
    auto n = caber(s, pl - 62, tema::kAlvo - 6, tema::apoio());
    texto(o, s, 54, (tema::kAlvo - n.altura) / 2, pl - 62, n.fonte, a.online && !v.erro ? tema::kTexto : tema::kProblema, LV_TEXT_ALIGN_LEFT, n.altura, d.sobre);
    alvo(o, id, [aid, cod] {
      const Aparelho* k = achar_aparelho(est().aparelhos, aid);
      const Controle* q = k ? achar_controle(*k, cod) : nullptr;
      if (q) alternar(*k, *q);
    });
  }

  // --- arco: a intensidade do modo em uso
  const Controle& c = na_cor ? *u.l.cor : *u.l.brilho;
  std::string cod = c.codigo;
  bool sabe = na_cor || c.desejado || c.confirmado;
  int pct = na_cor ? std::max(cor_ok->v, 1) : std::max(1, numero(c, 1));
  uint32_t forte = acesa ? tema::kTexto : tema::kTextoFraco;
  // número e "%" formam um grupo centrado que se ajeita enquanto o arco anda
  lv_obj_t* num = texto(p, sabe ? std::to_string(pct) : "—", kCx - 84, kCy - 42, 140, tema::numero(), forte, LV_TEXT_ALIGN_CENTER);
  lv_obj_t* sinal = texto(p, sabe ? "%" : "", kCx + 40, kCy - 34, 28, tema::nome(), tema::kTextoFraco);
  auto escrever = [num, sinal](int v) {
    mudar_texto(num, std::to_string(v));
    lv_point_t t;
    lv_text_get_size(&t, lv_label_get_text(num), tema::numero(), 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    lv_obj_set_x(num, kCx - 12 - 70);
    lv_obj_set_x(sinal, kCx - 12 + t.x / 2 + 6);
  };
  std::string s = !a.online ? "Sem sinal" : c.desejado ? "Ajustando…" : !falha(c).empty() ? falha(c) : a.desatualizado ? "Pode ter mudado" : "";
  texto(p, s, kCx - 80, kCy + 30, 160, tema::apoio(), c.desejado ? tema::kTextoFraco : tema::kProblema, LV_TEXT_ALIGN_CENTER);
  texto(p, "Intensidade", kCx - 70, kCy + 84, 140, tema::apoio(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER);
  Regua r;
  r.desenho = Regua::Arco;
  r.minimo = 1;
  if (sabe) r.valor = pct;
  r.cor = cor_da_luz(a);
  r.apagado = !acesa;
  r.pendente = c.desejado.has_value();
  r.ao_mover = escrever;
  if (na_cor) r.ao_soltar = [aid, cod, k = *cor_ok](int v) { return mudar(aid, cod, Valor(em_cor(k.h, k.s, v))); };
  else r.ao_soltar = [aid, cod, k = c](int v) { return mudar(aid, cod, Valor(de_pct(k, v))); };  // um envio só, ao soltar
  lv_obj_t* arco = regua(p, "arco", 8, 60, kArco, kArco, r);
  alvo(arco, "faixa/" + cod, nullptr, true);
  if (tela_nova()) acender_do_zero(arco);

  // --- coluna da direita
  int y = tema::kTopo + 6;
  bool abas = u.modo && cor_ok && u.l.brilho;
  if (abas) {
    int l = (kLc - 6) / 2, i = 0;
    std::string m = u.modo->codigo;
    for (auto* op : {"white", "colour"}) {
      if (std::find(u.modo->opcoes.begin(), u.modo->opcoes.end(), op) == u.modo->opcoes.end()) continue;
      bool esta = u.em == op;
      std::string qual = op;
      botao(p, kX + i * (l + 6), y, l, tema::kAlvo, "opcao/" + m + "/" + op, txt::opcao(op), [aid, m, qual] { mudar(aid, m, Valor(qual)); }, false, esta ? d.penumbra : tema::kCartao, esta ? d.realce : tema::kTextoFraco);
      ++i;
    }
    y += tema::kAlvo + 10;
  }
  if (outro && abas) {
    texto(p, "A lâmpada está no modo " + txt::opcao(u.em) + ". Escolha Branco ou Cor para ajustar aqui.", kX, y + 10, kLc, tema::apoio(), tema::kTextoFraco, LV_TEXT_ALIGN_LEFT, 110);
    return true;
  }
  int fim = tema::kA - tema::kMargem;
  if (na_cor) {
    std::string cc = u.l.cor->codigo;
    Cor k = *cor_ok;
    if (!abas) { texto(p, "Cor", kX, y, kLc, tema::corpo()); y += 34; }
    Regua m;
    m.desenho = Regua::Matiz;
    m.maximo = 360;
    m.valor = k.h;
    m.pendente = u.l.cor->desejado.has_value();
    m.ao_soltar = [aid, cc, k](int h) { return mudar(aid, cc, Valor(em_cor(h % 360, k.s < 30 ? 100 : k.s, std::max(k.v, 1)))); };
    alvo(regua(p, "matiz", kX, y, kLc, tema::kAlvo, m), "matiz/" + cc, nullptr);
    y += tema::kAlvo + 8;
    static const int hs[] = {0, 30, 55, 120, 210, 280};
    int l = (kLc - 12) / 3, h = std::min((fim - y - 6) / 2, 62), i = 0;
    for (int q : hs) {
      lv_color_t t = lv_color_hsv_to_rgb((uint16_t)q, 85, 95);
      bool esta = std::abs(k.h - q) <= 2 && k.s > 60;
      std::string id = "cor/" + cc + "/" + std::to_string(q);
      Visual v;
      v.raio = tema::kRaioMenor + 2;
      v.fundo = (int32_t)((uint32_t)t.red << 16 | (uint32_t)t.green << 8 | t.blue);
      lv_obj_t* o = carta(p, id, kX + (i % 3) * (l + 6), y + (i / 3) * (h + 6), l, h, v);
      simbolo(o, esta ? tema::kCerto : "", l / 2, h / 2, 0x101418);
      alvo(o, id, [aid, cc, q, b = std::max(k.v, 1)] { mudar(aid, cc, Valor(em_cor(q, 100, b))); });
      ++i;
    }
    return true;
  }
  if (u.l.branco) {
    auto& b = *u.l.branco;
    int t = numero(b, 50);
    if (!abas) y += 14;
    texto(p, "Tom", kX, y, 60, tema::apoio(), tema::kTextoFraco);
    lv_obj_t* qual = texto(p, nome_tom(t), kX + 118, y, kLc - 118, tema::apoio(), tema::kTexto, LV_TEXT_ALIGN_RIGHT);
    Regua m;
    m.desenho = Regua::Tom;
    if (b.desejado || b.confirmado) m.valor = t;
    m.pendente = b.desejado.has_value();
    m.ao_mover = [qual](int v) { mudar_texto(qual, nome_tom(v)); };
    m.ao_soltar = [aid, k = b](int v) { return mudar(aid, k.codigo, Valor(de_pct(k, v))); };
    alvo(regua(p, "tom", kX, y + 24, kLc, tema::kAlvo, m), "faixa/" + b.codigo, nullptr);
    y += 24 + tema::kAlvo + 14;
  }
  // atalhos: três alturas de luz, sem precisar mirar no arco
  static const struct { int v; const char* n; } fs[] = {{10, "10%"}, {50, "50%"}, {100, "100%"}};
  bool deitado = u.l.branco;
  int i = 0, l = deitado ? (kLc - 12) / 3 : kLc, h = deitado ? std::min(fim - y, 64) : 72;
  if (!deitado) y += (fim - y - 3 * h - 16) / 2;
  if (deitado) y = std::min(y + 6, fim - h);
  for (auto& f : fs) {
    int v = f.v;
    bool esta = acesa && !c.desejado && pct == v;
    botao(p, deitado ? kX + i * (l + 6) : kX, deitado ? y : y + i * (h + 8), l, h, "nivel/" + std::to_string(v), f.n, [aid, cod, k = c, v] { mudar(aid, cod, Valor(de_pct(k, v))); }, false,
          esta ? d.penumbra : tema::kCartao, esta ? d.realce : tema::kTexto);
    ++i;
  }
  return true;
}
}  // namespace ui
