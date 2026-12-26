// E2: páginas lado a lado (a casa por cômodos e os outros decks) e a barra de baixo.
#include <algorithm>
#include <cstdlib>
#include "../ui_interno.h"
namespace ui {
using namespace casa;
namespace {
constexpr int kPagA = tema::kA - tema::kBarra;  // altura de uma página
constexpr int kPontos = 14;
int g_alvo = -1;  // página para onde uma aba mandou ir

std::vector<ComodoUi> comodos_da_casa() {  // o deste painel primeiro; "Outros" no fim, se houver
  auto cs = est().comodos;
  std::stable_partition(cs.begin(), cs.end(), [](auto& c) { return c.id == est().painel_comodo_id; });
  auto soltos = do_comodo("");
  if (!soltos.empty()) {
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
  return cs;
}
void cartao_comodo(lv_obj_t* p, const Distribuicao& r, int y0, const ComodoUi& c) {
  const auto& d = tema::d();
  auto v = do_comodo(c.id);
  bool alto = r.a >= 150, largo = r.l > 300, deitado = !alto && r.a < 108;
  Visual vis;
  vis.discreto = true;
  vis.borda = tema::kBorda;
  vis.aceso = c.ligados > 0;
  int rec = deitado ? 10 : tema::kRecuo;
  vis.ir = std::min(tema::kCirculo, r.a / 2 - 8);
  vis.ix = rec + vis.ir;
  vis.iy = deitado ? r.a / 2 : rec + vis.ir;
  std::string id = "comodo/" + (c.id.empty() ? std::string("outros") : c.id);
  lv_obj_t* o = carta(p, id, tema::kMargem + r.x, y0 + r.y, r.l, r.a, vis);
  simbolo(o, c.id.empty() ? tema::kGrade : icone_comodo(c.nome), vis.ix, vis.iy, tema::kTextoFraco, tema::icone(), d.realce);
  std::string s = txt::comodo(c, (int)v.size(), est().conexao.desatualizado), curto = txt::comodo(c, (int)v.size(), est().conexao.desatualizado, true), falta;
  if (auto k = s.find('\n'); k != std::string::npos) { falta = s.substr(k + 1); s = s.substr(0, k); curto = curto.substr(0, curto.find('\n')); }
  int lh = (int)lv_font_get_line_height(tema::apoio());
  // temperatura: só do sensor que a pessoa escolheu
  std::string graus = c.temperatura ? txt::leitura(*c.temperatura) : "";
  int tl = 0;
  if (!graus.empty()) {
    bool velha = c.temperatura->velha;
    const lv_font_t* f = alto && !velha ? tema::grande() : velha ? tema::apoio() : deitado ? tema::corpo() : tema::nome();
    if (alto && !velha) if (auto k = graus.find(" °C"); k != std::string::npos) graus = graus.substr(0, k) + "°";
    lv_point_t t;
    lv_text_get_size(&t, graus.c_str(), f, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    tl = t.x + 2;
    int h = (int)lv_font_get_line_height(f);
    texto(o, graus, r.l - tl - rec, vis.iy - h / 2, tl, f, velha ? tema::kTextoFraco : tema::kTexto, LV_TEXT_ALIGN_RIGHT);
  }
  if (deitado) {
    int tx = vis.ix + vis.ir + 12, util = r.l - tx - 10 - (tl ? tl + 8 : 0);
    if (!falta.empty()) s = curto = falta;
    auto n = caber(c.nome, util, r.a - lh - 6);
    s = o_que_couber(s, curto, util, r.a - n.altura - 4);
    int eh = altura_estado(s, util, r.a - n.altura - 4), t = (r.a - n.altura - eh) / 2;
    texto(o, c.nome, tx, t, util, n.fonte, tema::kTexto, LV_TEXT_ALIGN_LEFT, n.altura);
    texto(o, s, tx, t + n.altura, util, tema::apoio(), falta.empty() ? tema::kTextoFraco : tema::kProblema, LV_TEXT_ALIGN_LEFT, eh, falta.empty() ? (int32_t)d.realce : -1);
    return alvo(o, id, [i = c.id] { ir(T::Comodo, i); }, true);
  }
  int util = r.l - 2 * rec, ye = r.a - rec - lh + 4;
  if (!falta.empty()) {
    if (alto || s.empty()) { texto(o, falta, rec, ye, util, tema::apoio(), tema::kProblema); ye -= s.empty() ? 0 : lh; }
    else s = curto = curto + " · " + falta;
  }
  int cima = vis.iy + vis.ir + 2;
  s = o_que_couber(s, curto, util, ye + lh - cima - 28);
  int eh = s.empty() ? 0 : altura_estado(s, util, ye + lh - cima - 28);
  if (eh > lh) ye -= eh - lh;
  auto n = caber(c.nome, util, (s.empty() ? ye : ye) - cima);
  int yn = s.empty() && !falta.empty() ? ye - n.altura : ye - n.altura;
  texto(o, c.nome, rec, yn, util, n.fonte, tema::kTexto, LV_TEXT_ALIGN_LEFT, n.altura);
  if (!s.empty()) texto(o, s, rec, ye, util, tema::apoio(), tema::kTextoFraco, LV_TEXT_ALIGN_LEFT, eh, d.realce);
  if (alto && !v.empty()) {  // o que há lá dentro, aceso ou não, sem precisar entrar
    int cabem = std::min((util + 10) / 42, largo ? 8 : 5), yi = (cima + yn) / 2, i = 0;
    if (yn - cima >= 34)
      for (auto* a : v) {
        if (i == cabem) break;
        auto l = ligado(*a);
        bool on = a->online && l.value_or(false);
        simbolo(o, a->online ? icone_de(a->icone) : tema::kSemWifi, rec + 13 + i * 42, yi, on ? d.realce : a->online ? 0x6B6F7B : tema::kProblema, tema::icone());
        ++i;
      }
  }
  alvo(o, id, [i = c.id] { ir(T::Comodo, i); }, true);
}
void cabecalho(lv_obj_t* p) {
  auto& e = est();
  int m = tema::kTopoInicio / 2, x = 14;
  lv_point_t t;
  std::string h = txt::hora(e.hora_ms, e.painel_cfg.fuso_min);
  lv_text_get_size(&t, h.c_str(), tema::grande(), 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
  texto(p, h, x, m - 25, t.x + 4, tema::grande());
  x += 128;
  if (e.clima.valido) {
    std::string g = std::to_string(e.clima.graus) + "°";
    lv_text_get_size(&t, g.c_str(), tema::nome(), 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    simbolo(p, icone_ceu(e.clima.ceu, e.clima.dia), x + 14, m, e.clima.ceu == TempoCeu::Limpo && e.clima.dia ? 0xFFD27A : tema::kTextoFraco);
    texto(p, g, x + 36, m - 15, t.x + 2, tema::nome());
    texto(p, txt::ceu(e.clima.ceu, e.clima.dia), x + 36 + t.x + 10, m - 12, 122, tema::corpo(), tema::kTextoFraco);
  }
  // Visita que ninguém viu vem antes; tudo bem com a conexão: quem aparece é a data.
  bool bem = e.conexao.estado == EstadoConexao::Pronto && !e.conexao.conectando_avisos;
  std::string s = bem ? txt::data(e.hora_ms, e.painel_cfg.fuso_min) : txt::conexao(e);
  std::string visita = txt::visita_perdida(e);
  if (!visita.empty()) s = visita;
  int l = e.clima.valido ? 134 : 300;
  auto n = caber(s, l, 44, tema::corpo());
  texto(p, s, tema::kL - 14 - l, m - n.altura / 2, l, n.fonte, visita.empty() ? tema::kTextoFraco : tema::kTexto, LV_TEXT_ALIGN_RIGHT, n.altura);
}
void pagina_casa(lv_obj_t* p, int parte, int partes) {
  auto& e = est();
  cabecalho(p);
  int y = tema::kTopoInicio, usado = faixa_aviso(p, y);
  if (usado) y += usado + tema::kEspaco;
  int a = kPagA - y - 4 - (partes > 1 ? kPontos : 0);
  if (e.aparelhos.empty()) {
    bool lido = e.conexao.estado == EstadoConexao::Pronto || e.conexao.estado == EstadoConexao::SemTempoReal;
    return vazio(p, y, a, lido ? tema::kLampada : tema::kAtualizar, lido ? "Nenhum aparelho nesta conta. Confira se a chave é da mesma conta do aplicativo." : "Buscando aparelhos…");
  }
  auto cs = comodos_da_casa();
  auto pp = por_pagina((int)cs.size());
  int i0 = 0;
  for (int k = 0; k < parte && k < (int)pp.size(); ++k) i0 += pp[k];
  int n = parte < (int)pp.size() ? pp[parte] : 0;
  for (int i = 0; i < n; ++i) cartao_comodo(p, lugar_cartao(i, n, tema::kL - 2 * tema::kMargem, a), y, cs[i0 + i]);
}
bool deck_apaga(const Deck& d) {
  return d.tipo == TipoDeck::Grade && std::any_of(d.blocos.begin(), d.blocos.end(), [](auto& b) { return b.tipo == TipoBloco::ApagarTudo; });
}
void barra(lv_obj_t* p) {
  auto& ds = est().decks;
  auto ps = paginas();
  int y = tema::kA - tema::kBarra + 2, n = (int)ds.size(), li = 60, e = 6, x = tema::kL - tema::kMargem - 3 * li - 2 * e;
  int l = (x - tema::kMargem - 12 - (n - 1) * e) / std::max(n, 1);
  if (n > 1)
    for (int i = 0; i < n; ++i) {
      bool esta = i == deck();
      std::string id = "deck/" + ds[i].id;
      Visual v;
      v.fundo = esta ? (int32_t)tema::kCartaoAlto : -1;
      v.raio = tema::kRaioMenor + 4;
      lv_obj_t* o = carta(p, id, tema::kMargem + i * (l + e), y, l, tema::kAlvo, v);
      uint32_t c = esta ? tema::kTexto : tema::kTextoFraco;
      auto f = caber(ds[i].nome, l >= 100 ? l - 52 : l - 8, 26, tema::corpo());
      lv_point_t t;
      lv_text_get_size(&t, ds[i].nome.c_str(), f.fonte, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
      int tl = std::min<int>(t.x + 2, l >= 100 ? l - 52 : l - 8), x0 = (l - tl - (l >= 100 ? 34 : 0)) / 2;
      if (l >= 100) { simbolo(o, ds[i].tipo == TipoDeck::Comodos ? tema::kCasa : tema::kGrade, x0 + 12, tema::kAlvo / 2, esta ? tema::d().realce : tema::kTextoFraco, tema::icone_menor()); x0 += 34; }
      texto(o, ds[i].nome, x0, (tema::kAlvo - f.altura) / 2, tl, f.fonte, c, LV_TEXT_ALIGN_LEFT, f.altura);
      alvo(o, id, [i, ps] {
        int k = 0;
        while (k < (int)ps.size() && ps[k].deck != i) ++k;
        if (k == (int)ps.size()) return;
        g_alvo = k;
        por_pagina_atual(k);
      });
    }
  bool apaga = deck() < n && deck_apaga(ds[deck()]);
  if (!apaga) botao_icone(p, x, y, li, tema::kAlvo, "apagar_tudo", tema::kEnergia, [] { confirmar_apagar(std::nullopt); }, false, tema::kCartao);
  lv_obj_t* sino = botao_icone(p, x + li + e, y, li, tema::kAlvo, "campainha", tema::kSino, [] { ir(T::Toques); }, false, tema::kCartao);
  if (visitas_perdidas()) caixa(sino, li / 2 + 8, 12, 10, 10, tema::d().realce, 5, "visita");
  botao_icone(p, x + 2 * (li + e), y, li, tema::kAlvo, "ajustes", tema::kEngrenagem, [] { ir(T::Ajustes); }, false, tema::kCartao);
}
}  // namespace

std::vector<const Aparelho*> do_comodo(const std::string& id) {
  std::vector<const Aparelho*> v;
  for (auto& a : est().aparelhos) {
    if (a.oculto || a.id == est().campainha.aparelho_id) continue;
    if (a.comodo_id == id) v.push_back(&a);
  }
  return v;
}
std::vector<Pag> paginas() {
  std::vector<Pag> v;
  auto& ds = est().decks;
  for (int i = 0; i < (int)ds.size(); ++i) {
    int n = ds[i].tipo == TipoDeck::Comodos && !est().aparelhos.empty() ? (int)por_pagina((int)comodos_da_casa().size()).size() : 1;
    for (int k = 0; k < n; ++k) v.push_back({i, k});
  }
  return v;
}
int faixa_aviso(lv_obj_t* p, int y) {
  auto [s, resolver] = aviso_do_momento();
  if (s.empty()) return 0;
  int a = resolver ? tema::kAlvo : tema::kAviso, l = tema::kL - 2 * tema::kMargem - (resolver ? 90 : 60);
  Visual v;
  v.fundo = 0x35201F;
  v.raio = tema::kRaioMenor;
  lv_obj_t* f = carta(p, resolver ? "aviso_leva" : "aviso", tema::kMargem, y, tema::kL - 2 * tema::kMargem, a, v);
  simbolo(f, tema::kAtencao, 26, a / 2, tema::kProblema, tema::icone_menor());
  auto n = caber(s, l, a, tema::apoio());
  texto(f, s, 50, (a - n.altura) / 2, l, n.fonte, tema::kTexto, LV_TEXT_ALIGN_LEFT, n.altura);
  if (resolver) { simbolo(f, tema::kSeta, tema::kL - 2 * tema::kMargem - 22, a / 2, tema::kTextoFraco, tema::icone_menor()); alvo(f, "aviso", std::move(resolver)); }
  return a;
}
void tela_inicio(lv_obj_t* p) {
  auto& ds = est().decks;
  auto ps = paginas();
  int atual = pagina_atual(), n = (int)ps.size();
  lv_obj_t* pg = paginador(p, "paginas", 0, kPagA, n, atual, [](int k) {
    if (k >= 0 && (g_alvo < 0 || g_alvo == k)) por_pagina_atual(k);
    if (k < 0 || g_alvo == k) g_alvo = -1;
  });
  int perto = pagina_na_tela(pg);
  for (int i = 0; i < n; ++i) {
    lv_obj_t* q = pagina(pg, i);
    if (std::abs(i - atual) > 1 && std::abs(i - perto) > 1) continue;  // longe: só o lugar, sem gastar memória
    auto& d = ds[ps[i].deck];
    if (d.tipo == TipoDeck::Grade) { pagina_deck(q, d, kPagA); continue; }
    int partes = (int)std::count_if(ps.begin(), ps.end(), [&](auto& k) { return k.deck == ps[i].deck; });
    pagina_casa(q, ps[i].parte, partes);
    pontos(q, kPagA - 10, partes, ps[i].parte);
    if (tela_nova() && i == atual) entrar_filhos(q, 0, 10);
  }
  levar_pagina(pg, atual, g_alvo >= 0);
  if (g_alvo >= 0 && pagina_na_tela(pg) == g_alvo) g_alvo = -1;
  barra(p);
}
}  // namespace ui
