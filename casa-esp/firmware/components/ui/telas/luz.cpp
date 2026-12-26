// A lâmpada: colunas de brilho e de tom do branco e, ao lado, as cores.
#include <algorithm>
#include <cstdlib>
#include "../dedo.h"
#include "../ui_interno.h"
namespace ui {
using namespace casa;
namespace {
constexpr int kY = 58, kAlto = 222, kLargo = 84;

int numero(const Controle& c, int falta) {
  auto& v = c.desejado ? c.desejado : c.confirmado;
  auto* n = v ? std::get_if<int64_t>(&*v) : nullptr;
  return n ? para_pct(c, *n) : falta;
}
const char* nome_tom(int pct) { return pct < 34 ? "Quente" : pct < 67 ? "Neutro" : "Frio"; }
std::string andamento(const Aparelho& a, const Controle& c) {
  return !a.online ? "Sem sinal" : c.desejado ? "Ajustando…" : c.fase == FaseComando::Falhou ? "Não deu certo" : c.fase == FaseComando::SemConfirmacao ? "Sem confirmação" : a.desatualizado ? "Pode ter mudado" : "";
}
}  // namespace

bool tela_luz(lv_obj_t* p, const Aparelho& a) {
  auto u = ler_luz(a);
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
  int pl = u.l.liga ? 72 : 0, ml = sobra ? 52 : 0;
  topo(p, a.nome, pl + ml + 6);
  if (sobra) botao_icone(p, tema::kL - 6 - pl - ml, 0, ml, tema::kTopo, "mais", tema::kControles, [aid] { ir(T::Aparelho, aid, "mais"); }, 6, tema::kCartao);
  if (u.l.liga) {
    std::string cod = u.l.liga->codigo, id = "controle/" + cod;
    auto* quer = u.l.liga->desejado ? std::get_if<bool>(&*u.l.liga->desejado) : nullptr;
    lv_obj_t* o = caixa(p, tema::kL - 6 - pl, 0, pl, tema::kTopo, -1, 0, id);
    Visual v;
    v.pilula = true;
    v.aceso = quer ? *quer : acesa;
    carta(o, "pilula", 6, 12, 56, 34, v);
    alvo(o, id, [aid, cod] {
      const Aparelho* k = achar_aparelho(est().aparelhos, aid);
      const Controle* q = k ? achar_controle(*k, cod) : nullptr;
      if (q) alternar(*k, *q);
    });
  }

  // --- onde cada coisa fica
  bool tom = u.l.branco && !(na_cor && !u.l.brilho);
  int largo = tom || cor_ok ? kLargo : 110, x = cor_ok ? (tom ? 36 : 70) : tom ? 66 : 110;
  int passo = largo + 24, fim = x + largo + (tom ? passo : 0);
  auto coluna = [&](const std::string& id, const std::string& chave, int x, Regua r, const char* ic, uint32_t c_ic, const std::string& fixo, std::function<std::string(int)> diz) {
    lv_obj_t* leg = texto(p, fixo, x + largo / 2 - 70, kY + kAlto + 9, 140, tema::apoio(), fixo.empty() || fixo == "Ajustando…" ? tema::kTextoFraco : tema::kProblema, LV_TEXT_ALIGN_CENTER);
    if (fixo.empty() && !r.valor) mudar_texto(leg, "—");
    if (fixo.empty()) r.ao_mover = [leg, diz](int v) { mudar_texto(leg, diz(v)); };
    else r.ao_mover = [leg, diz](int v) { if (dedo::na_tela()) mudar_texto(leg, diz(v)); };
    r.apagado = !acesa;
    lv_obj_t* o = regua(p, chave, x, kY, largo, kAlto, r);
    simbolo(o, ic, largo / 2, kAlto - 32, c_ic, tema::icone());
    alvo(o, id, nullptr, true);
    if (tela_nova()) acender_do_zero(o);
  };

  // --- brilho do modo em uso
  {
    const Controle& c = na_cor ? *u.l.cor : *u.l.brilho;
    std::string cod = c.codigo;
    Regua r;
    r.minimo = 1;
    if (na_cor || c.desejado || c.confirmado) r.valor = na_cor ? std::max(cor_ok->v, 1) : std::max(1, numero(c, 1));
    r.cor = r.cor2 = tema::kBranco;
    if (na_cor) {
      lv_color_t k = lv_color_hsv_to_rgb((uint16_t)cor_ok->h, (uint8_t)cor_ok->s, 100);
      r.cor = (uint32_t)k.red << 16 | (uint32_t)k.green << 8 | k.blue;
      r.cor2 = misturar(r.cor, tema::kBranco, 60);
    }
    r.pendente = c.desejado.has_value();
    if (na_cor) r.ao_soltar = [aid, cod, k = *cor_ok](int v) { return mudar(aid, cod, Valor(std::to_string(k.h) + "," + std::to_string(k.s) + "," + std::to_string(v))); };
    else r.ao_soltar = [aid, cod, k = c](int v) { return mudar(aid, cod, Valor(de_pct(k, v))); };  // um envio só, ao soltar
    coluna("faixa/" + cod, "brilho", x, r, tema::kLuzes, na_cor || !acesa ? 0x3A3A3C : tema::kLaranja, andamento(a, c), [](int v) { return std::to_string(v) + "%"; });
  }
  // --- tom do branco: coluna cheia = quente. No modo cor, mexer aqui volta ao branco.
  if (tom) {
    auto& b = *u.l.branco;
    std::string cod = b.codigo;
    int t = numero(b, 50);
    bool vale = !na_cor && !outro;
    Regua r;
    if (b.desejado || b.confirmado) r.valor = 100 - t;
    r.cor = vale ? misturar(cor_do_tom(t), tema::kLaranja, t < 50 ? 120 : 0) : tema::kInativo;
    r.cor2 = vale ? misturar(cor_do_tom(t), tema::kBranco, 110) : tema::kInativo;
    r.pendente = b.desejado.has_value();
    r.ao_soltar = [aid, k = b](int v) { return mudar(aid, k.codigo, Valor(de_pct(k, 100 - v))); };
    std::string s = a.online && !a.desatualizado ? andamento(a, b) : "";
    coluna("faixa/" + cod, "tom", x + passo, r, tema::kTermometro, 0x5C3A00, s, [](int v) { return std::string(nome_tom(100 - v)); });
  }
  // --- à direita: cores ou alturas prontas
  if (cor_ok) {
    int x0 = fim + (tema::kL - fim - 186) / 2;
    bolinhas(p, x0, outro ? 62 : 76, 58, 3, a, *u.l.cor, *cor_ok, na_cor);
    std::string s = andamento(a, *u.l.cor);
    if (outro) s = "Modo " + txt::opcao(u.em) + ". Uma cor ou o tom muda para a luz normal.";
    else if (na_cor || !a.online || a.desatualizado) s.clear();
    if (!s.empty()) texto(p, s, x0 - 14, 258, 214, tema::apoio(), s == "Ajustando…" || outro ? tema::kTextoFraco : tema::kProblema, LV_TEXT_ALIGN_CENTER, 54);
    return true;
  }
  auto& c = *u.l.brilho;
  std::string cod = c.codigo;
  int i = 0, bx = fim + 50, bl = tema::kL - bx - 40, pct = numero(c, -1);
  for (int v : {100, 50, 10}) {
    bool esta = acesa && !c.desejado && pct == v;
    botao(p, bx, kY + i * 79, bl, 64, "nivel/" + std::to_string(v), std::to_string(v) + "%", [aid, cod, k = c, v] { mudar(aid, cod, Valor(de_pct(k, v))); }, true, esta ? tema::kInativo : tema::kCartao);
    ++i;
  }
  return true;
}
}  // namespace ui
