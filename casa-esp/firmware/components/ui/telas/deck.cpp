// Deck em grade. A posição dos blocos vem da configuração (EstadoUi::decks);
// aqui se decide quanto cada linha merece: informação é baixa, ação é alta e
// lugar vazio ocupa o mínimo.
#include <algorithm>
#include "../ui_interno.h"
namespace ui {
using namespace casa;
namespace {
bool informa(const Bloco& b) { return b.tipo == TipoBloco::Relogio || b.tipo == TipoBloco::Clima || b.tipo == TipoBloco::Conexao; }
bool livre(const Bloco& b) { return b.tipo == TipoBloco::Aparelho && b.aparelho_id.empty(); }
std::string lugar(const Bloco& b) { return std::to_string(b.coluna) + "-" + std::to_string(b.linha); }

lv_obj_t* acao(lv_obj_t* p, const std::string& id, int x, int y, int l, int a, const char* ic, const std::string& um, const std::string& dois) {
  Visual v;
  bool mini = l < 170;
  v.ir = mini ? 0 : std::min(tema::kCirculo, a / 2 - 8);
  v.ix = mini ? 24 : 10 + v.ir;
  v.iy = mini ? 21 : a / 2;
  lv_obj_t* o = carta(p, id, x, y, l, a, v);
  simbolo(o, ic, v.ix, v.iy, tema::kTexto);
  int lh = (int)lv_font_get_line_height(tema::apoio());
  if (mini) {
    texto(o, um, 10, a - 2 * lh - 2, l - 16, tema::apoio());
    texto(o, dois, 10, a - lh - 3, l - 16, tema::apoio(), tema::kTextoFraco);
  } else {
    int tx = v.ix + v.ir + 12, util = l - tx - 8;
    auto n = caber(um, util, a - lh - 6, tema::corpo());
    int t = (a - n.altura - lh) / 2;
    texto(o, um, tx, t, util, n.fonte, tema::kTexto, LV_TEXT_ALIGN_LEFT, n.altura);
    texto(o, dois, tx, t + n.altura, util, tema::apoio(), tema::kTextoFraco);
  }
  return o;
}
void bloco(lv_obj_t* p, const Deck& d, const Bloco& b, int x, int y, int l, int a) {
  auto& e = est();
  std::string id = "bloco/" + lugar(b);
  int m = a / 2;
  switch (b.tipo) {
    case TipoBloco::Relogio: {
      lv_obj_t* o = caixa(p, x, y, l, a, -1, 0, id);
      auto* f = l >= 110 ? tema::grande() : tema::nome();
      int h = (int)lv_font_get_line_height(f);
      texto(o, txt::hora(e.hora_ms, e.painel_cfg.fuso_min), 6, m - h / 2, std::min(l - 6, 116), f);
      std::string dt = txt::data(e.hora_ms, e.painel_cfg.fuso_min);
      if (l >= 236 && !dt.empty()) texto(o, dt, 128, m - 11, l - 130, tema::corpo(), tema::kTextoFraco);
      return;
    }
    case TipoBloco::Clima: {
      lv_obj_t* o = caixa(p, x, y, l, a, -1, 0, id);
      simbolo(o, icone_ceu(e.clima.ceu, e.clima.dia), 16, m, tema::kTextoFraco);
      texto(o, std::to_string(e.clima.graus) + "°", 38, m - 26, l - 38, tema::nome());
      texto(o, txt::ceu(e.clima.ceu, e.clima.dia), 38, m + 2, l - 38, tema::apoio(), tema::kTextoFraco);
      return;
    }
    case TipoBloco::Conexao: {
      Visual v;
      v.fundo = -1;
      v.raio = tema::kRaioMenor;
      lv_obj_t* o = carta(p, id, x, y, l, a, v);
      bool bem = e.conexao.estado == EstadoConexao::Pronto, some = e.conexao.estado == EstadoConexao::SemWifi || e.conexao.estado == EstadoConexao::SemInternet;
      bool espera = e.conexao.conectando_avisos || e.conexao.estado == EstadoConexao::ConectandoWifi || e.conexao.estado == EstadoConexao::Validando || e.conexao.estado == EstadoConexao::AcertandoHora;
      if (l >= 150) {
        simbolo(o, some ? tema::kSemWifi : tema::kWifi, 18, m, bem || espera ? tema::kTextoFraco : tema::kProblema, tema::icone_menor());
        std::string s = txt::conexao(e);
        auto n = caber(s, l - 40, a, tema::apoio());
        texto(o, s, 38, m - n.altura / 2, l - 40, n.fonte, tema::kTextoFraco, LV_TEXT_ALIGN_LEFT, n.altura);
      } else {
        simbolo(o, some ? tema::kSemWifi : tema::kWifi, l / 2, m - 13, bem || espera ? tema::kTextoFraco : tema::kProblema, tema::icone_menor());
        texto(o, espera ? "Aguarde…" : txt::conexao(e), 0, m + 3, l, tema::apoio(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER);
      }
      return alvo(o, id, [] { ir(T::Diagnostico); });
    }
    case TipoBloco::UltimaVisita: {
      bool ha = !e.historico.empty();
      auto* t = ha ? &e.historico[0] : nullptr;
      std::string q = !ha ? "Nenhum toque" : t->quando_ms ? txt::dia_hora(t->quando_ms, e.hora_ms, e.painel_cfg.fuso_min) : txt::ha(t->ha_s);
      return alvo(acao(p, id, x, y, l, a, tema::kSino, "Última visita", q), id, [] { ir(T::Toques); }, true);
    }
    case TipoBloco::ApagarTudo: {
      std::string onde = "Casa toda";
      std::optional<std::string> c;
      if (!b.comodo_id.empty()) {
        c = b.comodo_id;
        onde = "Cômodo removido";
        for (auto& k : e.comodos) if (k.id == b.comodo_id) onde = k.nome;
      }
      return alvo(acao(p, id, x, y, l, a, tema::kEnergia, "Desligar tudo", onde), id, [c] { confirmar_apagar(c); }, true);
    }
    case TipoBloco::Aparelho: {
      const Aparelho* k = achar_aparelho(e.aparelhos, b.aparelho_id);
      if (k) return cartao_controle(p, x, y, l, a, *k, achar_controle(*k, b.codigo.empty() ? k->principal : b.codigo), id);
      std::string did = d.id, onde = lugar(b);
      Visual v;
      v.fundo = tema::kFundo;
      v.borda = tema::kBorda;
      lv_obj_t* o = carta(p, id, x, y, l, a, v);
      if (l >= 200) {
        const char* s = livre(b) ? "Escolher aparelhos" : "Aparelho não encontrado";
        lv_point_t t;
        lv_text_get_size(&t, s, tema::corpo(), 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
        int x0 = std::max<int>(8, (l - t.x - 34) / 2);
        simbolo(o, livre(b) ? tema::kMais : tema::kAtencao, x0 + 12, m, tema::kTextoFraco, tema::icone_menor());
        texto(o, s, x0 + 34, m - 13, std::min<int>(t.x + 2, l - x0 - 40), tema::corpo(), tema::kTextoFraco);
      } else {
        simbolo(o, livre(b) ? tema::kMais : tema::kAtencao, l / 2, m - (livre(b) ? 0 : 12), tema::kTextoFraco);
        if (!livre(b)) texto(o, "Não achei", 2, m + 6, l - 4, tema::apoio(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER);
      }
      return alvo(o, id, [did, onde] { ir(T::EscolherBloco, did, onde); }, a >= tema::kAlvoPrincipal && l >= tema::kAlvoPrincipal);
    }
  }
}
}  // namespace

void pagina_deck(lv_obj_t* p, const Deck& d, int a) {
  auto bs = blocos_visiveis(d, est().clima);
  std::vector<int> na(d.linhas, 0), alt(d.linhas, 0), pos(d.linhas, 0);
  std::vector<bool> simples(d.linhas, true), info(d.linhas, true), vaga(d.linhas, true);
  for (auto& b : bs)
    for (int k = b.linha; k < b.linha + b.altura; ++k) {
      ++na[k];
      if (b.altura > 1) simples[k] = false;
      if (!informa(b)) info[k] = false;
      if (!livre(b)) vaga[k] = false;
    }
  int y = 4, e = tema::kEspaco, usado = faixa_aviso(p, y), n = 0, baixas = 0, linhas = 0;
  if (bs.empty()) return vazio(p, y, a - y, tema::kGrade, "Esta página está vazia.");
  if (usado) y += usado + 4;
  for (int k = 0; k < d.linhas; ++k) if (na[k]) { ++linhas; if (info[k] || vaga[k]) ++baixas; else ++n; }
  int resto = a - y - 2 - (linhas - 1) * e, baixa = tema::kAlvo;
  int alta = n ? (resto - baixas * baixa) / n : 0;
  if (!n) baixa = std::min(resto / std::max(linhas, 1), 90);
  bool cabe = !n || alta >= tema::kAlvoPrincipal;
  alta = std::max(alta, tema::kAlvoPrincipal);
  // Decks com mais linhas do que cabem rolam na vertical.
  lv_obj_t* g = caixa(p, 0, y, tema::kL, a - y, -1, 0, "grade");
  lv_obj_set_scrollable(g, !cabe);
  lv_obj_set_scroll_dir(g, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(g, LV_SCROLLBAR_MODE_OFF);
  int t = 0;
  for (int k = 0; k < d.linhas; ++k) { pos[k] = t; alt[k] = !na[k] ? 0 : info[k] || vaga[k] ? baixa : alta; if (na[k]) t += alt[k] + e; }
  const int x0 = tema::kMargem, util = tema::kL - 2 * tema::kMargem, passo = (util + e) / d.colunas;
  for (int k = 0; k < d.linhas; ++k) {
    std::vector<const Bloco*> v;
    for (auto& b : bs) if (b.linha == k) v.push_back(&b);
    if (v.empty()) continue;
    const Bloco* vazio1 = nullptr;
    int cols = 0;
    if (simples[k]) for (auto* b : v) { if (livre(*b)) { if (!vazio1) vazio1 = b; } else cols += b->largura; }
    if (vazio1 && !cols) { bloco(g, d, *vazio1, x0, pos[k], util, alt[k]); continue; }
    if (vazio1) {  // os preenchidos dividem a linha; os livres viram um "+" só
      int l = util - tema::kAlvoPrincipal - e, x = x0, c = 0;
      for (auto* b : v) {
        if (livre(*b)) continue;
        c += b->largura;
        int fim = x0 + (l + e) * c / cols - e;
        bloco(g, d, *b, x, pos[k], fim - x, alt[k]);
        x = fim + e;
      }
      bloco(g, d, *vazio1, x0 + l + e, pos[k], tema::kAlvoPrincipal, alt[k]);
      continue;
    }
    const Bloco* rel = nullptr;
    if (info[k] && simples[k]) for (auto* b : v) if (b->tipo == TipoBloco::Relogio) rel = b;
    if (rel) {  // cada informação com a largura de que precisa; o relógio fica com o resto
      auto larg = [](const Bloco& b) { return b.tipo == TipoBloco::Clima ? 144 : 120; };
      int sobra = util, x = x0;
      for (auto* b : v) if (b != rel) sobra -= larg(*b) + e;
      for (auto* b : v) { int l = b == rel ? sobra : larg(*b); bloco(g, d, *b, x, pos[k], l, alt[k]); x += l + e; }
      continue;
    }
    for (auto* b : v) {
      int h = 0;
      for (int q = k; q < k + b->altura; ++q) h += alt[q] + (q > k && alt[q] ? e : 0);
      bloco(g, d, *b, x0 + b->coluna * passo, pos[k], b->largura * passo - e, h);
    }
  }
}
}  // namespace ui
