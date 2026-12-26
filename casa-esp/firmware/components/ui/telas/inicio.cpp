// E2: páginas lado a lado (a casa por cômodos e os outros decks), o título e as abas.
#include <algorithm>
#include <cstdlib>
#include "../ui_interno.h"
namespace ui {
using namespace casa;
namespace {
constexpr int kPagA = tema::kYBarra - 2;  // altura de uma página
constexpr int kPontos = 8;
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
  auto v = do_comodo(c.id);
  Peca k;
  k.icone = c.id.empty() ? tema::kGrade : icone_comodo(c.nome);
  k.tom = cor_do_icone(k.icone);
  k.aceso = c.ligados > 0;
  k.nome = c.nome;
  bool duvida = est().conexao.desatualizado;
  std::string s = txt::comodo(c, (int)v.size(), duvida), curto = txt::comodo(c, (int)v.size(), duvida, true), falta;
  if (auto i = s.find('\n'); i != std::string::npos) { falta = s.substr(i + 1); s = s.substr(0, i); curto = curto.substr(0, curto.find('\n')); }
  else if (c.sem_sinal && c.sem_sinal == (int)v.size()) { falta = s; s.clear(); }
  // temperatura: só do sensor que a pessoa escolheu
  std::string graus = c.temperatura ? txt::leitura(*c.temperatura) : "";
  if (auto i = graus.find(" °C"); i != std::string::npos) graus.replace(i, std::char_traits<char>::length(" °C"), "°");
  if (!falta.empty()) { k.ruim = true; k.estado = k.curto = s.empty() || r.a < 90 ? falta : curto + " · " + falta; }
  else {
    k.estado = s + (graus.empty() || r.a >= 140 ? "" : " · " + graus);
    k.curto = curto + (graus.empty() || c.temperatura->velha ? "" : " · " + graus);
  }
  if (r.a >= 140 && !graus.empty() && !c.temperatura->velha) k.valor = graus;
  std::string id = "comodo/" + (c.id.empty() ? std::string("outros") : c.id);
  lv_obj_t* o = peca(p, id, tema::kMargem + r.x, y0 + r.y, r.l, r.a, k);
  alvo(o, id, [i = c.id] { ir(T::Comodo, i); }, true);
}
void pagina_casa(lv_obj_t* p, const std::string& nome, int parte, int partes) {
  auto& e = est();
  cabecalho(p, nome);
  int y = tema::kTopo, usado = faixa_aviso(p, y);
  if (usado) y += usado + tema::kEspaco;
  int a = tema::kFimMiolo - y - (partes > 1 ? kPontos : 0);
  if (e.aparelhos.empty()) {
    bool lido = e.conexao.estado == EstadoConexao::Pronto || e.conexao.estado == EstadoConexao::SemTempoReal;
    return vazio(p, y, a, lido ? tema::kLampada : tema::kAtualizar, lido ? "Nenhum aparelho nesta conta. Confira se a chave é da mesma conta do aplicativo." : "Buscando aparelhos…");
  }
  auto cs = comodos_da_casa();
  bool convida = e.comodos.empty();
  auto pp = por_pagina((int)cs.size() + convida + 1);
  int i0 = 0;
  for (int k = 0; k < parte && k < (int)pp.size(); ++k) i0 += pp[k];
  int n = parte < (int)pp.size() ? pp[parte] : 0;
  for (int i = 0; i < n; ++i) {
    auto r = lugar_cartao(i, n, tema::kL - 2 * tema::kMargem, a);
    int q = i0 + i;
    if (q < (int)cs.size()) { cartao_comodo(p, r, y, cs[q]); continue; }
    Peca k;
    k.colorida = true;
    if (convida && q == (int)cs.size()) {
      k.icone = tema::kMais; k.tom = tema::kAcao; k.nome = "Criar um cômodo"; k.estado = "Separe os aparelhos por lugar"; k.curto = "Sala, cozinha…";
      alvo(peca(p, "criar_comodo", tema::kMargem + r.x, y + r.y, r.l, r.a, k), "criar_comodo", [] { ir(T::NovoComodo); }, true);
      continue;
    }
    int acesos = (int)apagaveis(e.aparelhos, std::nullopt).size();
    k.icone = tema::kEnergia; k.tom = tema::kVermelho; k.colorida = acesos > 0; k.nome = "Apagar tudo";
    k.estado = acesos ? std::to_string(acesos) + (acesos == 1 ? " ligado" : " ligados") : "Nada ligado";
    if (acesos && e.conexao.desatualizado) k.estado += "?";
    alvo(peca(p, "apagar_tudo", tema::kMargem + r.x, y + r.y, r.l, r.a, k), "apagar_tudo", [] { confirmar_apagar(std::nullopt); }, true);
  }
}
}  // namespace

void cabecalho(lv_obj_t* p, const std::string& nome) {
  auto& e = est();
  int m = tema::kTopo / 2 + 1, x = tema::kL - 16, f = e.painel_cfg.fuso_min;
  auto n = caber(nome, 250, 44, tema::grande());
  int fim = 16 + std::min(250, largura_de(nome, n.fonte)) + 12;
  texto(p, nome, 16, m - n.altura / 2, 250, n.fonte, tema::kTexto, LV_TEXT_ALIGN_LEFT, n.altura);
  auto por = [&](const std::string& s, const lv_font_t* fo, uint32_t c) {
    int l = largura_de(s, fo) + 2;
    x -= l;
    texto(p, s, x, m - (int)lv_font_get_line_height(fo) / 2, l, fo, c, LV_TEXT_ALIGN_RIGHT);
  };
  por(txt::hora(e.hora_ms, f), tema::corpo(), tema::kTextoFraco);
  if (e.clima.valido) {
    x -= 12;
    por(std::to_string(e.clima.graus) + "°", tema::titulo(), tema::kTexto);
    x -= 30;
    simbolo(p, icone_ceu(e.clima.ceu, e.clima.dia), x + 12, m, cor_ceu(e.clima.ceu, e.clima.dia), tema::icone_menor());
  }
  // Visita que ninguém viu vem antes; tudo bem com a conexão: quem aparece é a data.
  bool bem = e.conexao.estado == EstadoConexao::Pronto && !e.conexao.conectando_avisos;
  std::string visita = txt::visita_perdida(e), s = !visita.empty() ? visita : bem ? txt::data(e.hora_ms, f) : txt::conexao(e);
  x -= 14;
  int l = x - fim;
  if (l < 60 || s.empty()) return;
  auto k = caber(s, l, 40, tema::apoio());
  texto(p, s, fim, m - k.altura / 2, l, k.fonte, visita.empty() ? tema::kTextoFraco : tema::kTexto, LV_TEXT_ALIGN_RIGHT, k.altura);
}

void barra(lv_obj_t* p) {
  auto& ds = est().decks;
  auto ps = paginas();
  T onde = lugar().tela;
  int n = (int)ds.size() + 2, util = tema::kL - 2 * tema::kMargem;
  lv_obj_t* f = caixa(p, tema::kMargem, tema::kYBarra, util, tema::kBarra, tema::kCartao, 22, "barra");
  for (int i = 0; i < n; ++i) {
    bool dk = i < n - 2, porta = i == n - 2, esta = dk ? onde == T::Inicio && i == deck() : porta ? onde == T::Toques : onde == T::Ajustes;
    int x = i * util / n, l = (i + 1) * util / n - x;
    std::string id = dk ? "deck/" + ds[i].id : porta ? "campainha" : "ajustes", nome = dk ? ds[i].nome : porta ? "Porta" : "Ajustes";
    Visual v;
    v.fundo = esta ? tema::kCartaoAlto : tema::kCartao;
    v.raio = 18;
    v.folga = 4;
    lv_obj_t* o = carta(f, id, x, 0, l, tema::kBarra, v);
    uint32_t c = esta ? tema::kAcao : tema::kCinza;
    simbolo(o, dk ? ds[i].tipo == TipoDeck::Comodos ? tema::kCasa : tema::kGrade : porta ? tema::kSino : tema::kEngrenagem, l / 2, 17, c, tema::icone_menor());
    texto(o, nome, 6, 29, l - 12, tema::apoio(), c, LV_TEXT_ALIGN_CENTER);
    if (porta && visitas_perdidas()) caixa(o, l / 2 + 7, 7, 10, 10, tema::kVermelho, 5, "visita");
    if (dk) alvo(o, id, [i, ps] {
      int k = 0;
      while (k < (int)ps.size() && ps[k].deck != i) ++k;
      if (k == (int)ps.size()) return;
      if (lugar().tela == T::Inicio) g_alvo = k;
      aba_deck(k);
    });
    else alvo(o, id, [porta] { aba(porta ? T::Toques : T::Ajustes); });
  }
}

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
    int n = ds[i].tipo == TipoDeck::Comodos && !est().aparelhos.empty() ? (int)por_pagina((int)comodos_da_casa().size() + est().comodos.empty() + 1).size() : 1;
    for (int k = 0; k < n; ++k) v.push_back({i, k});
  }
  return v;
}
int faixa_aviso(lv_obj_t* p, int y) {
  auto [s, resolver] = aviso_do_momento();
  if (s.empty()) return 0;
  constexpr int a = tema::kAlvo, kUtil = tema::kL - 2 * tema::kMargem;
  int l = kUtil - 58 - (resolver ? 40 : 14);
  Visual v;
  v.raio = tema::kRaioMenor + 2;
  lv_obj_t* f = carta(p, resolver ? "aviso_leva" : "aviso", tema::kMargem, y, kUtil, a, v);
  lv_obj_t* q = caixa(f, 14, 12, 32, 32, tema::kVermelho, 16, "selo");
  simbolo(q, tema::kAtencao, 16, 15, tema::kBranco, tema::icone_menor());
  auto n = caber(s, l, a - 6);
  texto(f, s, 58, (a - n.altura) / 2, l, n.fonte, tema::kTexto, LV_TEXT_ALIGN_LEFT, n.altura);
  if (resolver) { simbolo(f, tema::kSeta, kUtil - 20, a / 2, tema::kInativo, tema::icone_menor()); alvo(f, "aviso", std::move(resolver)); }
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
    if (d.tipo == TipoDeck::Grade) { cabecalho(q, d.nome); pagina_deck(q, d); continue; }
    int partes = (int)std::count_if(ps.begin(), ps.end(), [&](auto& k) { return k.deck == ps[i].deck; });
    pagina_casa(q, d.nome, ps[i].parte, partes);
    pontos(q, tema::kFimMiolo - 3, partes, ps[i].parte);
    if (tela_nova() && i == atual) entrar_filhos(q, 0, 10);
  }
  levar_pagina(pg, atual, g_alvo >= 0);
  if (g_alvo >= 0 && pagina_na_tela(pg) == g_alvo) g_alvo = -1;
  barra(p);
}
}  // namespace ui
