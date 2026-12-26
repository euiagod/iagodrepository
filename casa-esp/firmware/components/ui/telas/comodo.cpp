// E3 e E4: cômodo e aparelho em geral. A tela da lâmpada está em luz.cpp.
#include <algorithm>
#include <cstdlib>
#include "../ui_interno.h"
namespace ui {
using namespace casa;
namespace {
std::string g_comodo;  // de qual cômodo é a página guardada
int g_pag = 0;

std::string andamento(const Controle& c) {
  return c.desejado ? "Ajustando…" : c.fase == FaseComando::Falhou ? "Não deu certo" : c.fase == FaseComando::SemConfirmacao ? "Não consegui confirmar" : "";
}
std::string valor_escrito(const Controle& c, int pct) {
  return c.unidade.empty() || c.unidade == "%" ? std::to_string(pct) + "%" : valor_com_unidade(c, de_pct(c, pct));
}
void grupo(lv_obj_t* l, const Controle& c) {  // título de um conjunto de botões
  std::string s = andamento(c);
  paragrafo(l, txt::nome_controle(c) + (s.empty() ? "" : " · " + s), c.fase == FaseComando::Falhou || c.fase == FaseComando::SemConfirmacao ? tema::kProblema : tema::kTextoFraco);
}
void faixa(lv_obj_t* l, const Aparelho& a, const Controle& c) {
  std::string cod = c.codigo, aid = a.id;
  int& y = fluxo(l);
  constexpr int kL = tema::kL - 2 * tema::kMargem;
  y += 8;
  lv_obj_t* o = caixa(l, tema::kMargem, y, kL, 104, tema::kCartao, tema::kRaioMenor, "f/" + cod);
  y += 112;
  auto& val = c.desejado ? c.desejado : c.confirmado;
  auto* n = val ? std::get_if<int64_t>(&*val) : nullptr;
  texto(o, txt::nome_controle(c), 16, 12, 210, tema::nome());
  std::string s = andamento(c);
  bool ruim = !c.desejado && !s.empty();
  lv_obj_t* t = texto(o, !s.empty() ? s : n ? valor_escrito(c, para_pct(c, *n)) : "—", 226, 13, kL - 242, tema::apoio(), ruim ? tema::kProblema : tema::kTextoFraco, LV_TEXT_ALIGN_RIGHT);
  Regua r;
  r.desenho = Regua::Deitada;
  r.minimo = c.minimo > 0 ? 1 : 0;
  if (n) r.valor = std::max(r.minimo, para_pct(c, *n));
  r.cor = tema::kBranco;
  r.apagado = luz_apagada(a);
  r.pendente = c.desejado.has_value();
  Controle k = c;
  if (s.empty()) r.ao_mover = [t, k](int v) { mudar_texto(t, valor_escrito(k, v)); };
  r.ao_soltar = [aid, cod, k](int v) { return mudar(aid, cod, Valor(de_pct(k, v))); };  // um envio só, ao soltar
  alvo(regua(o, "faixa/" + cod, 16, 42, kL - 32, 56, r), "faixa/" + cod, nullptr);
}
void opcoes(lv_obj_t* l, const Aparelho& a, const Controle& c) {
  std::string cod = c.codigo, aid = a.id;
  auto& val = c.desejado ? c.desejado : c.confirmado;
  auto* s = val ? std::get_if<std::string>(&*val) : nullptr;
  grupo(l, c);
  int& y = fluxo(l);
  int i = 0;
  for (auto& op : c.opcoes) {
    if (!oferecer(a, c, op)) continue;
    bool esta = s && *s == op;
    botao(l, tema::kMargem + (i % 3) * 154, y + (i / 3) * 64, 148, tema::kAlvo, "opcao/" + cod + "/" + op, txt::opcao(op), [aid, cod, op] { mudar(aid, cod, Valor(op)); }, false,
          esta ? tema::kAcao : tema::kCartao, tema::kTexto, esta ? tema::kCerto : nullptr);
    ++i;
  }
  y += (i + 2) / 3 * 64 + 4;
}
void cores(lv_obj_t* l, const Aparelho& a, const Controle& c, Cor agora) {
  grupo(l, c);
  int& y = fluxo(l);
  bolinhas(l, tema::kMargem, y, 48, 9, a, c, agora, true);
  y += 62;
}
void leitura(lv_obj_t* p, int x, int y, int l, int a, const Leitura& t) {
  bool umid = t.tipo == TipoLeitura::Umidade;
  lv_obj_t* o = caixa(p, x, y, l, a, tema::kCartao, tema::kRaio, "leitura/" + t.codigo);
  const char* ic = umid ? tema::kGota : t.tipo == TipoLeitura::Bateria ? tema::kBateria : tema::kTermometro;
  simbolo(caixa(o, 12, a / 2 - 20, 40, 40, (int32_t)cor_do_icone(ic), 20, "bolha"), ic, 20, 20, tema::kBranco, tema::icone_menor());
  auto n = caber(t.texto, l - 72, 50, tema::grande());
  int m = (a - n.altura - 18) / 2;
  texto(o, t.texto, 60, m, l - 68, n.fonte, t.velha ? tema::kTextoFraco : tema::kTexto);
  texto(o, umid ? "Umidade" : t.tipo == TipoLeitura::Bateria ? "Bateria" : "Temperatura", 60, m + n.altura, l - 68, tema::apoio(), tema::kTextoFraco);
}
void tela_sensor(lv_obj_t* p, const Aparelho& a) {  // a temperatura grande, o resto ao lado
  auto ls = leituras(a);
  auto* g = achar_leitura(ls, TipoLeitura::Temperatura);
  int y = tema::kTopo, h = tema::kA - y - tema::kMargem;
  if (!a.online || a.desatualizado) { texto(p, !a.online ? "Sem sinal" : "Pode ter mudado", tema::kMargem + 4, y, 440, tema::nome(), tema::kProblema); y += 28; h -= 28; }
  if (ls.empty()) return vazio(p, y, h, tema::kTermometro, a.carregando ? "Buscando os controles…" : "Este sensor ainda não informou nada.");
  int x = tema::kMargem, l = tema::kL - 2 * tema::kMargem, outros = (int)ls.size() - (g ? 1 : 0);
  if (g) {
    int gl = outros ? 270 : l;
    lv_obj_t* o = caixa(p, x, y, gl, h, tema::kCartao, tema::kRaio, "temperatura");
    std::string s = g->texto, u;
    if (auto k = s.find(' '); k != std::string::npos) { u = s.substr(k + 1); s = s.substr(0, k); }
    lv_point_t t;
    lv_text_get_size(&t, s.c_str(), tema::numero(), 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    int x0 = (gl - t.x - 40) / 2, m = h / 2 - 50;
    texto(o, s, x0, m, t.x + 4, tema::numero(), g->velha ? tema::kTextoFraco : tema::kTexto);
    texto(o, u, x0 + t.x + 8, m + 8, 44, tema::corpo(), tema::kTextoFraco);
    texto(o, "Temperatura", 12, m + 72, gl - 24, tema::nome(), tema::kTexto, LV_TEXT_ALIGN_CENTER);
    std::string q = txt::leitura_quando(*g, est());
    auto n = caber(q, gl - 24, 44, tema::apoio());
    texto(o, q, 12, m + 96, gl - 24, n.fonte, g->velha ? tema::kProblema : tema::kTextoFraco, LV_TEXT_ALIGN_CENTER, n.altura);
    x += gl + tema::kEspaco;
    l -= gl + tema::kEspaco;
  }
  int i = 0, ah = outros ? (h - (outros - 1) * tema::kEspaco) / outros : 0;
  for (auto& t : ls) if (&t != g) { leitura(p, x, y + i * (ah + tema::kEspaco), l, ah, t); ++i; }
  if (tela_nova()) entrar_filhos(p, 0, 10);
}
}  // namespace

void bolinhas(lv_obj_t* p, int x, int y, int passo, int por_linha, const Aparelho& a, const Controle& c, Cor agora, bool na_cor) {
  static const struct { int h, s; uint32_t c; } ks[] = {{3, 85, tema::kVermelho}, {32, 95, tema::kLaranja}, {52, 95, tema::kAmarelo}, {135, 80, tema::kVerde}, {195, 60, tema::kCiano},
                                                       {212, 95, tema::kAzul}, {241, 70, tema::kAnil}, {280, 75, tema::kRoxo}, {0, 0, tema::kBranco}};
  auto u = ler_luz(a);
  // "Branco" é o branco da lâmpada, quando ela tem; senão é a cor sem saturação.
  bool tem_branco = u.modo && u.l.brilho && std::find(u.modo->opcoes.begin(), u.modo->opcoes.end(), "white") != u.modo->opcoes.end();
  int i = 0, perto = 361, qual = -1;
  if (na_cor && agora.s < 15) qual = 8;
  else if (na_cor) for (int k = 0; k < 8; ++k) { int d = std::abs(ks[k].h - agora.h); d = std::min(d, 360 - d); if (d < perto) { perto = d; qual = k; } }
  else if (tem_branco && u.em == "white") qual = 8;
  std::string aid = a.id, cod = c.codigo, modo = u.modo ? u.modo->codigo : "";
  for (auto& k : ks) {
    bool esta = i == qual, branco = i == 8;
    std::string id = "cor/" + cod + "/" + (branco ? "branco" : std::to_string(k.h));
    Visual v;
    v.fundo = (int32_t)k.c;
    v.raio = 40;
    v.folga = passo >= 58 ? 6 : 4;
    lv_obj_t* o = carta(p, id, x + (i % por_linha) * (por_linha > 3 ? 51 : passo + 6), y + (i / por_linha) * (passo + 6), passo, passo, v);
    simbolo(o, esta ? tema::kCerto : "", passo / 2, passo / 2, i == 0 || i >= 5 ? (branco ? tema::kPreto : tema::kBranco) : tema::kPreto, passo >= 58 ? tema::icone() : tema::icone_menor());
    alvo(o, id, [=, h = k.h, s = k.s, b = std::max(agora.v, 1)] {
      if (branco && tem_branco) mudar(aid, modo, Valor(std::string("white")));
      else mudar(aid, cod, Valor(std::to_string(h) + "," + std::to_string(s) + "," + std::to_string(b)));
    });
    ++i;
  }
}

namespace {
// Embaixo do cômodo: as cenas, se há luz para elas, e o apagar.
bool cenas(lv_obj_t* p, const std::string& id, const std::vector<const Aparelho*>& v) {
  auto& e = est();
  bool luzes = !luzes_da_cena(e.aparelhos, id).empty();
  int teclas = 0;
  for (auto* a : v) teclas += (int)interruptores(*a).size();
  bool apagar = teclas > 1;
  int n = (luzes ? 3 : 0) + apagar, util = tema::kL - 2 * tema::kMargem;
  if (!n) return false;
  static const struct { const char *id, *nome, *icone; uint32_t cor; } cs[] = {{"cena/claro", "Claro", tema::kSol, tema::kAmarelo}, {"cena/cinema", "Cinema", tema::kFilme, tema::kRoxo}, {"cena/noite", "Noite", tema::kLua, tema::kCiano}};
  lv_obj_t* f = caixa(p, tema::kMargem, tema::kYBarra, util, tema::kBarra, tema::kCartao, 18, "cenas");
  for (int i = 0; i < n; ++i) {
    bool cena = luzes && i < 3;
    int x = i * util / n, l = (i + 1) * util / n - x;
    std::string s = cena ? cs[i].nome : "Apagar", qual = cena ? cs[i].id : "apagar_comodo";
    auto como = cena ? situacao_cena(e.aparelhos, id, (Cena)i) : SituacaoCena::Nao;
    int tl = largura_de(s, tema::nome()), x0 = (l - tl - 34) / 2;
    Visual v;
    v.fundo = como == SituacaoCena::Sim ? tema::kInativo : tema::kCartaoAlto;
    v.raio = tema::kRaioMenor;
    v.folga = 3;
    v.ix = x0 + 11;
    v.iy = tema::kBarra / 2;
    v.ir = 0;
    v.pendente = como == SituacaoCena::Indo;
    lv_obj_t* o = carta(f, qual, x, 0, l, tema::kBarra, v);
    simbolo(o, cena ? cs[i].icone : tema::kEnergia, x0 + 11, tema::kBarra / 2, cena ? cs[i].cor : tema::kProblema, tema::icone_menor());
    texto(o, s, x0 + 34, (tema::kBarra - (int)lv_font_get_line_height(tema::nome())) / 2, tl + 2, tema::nome());
    if (cena) alvo(o, qual, [id, i] { aplicar_cena(id, (Cena)i); }); else alvo(o, qual, [id] { confirmar_apagar(id); });
  }
  return true;
}
}  // namespace

void tela_comodo(lv_obj_t* p, const std::string& id) {
  auto& e = est();
  const ComodoUi* c = nullptr;
  for (auto& k : e.comodos) if (k.id == id) c = &k;
  auto v = do_comodo(id);
  if (v.size() == 1 && interruptores(*v[0]).size() == 1 && tela_luz(p, *v[0])) return;  // cômodo de uma luz só: já abre nela
  std::string ar = c && c->temperatura ? txt::leitura(*c->temperatura) : "";
  if (auto i = ar.find(" °C"); i != std::string::npos) ar.replace(i, std::char_traits<char>::length(" °C"), "°");
  if (auto* s = !ar.empty() && !c->temperatura->velha ? achar_aparelho(e.aparelhos, c->sensor_id) : nullptr) {
    auto ls = leituras(*s);
    if (auto* u = achar_leitura(ls, TipoLeitura::Umidade); u && !u->velha) ar += " · " + u->texto;
  }
  const lv_font_t* fa = largura_de(ar, tema::corpo()) <= 120 ? tema::corpo() : tema::apoio();
  int gl = ar.empty() ? 0 : largura_de(ar, fa) + 4;
  topo(p, c ? c->nome : e.comodos.empty() ? "Aparelhos" : "Outros", gl ? gl + 16 : 0);
  if (gl) texto(p, ar, tema::kL - 16 - gl, tema::kTopo / 2 + 2 - (int)lv_font_get_line_height(fa) / 2, gl, fa, tema::kTextoFraco, LV_TEXT_ALIGN_RIGHT);
  int y = tema::kTopo, usado = faixa_aviso(p, y);
  if (usado) y += usado + tema::kEspaco;
  if (v.empty()) {
    std::string k = id;
    if (!c) return vazio(p, y, tema::kA - y - 20, tema::kGrade, "Nada aqui.");
    return vazio(p, y, tema::kA - y - 20, icone_comodo(c->nome), "Nada aqui ainda.", "por_aparelhos", "Escolher aparelhos", [k] { ir(T::ComodoCfg, k); });
  }
  bool embaixo = cenas(p, id, v);
  std::vector<std::pair<const Aparelho*, const Controle*>> q;
  for (auto* a : v) {
    auto cs = interruptores(*a);
    if (cs.empty()) q.push_back({a, nullptr});
    for (auto* k : cs) q.push_back({a, k});
  }
  auto pp = por_pagina((int)q.size());
  int n = (int)pp.size(), fim = embaixo ? tema::kFimMiolo : tema::kA - tema::kMargem, a = fim - y - (n > 1 ? 8 : 0);
  if (g_comodo != id || (tela_nova() && g_pag >= n)) { g_comodo = id; g_pag = 0; }
  g_pag = std::min(g_pag, n - 1);
  lv_obj_t* pg = paginador(p, "aparelhos", y, a, n, g_pag, [](int k) { if (k >= 0 && k != g_pag) { g_pag = k; refazer(); } });
  int i0 = 0;
  for (int k = 0; k < n; i0 += pp[k++]) {
    lv_obj_t* o = pagina(pg, k);
    if (std::abs(k - g_pag) > 1) continue;
    for (int i = 0; i < pp[k]; ++i) {
      auto [ap, ct] = q[i0 + i];
      auto r = lugar_cartao(i, pp[k], tema::kL - 2 * tema::kMargem, a);
      cartao_controle(o, tema::kMargem + r.x, r.y, r.l, r.a, *ap, ct, "aparelho/" + ap->id + (ct ? "/" + ct->codigo : ""));
    }
    if (tela_nova() && k == g_pag) entrar_filhos(o, 0, 14);
  }
  levar_pagina(pg, g_pag, false);
  pontos(p, fim - 3, n, g_pag);
}

void tela_aparelho(lv_obj_t* p, const std::string& id, const std::string& modo) {
  const Aparelho* a = achar_aparelho(est().aparelhos, id);
  if (a && modo.empty() && tela_luz(p, *a)) return;
  topo(p, a ? a->nome : "Aparelho");
  if (!a) return vazio(p, tema::kTopo, 220, tema::kAtencao, "Este aparelho não está mais na conta.");
  bool mexe = std::any_of(a->controles.begin(), a->controles.end(), [](auto& c) { return c.tipo != TipoControle::SoLeitura; });
  if (!mexe && eh_sensor(*a)) return tela_sensor(p, *a);
  lv_obj_t* l = lista(p, tema::kTopo);
  if (!a->online) paragrafo(l, "Sem sinal", tema::kProblema);
  else if (a->desatualizado) paragrafo(l, "Pode ter mudado", tema::kProblema);
  bool algum = false;
  std::string aid = a->id;
  auto ls = leituras(*a);
  for (auto& c : a->controles) {
    std::string cod = c.codigo, nome = txt::nome_controle(c);
    if (c.tipo == TipoControle::Liga) {
      algum = true;
      auto* v = c.confirmado ? std::get_if<bool>(&*c.confirmado) : nullptr;
      linha_liga(l, "controle/" + cod, nome, v && *v, [aid, cod] {
        const Aparelho* k = achar_aparelho(est().aparelhos, aid);
        const Controle* q = k ? achar_controle(*k, cod) : nullptr;
        if (q) alternar(*k, *q);
      }, txt::estado(*a, &c));
    } else if (c.tipo == TipoControle::Faixa) {
      algum = true;
      faixa(l, *a, c);
    } else if (c.tipo == TipoControle::Opcao) {
      algum = true;
      opcoes(l, *a, c);
    } else if (c.tipo == TipoControle::Cor) {
      if (auto agora = cor_atual(c)) { algum = true; cores(l, *a, c, *agora); }  // formato desconhecido: não oferecer o que não sabemos mandar
    } else if (c.confirmado) {
      const Leitura* lt = nullptr;
      for (auto& x : ls) if (x.codigo == cod) lt = &x;
      if (lt) {
        algum = true;
        linha(l, "", nome + ": " + txt::leitura(*lt), txt::leitura_quando(*lt, est()), nullptr, lt->tipo == TipoLeitura::Temperatura ? tema::kTermometro : lt->tipo == TipoLeitura::Umidade ? tema::kGota : tema::kBateria);
        continue;
      }
      std::string v;
      if (auto* b = std::get_if<bool>(&*c.confirmado)) v = *b ? "Sim" : "Não";
      else if (auto* n = std::get_if<int64_t>(&*c.confirmado)) v = c.numerico ? valor_com_unidade(c, *n) : std::to_string(*n);
      else v = std::get<std::string>(*c.confirmado);
      linha(l, "", nome, v, nullptr);
    }
  }
  if (!algum) paragrafo(l, a->carregando ? "Buscando os controles…" : "Este aparelho não tem controles que o painel conheça.");
  agrupar(l);
  if (tela_nova()) entrar_filhos(l, 0, 14);
}
}  // namespace ui
