// Deck em grade. A posição e o tamanho dos blocos vêm da configuração
// (EstadoUi::decks); aqui cada um vira uma peça.
#include <algorithm>
#include "../ui_interno.h"
namespace ui {
using namespace casa;
namespace {
std::string lugar(const Bloco& b) { return std::to_string(b.coluna) + "-" + std::to_string(b.linha); }
const char* dia_curto(int d) {
  static const char* const n[] = {"Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb"};
  return n[d % 7];
}
void clima(lv_obj_t* p, const std::string& id, int x, int y, int l, int a) {
  auto& c = est().clima;
  std::string g = std::to_string(c.graus) + "°";
  if (l < 200 || a < 150) {
    Peca k;
    k.icone = icone_ceu(c.ceu, c.dia); k.tom = tema::kAzul; k.colorida = true; k.nome = g; k.estado = txt::ceu(c.ceu, c.dia);
    peca(p, id, x, y, l, a, k);
    return;
  }
  Visual v;
  v.fundo = tema::kCeuAlto;
  v.fundo2 = tema::kCeuBaixo;
  lv_obj_t* o = carta(p, id, x, y, l, a, v);
  int dias = std::min<int>((int)c.dias.size(), 3), t = dias ? 0 : (a - 150) / 2;
  texto(o, c.cidade, 14, 10 + t, l - 28, tema::apoio(), tema::kCeuFraco);
  texto(o, g, 14, 32 + t, l - 80, tema::numero());
  simbolo(o, icone_ceu(c.ceu, c.dia), l - 40, 60 + t, cor_ceu(c.ceu, c.dia), tema::icone_grande());
  if (!dias) { texto(o, txt::ceu(c.ceu, c.dia), 14, 100 + t, l - 28, tema::nome()); return; }
  int de = 99, ate = -99, passo = (a - 106) / 3, y0 = 98;
  for (int i = 0; i < dias; ++i) { de = std::min(de, c.dias[i].minima); ate = std::max(ate, c.dias[i].maxima); }
  for (int i = 0; i < dias; ++i) {
    auto& d = c.dias[i];
    int yi = y0 + i * passo, m = yi + 9, x0 = 86, u = l - x0 - 50, f = std::max(1, ate - de);
    texto(o, dia_curto(d.semana), 14, yi, 32, tema::apoio());
    texto(o, std::to_string(d.minima) + "°", 46, yi, 34, tema::apoio(), tema::kCeuFraco, LV_TEXT_ALIGN_RIGHT);
    caixa(o, x0, m - 3, u, 6, 0x163363, 3, "trilho" + std::to_string(i));
    Visual b;
    b.fundo = tema::kCiano;
    b.fundo2 = tema::kAmarelo;
    b.lado = true;
    b.raio = 3;
    int bx = u * (d.minima - de) / f, bl = std::max(6, u * (d.maxima - d.minima) / f);
    carta(o, "barra" + std::to_string(i), x0 + std::min(bx, u - bl), m - 3, bl, 6, b);
    texto(o, std::to_string(d.maxima) + "°", l - 44, yi, 34, tema::apoio());
  }
}
void relogio(lv_obj_t* p, const std::string& id, int x, int y, int l, int a) {
  auto& e = est();
  std::string h = txt::hora(e.hora_ms, e.painel_cfg.fuso_min), dt = txt::data(e.hora_ms, e.painel_cfg.fuso_min);
  if (l < 200 || a < 110) {
    Peca k;
    k.icone = tema::kHistorico; k.tom = tema::kLaranja; k.colorida = true; k.nome = h; k.estado = dt;
    peca(p, id, x, y, l, a, k);
    return;
  }
  lv_obj_t* o = carta(p, id, x, y, l, a, Visual{});
  int t = (a - 96) / 2;
  texto(o, h, 10, t, l - 20, tema::numero(), tema::kTexto, LV_TEXT_ALIGN_CENTER);
  texto(o, dt, 10, t + 74, l - 20, tema::nome(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER);
}
void bloco(lv_obj_t* p, const Deck& d, const Bloco& b, int x, int y, int l, int a) {
  auto& e = est();
  std::string id = "bloco/" + lugar(b);
  Peca k;
  k.colorida = true;
  switch (b.tipo) {
    case TipoBloco::Relogio: return relogio(p, id, x, y, l, a);
    case TipoBloco::Clima: return clima(p, id, x, y, l, a);
    case TipoBloco::Conexao: {
      bool bem = e.conexao.estado == EstadoConexao::Pronto || e.conexao.estado == EstadoConexao::ConectandoWifi || e.conexao.estado == EstadoConexao::Validando || e.conexao.estado == EstadoConexao::AcertandoHora;
      bool some = e.conexao.estado == EstadoConexao::SemWifi || e.conexao.estado == EstadoConexao::SemInternet;
      k.icone = some ? tema::kSemWifi : tema::kWifi; k.tom = bem ? tema::kAzul : tema::kVermelho; k.nome = "Conexão"; k.estado = txt::conexao(e);
      return alvo(peca(p, id, x, y, l, a, k), id, [] { ir(T::Diagnostico); });
    }
    case TipoBloco::UltimaVisita: {
      bool ha = !e.historico.empty();
      auto* t = ha ? &e.historico[0] : nullptr;
      k.icone = tema::kSino; k.tom = tema::kVermelho; k.colorida = visitas_perdidas() > 0; k.nome = "Última visita";
      k.estado = !ha ? "Nenhum toque" : t->quando_ms ? txt::dia_hora(t->quando_ms, e.hora_ms, e.painel_cfg.fuso_min) : txt::ha(t->ha_s);
      return alvo(peca(p, id, x, y, l, a, k), id, [] { aba(T::Toques); }, true);
    }
    case TipoBloco::ApagarTudo: {
      k.estado = "Casa toda";
      std::optional<std::string> c;
      if (!b.comodo_id.empty()) {
        c = b.comodo_id;
        k.estado = "Cômodo removido";
        for (auto& q : e.comodos) if (q.id == b.comodo_id) k.estado = q.nome;
      }
      k.icone = tema::kEnergia; k.tom = tema::kVermelho; k.colorida = !apagaveis(e.aparelhos, c).empty(); k.nome = "Apagar tudo";
      return alvo(peca(p, id, x, y, l, a, k), id, [c] { confirmar_apagar(c); }, true);
    }
    case TipoBloco::Aparelho: {
      const Aparelho* ap = achar_aparelho(e.aparelhos, b.aparelho_id);
      if (ap) return cartao_controle(p, x, y, l, a, *ap, achar_controle(*ap, b.codigo.empty() ? ap->principal : b.codigo), id);
      std::string did = d.id, onde = lugar(b);
      bool livre = b.aparelho_id.empty();
      k.icone = livre ? tema::kMais : tema::kAtencao; k.tom = livre ? tema::kAcao : tema::kVermelho;
      k.nome = livre ? "Escolher aparelho" : "Não achei"; k.estado = livre ? "Fica sempre à mão" : "Escolha outro"; k.curto = livre ? "" : k.estado;
      return alvo(peca(p, id, x, y, l, a, k), id, [did, onde] { ir(T::EscolherBloco, did, onde); }, true);
    }
  }
}
}  // namespace

void pagina_deck(lv_obj_t* p, const Deck& d) {
  auto bs = blocos_visiveis(d, est().clima);
  int y = tema::kTopo, usado = faixa_aviso(p, y);
  if (usado) y += usado + tema::kEspaco;
  int a = tema::kFimMiolo - y;
  if (bs.empty()) return vazio(p, y, a, tema::kGrade, "Esta página está vazia.");
  constexpr int e = tema::kEspaco, kUtil = tema::kL - 2 * tema::kMargem;
  int linhas = 0;
  for (auto& b : bs) linhas = std::max(linhas, b.linha + b.altura);
  // Mais linhas do que cabem: rola na vertical.
  int passo = std::max((a + e) / linhas, tema::kAlvo + e);
  lv_obj_t* g = caixa(p, 0, y, tema::kL, a, -1, 0, "grade");
  lv_obj_set_scrollable(g, passo * linhas - e > a);
  lv_obj_set_scroll_dir(g, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(g, LV_SCROLLBAR_MODE_OFF);
  for (auto& b : bs) {
    int x = b.coluna * (kUtil + e) / d.colunas, fim = (b.coluna + b.largura) * (kUtil + e) / d.colunas - e;
    bloco(g, d, b, tema::kMargem + x, b.linha * passo, fim - x, b.altura * passo - e);
  }
}
}  // namespace ui
