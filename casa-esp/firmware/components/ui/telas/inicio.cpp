// E2: a casa por cômodos (primeiro deck) e a barra de baixo, comum a todos os decks.
#include <algorithm>
#include "../ui_interno.h"
namespace ui {
using namespace casa;

std::vector<const Aparelho*> do_comodo(const std::string& id) {
  std::vector<const Aparelho*> v;
  for (auto& a : est().aparelhos) {
    if (a.oculto || a.id == est().campainha.aparelho_id) continue;
    if (a.comodo_id == id) v.push_back(&a);
  }
  return v;
}
int faixa_aviso(lv_obj_t* p, int y) {
  std::string s = txt::aviso_fixo(est());
  bool fixo = !s.empty();
  if (!fixo && !est().avisos.empty()) s = txt::aviso(est(), est().avisos[0]);
  if (s.empty()) return 0;
  lv_obj_t* f = caixa(p, 0, y, tema::kL, tema::kAviso, tema::kCartaoAlto, 0);
  lv_obj_align(simbolo(f, tema::kAtencao, 0, 0, tema::kProblema), LV_ALIGN_LEFT_MID, 10, 0);
  lv_obj_t* t = lv_label_create(f);
  lv_label_set_text(t, s.c_str());
  lv_obj_set_style_text_font(t, tema::apoio(), 0);
  lv_obj_set_style_text_color(t, cor(tema::kTexto), 0);
  lv_obj_set_width(t, tema::kL - 60);
  lv_obj_align(t, LV_ALIGN_LEFT_MID, 50, 0);
  return tema::kAviso;
}
void barra(lv_obj_t* p) {
  auto& ds = est().decks;
  int prox = ds.empty() ? 0 : (deck() + 1) % (int)ds.size();
  struct { const char* id; std::string r; int l; Cb cb; } bs[] = {
      {"campainha", "Campainha", 118, [] { ir(T::Toques); }},
      {"apagar_tudo", "Apagar tudo", 128, [] { confirmar_apagar(std::nullopt); }},
      {"ajustes", "Ajustes", 98, [] { ir(T::Ajustes); }},
      {"deck", ds.empty() ? "" : ds[prox].nome, 100, [prox] { trocar_deck(prox); }}};
  int x = 6;
  for (auto& b : bs) {
    botao(p, x, tema::kA - tema::kBarra + 4, b.l, tema::kAlvoPrincipal, b.id, b.r, b.cb, true, tema::kCartao);
    x += b.l + tema::kEspaco;
  }
}
void confirmar_apagar(const std::optional<std::string>& c) {
  int n = (int)apagaveis(est().aparelhos, c).size();
  if (!n) return avisar("Tudo já está desligado.");
  perguntar({"Desligar " + txt::aparelhos(n) + "?", "Desligar", "Cancelar", [c] {
               Intencao i = pedido(Intencao::Tipo::ApagarTudo);
               i.comodo_id = c;
               mandar(i);
             }, nullptr});
}

void tela_inicio(lv_obj_t* p) {
  auto& e = est();
  auto& d = e.decks[deck()];
  texto(p, txt::hora(e.hora_ms, e.painel_cfg.fuso_min), 12, 6, 80, tema::nome());
  std::string meio = d.nome;
  if (d.tipo == TipoDeck::Comodos && e.clima.valido) meio = std::to_string(e.clima.graus) + "° " + txt::ceu(e.clima.ceu, e.clima.dia);
  texto(p, meio, 100, 9, 180, tema::corpo(), tema::kTextoFraco);
  texto(p, txt::conexao(e), 286, 10, 184, tema::apoio(), tema::kTextoFraco, LV_TEXT_ALIGN_RIGHT);
  int y = tema::kTopoInicio + faixa_aviso(p, tema::kTopoInicio);
  int fim = tema::kA - tema::kBarra;
  barra(p);
  if (d.tipo == TipoDeck::Grade) return tela_deck(p, d, y, fim - y);

  lv_obj_t* area = caixa(p, 0, y, tema::kL, fim - y, tema::kFundo, 0);
  bool todos = !e.aparelhos.empty();
  if (!todos) {
    bool lido = e.conexao.estado == EstadoConexao::Pronto || e.conexao.estado == EstadoConexao::SemTempoReal;
    texto(area, lido ? "Nenhum aparelho nesta conta. Confira se a chave é da mesma conta do aplicativo." : "Buscando aparelhos…", 40, 30, 400, tema::nome(),
          tema::kTexto, LV_TEXT_ALIGN_CENTER, 100);
    return;
  }
  lv_obj_set_scrollable(area, true);
  lv_obj_set_clickable(area, true);
  lv_obj_set_scroll_dir(area, LV_DIR_VER);
  std::vector<ComodoUi> cs = e.comodos;
  std::stable_partition(cs.begin(), cs.end(), [&](auto& c) { return c.id == e.painel_comodo_id; });
  if (auto soltos = do_comodo(""); !soltos.empty()) {  // ninguém fica sem caminho
    ComodoUi o;
    o.nome = cs.empty() ? "Aparelhos" : "Outros";
    for (auto* a : soltos) {
      auto l = ligado(*a);
      if (!a->online) ++o.sem_sinal;
      else if (interruptores(*a).empty()) o.desconhecidos += a->carregando;
      else if (!l) ++o.desconhecidos;
      else o.ligados += *l;
    }
    cs.push_back(o);
  }
  constexpr int kLc = 148;
  int al = LV_MIN(184, fim - y - 12), i = 0;
  for (auto& c : cs) {
    int x = 10 + (i % 3) * (kLc + tema::kEspaco), yy = 4 + (i / 3) * (al + tema::kEspaco);
    bool aceso = c.ligados > 0;
    lv_obj_t* o = caixa(area, x, yy, kLc, al, tema::kCartao);
    if (aceso) { lv_obj_set_style_border_width(o, 2, 0); lv_obj_set_style_border_color(o, cor(tema::kLigado), 0); }
    simbolo(o, tema::kLampada, 12, 14, aceso ? tema::kLigado : tema::kTextoFraco);
    texto(o, c.nome, 12, 52, kLc - 20, tema::nome());
    texto(o, txt::comodo(c, (int)do_comodo(c.id).size()), 12, 82, kLc - 20, tema::apoio(), aceso ? tema::kLigado : tema::kTextoFraco, LV_TEXT_ALIGN_LEFT, 46);
    if (c.temperatura && al >= 150) {  // só do sensor que a pessoa escolheu
      simbolo(o, tema::kTermometro, 12, al - 40, tema::kTextoFraco);
      texto(o, txt::leitura(*c.temperatura), 38, al - 34, kLc - 42, tema::apoio(), c.temperatura->velha ? tema::kTextoFraco : tema::kTexto);
    }
    std::string id = c.id;
    alvo(o, "comodo/" + (id.empty() ? "outros" : id), [id] { ir(T::Comodo, id); }, true);
    ++i;
  }
}
}  // namespace ui
