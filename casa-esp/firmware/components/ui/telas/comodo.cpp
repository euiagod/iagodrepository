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
  lv_obj_t* o = caixa(l, tema::kMargem, y, kL, 104, tema::kCartao, tema::kRaioMenor + 2, "f/" + cod);
  y += 110;
  auto& val = c.desejado ? c.desejado : c.confirmado;
  auto* n = val ? std::get_if<int64_t>(&*val) : nullptr;
  texto(o, txt::nome_controle(c), 16, 10, 210, tema::corpo());
  std::string s = andamento(c);
  bool ruim = !c.desejado && !s.empty();
  lv_obj_t* t = texto(o, !s.empty() ? s : n ? valor_escrito(c, para_pct(c, *n)) : "—", 226, 11, kL - 242, tema::corpo(), ruim ? tema::kProblema : tema::kTextoFraco, LV_TEXT_ALIGN_RIGHT);
  Regua r;
  r.desenho = Regua::Cheio;
  r.minimo = c.minimo > 0 ? 1 : 0;
  if (n) r.valor = std::max(r.minimo, para_pct(c, *n));
  r.cor = tema::d().cheio;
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
    botao(l, tema::kMargem + (i % 3) * 156, y + (i / 3) * 64, 148, tema::kAlvo, "opcao/" + cod + "/" + op, txt::opcao(op), [aid, cod, op] { mudar(aid, cod, Valor(op)); }, false,
          esta ? tema::d().penumbra : tema::kCartao, esta ? tema::d().realce : tema::kTexto, esta ? tema::kCerto : nullptr);
    ++i;
  }
  y += (i + 2) / 3 * 64 + 4;
}
void cores(lv_obj_t* l, const std::string& aid, const Controle& c, Cor agora) {
  std::string cod = c.codigo;
  grupo(l, c);
  int& y = fluxo(l);
  static const int hs[] = {0, 30, 55, 120, 180, 210, 270, 320};
  int brilho = std::max(agora.v, 1), i = 0;
  for (int h : hs) {
    lv_color_t k = lv_color_hsv_to_rgb((uint16_t)h, 85, 95);
    bool esta = std::abs(agora.h - h) <= 2;
    std::string id = "cor/" + cod + "/" + std::to_string(h);
    lv_obj_t* o = botao(l, tema::kMargem + (i % 4) * 117, y + (i / 4) * 64, 109, tema::kAlvo, id, "", [aid, cod, h, brilho] { mudar(aid, cod, Valor(std::to_string(h) + ",100," + std::to_string(brilho))); }, false,
                        (int32_t)((uint32_t)k.red << 16 | (uint32_t)k.green << 8 | k.blue));
    simbolo(o, esta ? tema::kCerto : "", 54, 28, 0x101418);
    ++i;
  }
  y += 132;
}
void leitura(lv_obj_t* p, int x, int y, int l, int a, const Leitura& t) {
  bool umid = t.tipo == TipoLeitura::Umidade;
  lv_obj_t* o = caixa(p, x, y, l, a, tema::kCartao, tema::kRaio, "leitura/" + t.codigo);
  simbolo(o, umid ? tema::kGota : t.tipo == TipoLeitura::Bateria ? tema::kBateria : tema::kTermometro, 32, a / 2, umid ? tema::kFrio : tema::kTextoFraco);
  auto n = caber(t.texto, l - 72, 50, a >= 90 ? tema::grande() : tema::nome());
  int m = (a - n.altura - 22) / 2;
  texto(o, t.texto, 60, m, l - 68, n.fonte, t.velha ? tema::kTextoFraco : tema::kTexto);
  texto(o, umid ? "Umidade" : t.tipo == TipoLeitura::Bateria ? "Bateria" : "Temperatura", 60, m + n.altura, l - 68, tema::apoio(), tema::kTextoFraco);
}
void tela_sensor(lv_obj_t* p, const Aparelho& a) {  // a temperatura grande, o resto ao lado
  auto ls = leituras(a);
  auto* g = achar_leitura(ls, TipoLeitura::Temperatura);
  int y = tema::kTopo + 4, h = tema::kA - y - tema::kMargem;
  if (!a.online || a.desatualizado) { paragrafo(lista(p, y), !a.online ? "Sem sinal" : "Pode ter mudado", tema::kProblema); y += 36; h -= 36; }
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
    texto(o, u, x0 + t.x + 8, m + 4, 44, tema::nome(), tema::kTextoFraco);
    texto(o, "Temperatura", 12, m + 76, gl - 24, tema::corpo(), tema::kTexto, LV_TEXT_ALIGN_CENTER);
    std::string q = txt::leitura_quando(*g, est());
    auto n = caber(q, gl - 24, 44, tema::apoio());
    texto(o, q, 12, m + 104, gl - 24, n.fonte, g->velha ? tema::kProblema : tema::kTextoFraco, LV_TEXT_ALIGN_CENTER, n.altura);
    x += gl + tema::kEspaco;
    l -= gl + tema::kEspaco;
  }
  int i = 0, ah = outros ? (h - (outros - 1) * tema::kEspaco) / outros : 0;
  for (auto& t : ls) if (&t != g) { leitura(p, x, y + i * (ah + tema::kEspaco), l, ah, t); ++i; }
  if (tela_nova()) entrar_filhos(p, 0, 10);
}
}  // namespace

void tela_comodo(lv_obj_t* p, const std::string& id) {
  auto& e = est();
  const ComodoUi* c = nullptr;
  for (auto& k : e.comodos) if (k.id == id) c = &k;
  auto v = do_comodo(id);
  if (v.size() == 1 && interruptores(*v[0]).size() == 1 && tela_luz(p, *v[0])) return;  // cômodo de uma luz só: já abre nela
  std::string graus = c && c->temperatura ? txt::leitura(*c->temperatura) : "";
  int gl = graus.empty() ? 0 : c->temperatura->velha ? 130 : 92, bt = id.empty() || v.empty() ? 0 : 64;
  topo(p, c ? c->nome : "Outros", gl + bt);
  if (gl) texto(p, graus, tema::kL - bt - gl - 14, (tema::kAlvo - 24) / 2, gl, c->temperatura->velha ? tema::apoio() : tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_RIGHT);
  if (bt) botao_icone(p, tema::kL - 64, 2, tema::kAlvo, tema::kAlvo, "apagar_comodo", tema::kEnergia, [id] { confirmar_apagar(id); });
  int y = tema::kTopo + 4, usado = faixa_aviso(p, y);
  if (usado) y += usado + tema::kEspaco;
  if (v.empty()) return vazio(p, y, tema::kA - y - 20, c ? icone_comodo(c->nome) : tema::kGrade, "Nada aqui ainda. Escolha os aparelhos em Ajustes.");
  std::vector<std::pair<const Aparelho*, const Controle*>> q;
  for (auto* a : v) {
    auto cs = interruptores(*a);
    if (cs.empty()) q.push_back({a, nullptr});
    for (auto* k : cs) q.push_back({a, k});
  }
  auto pp = por_pagina((int)q.size());
  int n = (int)pp.size(), a = tema::kA - y - tema::kMargem - (n > 1 ? 10 : 0);
  if (g_comodo != id || (tela_nova() && g_pag >= n)) { g_comodo = id; g_pag = 0; }
  g_pag = std::min(g_pag, n - 1);
  lv_obj_t* pg = paginador(p, "aparelhos", y, tema::kA - y - (n > 1 ? 14 : 0), n, g_pag, [](int k) { if (k >= 0 && k != g_pag) { g_pag = k; refazer(); } });
  int i0 = 0;
  for (int k = 0; k < n; i0 += pp[k++]) {
    lv_obj_t* o = pagina(pg, k);
    if (std::abs(k - g_pag) > 1) continue;
    for (int i = 0; i < pp[k]; ++i) {
      auto [ap, ct] = q[i0 + i];
      auto r = lugar_cartao(i, pp[k], tema::kL - 2 * tema::kMargem, a - (n > 1 ? 4 : 0));
      cartao_controle(o, tema::kMargem + r.x, r.y, r.l, r.a, *ap, ct, "aparelho/" + ap->id + (ct ? "/" + ct->codigo : ""));
    }
    if (tela_nova() && k == g_pag) entrar_filhos(o, 0, 14);
  }
  levar_pagina(pg, g_pag, false);
  pontos(p, tema::kA - 9, n, g_pag);
}

void tela_aparelho(lv_obj_t* p, const std::string& id, const std::string& modo) {
  const Aparelho* a = achar_aparelho(est().aparelhos, id);
  if (a && modo.empty() && tela_luz(p, *a)) return;
  topo(p, a ? a->nome : "Aparelho");
  if (!a) return vazio(p, tema::kTopo, 200, tema::kAtencao, "Este aparelho não está mais na conta.");
  bool mexe = std::any_of(a->controles.begin(), a->controles.end(), [](auto& c) { return c.tipo != TipoControle::SoLeitura; });
  if (!mexe && eh_sensor(*a)) return tela_sensor(p, *a);
  lv_obj_t* l = lista(p, tema::kTopo + 4);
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
      if (auto agora = cor_atual(c)) { algum = true; cores(l, aid, c, *agora); }  // formato desconhecido: não oferecer o que não sabemos mandar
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
  if (tela_nova()) entrar_filhos(l, 0, 14);
}
}  // namespace ui
