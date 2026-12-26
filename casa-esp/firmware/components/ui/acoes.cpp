#include "acoes.h"
#include <algorithm>
#include "ui_interno.h"

namespace ui {
using namespace casa;
namespace {
struct Pedido { std::string ap, cod; bool saiu; uint32_t ate; };
std::vector<Pedido> g_pedidos;  // o que foi pedido nesta tela e ainda não se sabe
struct Desligando { std::optional<std::string> comodo; uint32_t ate; };
std::optional<Desligando> g_desligando;
bool passou(uint32_t ate) { return (int32_t)(lv_tick_get() - ate) >= 0; }

const bool* ligada(const Luz& l) {
  if (!l.liga) return nullptr;
  auto& v = l.liga->desejado ? l.liga->desejado : l.liga->confirmado;
  return v ? std::get_if<bool>(&*v) : nullptr;
}
bool na_frente(const Aparelho& a) {  // a pessoa está vendo este aparelho agora?
  auto& g = lugar();
  if (g.tela == T::Aparelho) return g.a == a.id;
  if (g.tela == T::Comodo) return g.a == a.comodo_id;
  if (g.tela != T::Inicio || deck() >= (int)est().decks.size()) return false;
  auto& bs = est().decks[deck()].blocos;
  return std::any_of(bs.begin(), bs.end(), [&](auto& b) { return b.tipo == TipoBloco::Aparelho && b.aparelho_id == a.id; });
}
}  // namespace

bool definir(const std::string& ap, const std::string& c, Valor v) {
  Intencao i = pedido(Intencao::Tipo::Definir);
  i.aparelho_id = ap;
  i.codigo = c;
  i.valor = std::move(v);
  if (!mandar(i)) return false;
  auto it = std::find_if(g_pedidos.begin(), g_pedidos.end(), [&](auto& p) { return p.ap == i.aparelho_id && p.cod == i.codigo; });
  if (it != g_pedidos.end()) g_pedidos.erase(it);
  g_pedidos.push_back({i.aparelho_id, i.codigo, false, lv_tick_get() + 30000});
  return true;
}
bool mudar(const std::string& aid_, const std::string& cod_, Valor v) {
  std::string aid = aid_, cod = cod_;  // o estado pode mudar no meio
  const Aparelho* a = achar_aparelho(est().aparelhos, aid);
  if (!a || !a->online) { avisar(txt::erro(Erro::AparelhoSemSinal)); return false; }
  auto u = ler_luz(*a);
  auto eh = [&](const Controle* c) { return c && c->codigo == cod; };
  bool da_luz = (u.l.brilho || u.l.cor) && (eh(u.l.brilho) || eh(u.l.branco) || eh(u.l.cor) || eh(u.modo)), acender = da_luz && luz_apagada(*a);
  std::string liga = acender ? u.l.liga->codigo : "";
  if (!definir(aid, cod, std::move(v))) return false;
  if (acender) definir(aid, liga, Valor(true));
  return true;
}
void alternar(const Aparelho& a, const Controle& c) {
  if (!a.online) return avisar(txt::erro(Erro::AparelhoSemSinal));
  auto atual = c.desejado ? c.desejado : c.confirmado;
  auto* b = atual ? std::get_if<bool>(&*atual) : nullptr;
  definir(a.id, c.codigo, Valor(!(b && *b)));
}
bool luz_apagada(const Aparelho& a) {
  auto l = luz(a);
  auto* b = l.brilho || l.cor ? ligada(l) : nullptr;
  return b && !*b;
}
bool oferecer(const Aparelho& a, const Controle& c, const std::string& op) {
  if (c.codigo != "work_mode" || op != "colour" || luz(a).cor) return true;
  auto& v = c.desejado ? c.desejado : c.confirmado;
  return v == Valor(op);  // já está nele: não esconder onde se está
}

void desligar_tudo(const std::optional<std::string>& comodo) {
  std::optional<std::string> onde = comodo;
  int n = (int)apagaveis(est().aparelhos, onde).size();
  Intencao i = pedido(Intencao::Tipo::ApagarTudo);
  i.comodo_id = onde;
  if (!mandar(i) || !n) return;
  g_desligando = Desligando{onde, lv_tick_get() + 30000};
  avisar("Desligando " + txt::aparelhos(n) + "…");
}
void confirmar_apagar(const std::optional<std::string>& c) {
  int n = (int)apagaveis(est().aparelhos, c).size();
  if (!n) return avisar("Tudo já está desligado.");
  perguntar({"Desligar " + txt::aparelhos(n) + "?", "Desligar", "Cancelar", [c] { desligar_tudo(c); }, nullptr});
}
void aplicar_cena(const std::string& comodo, Cena c) {
  Intencao i = pedido(Intencao::Tipo::AplicarCena);
  i.comodo_id = comodo;
  i.cena = c;
  mandar(i);
}
void escolher_campainha(const std::string& ap) {
  if (ap == est().campainha.aparelho_id) return voltar();
  const Aparelho* a = achar_aparelho(est().aparelhos, ap);
  if (!a) return;
  perguntar({"Usar " + a->nome + " como campainha? Depois, ensine o toque de novo.", "Usar", "Cancelar", [ap] {
               Intencao i = pedido(Intencao::Tipo::EscolherCampainha);
               i.aparelho_id = ap;
               if (mandar(i)) voltar();
             }, nullptr});
}

int visitas_perdidas(const ToqueUi** ultima) {
  int n = 0;
  for (auto& t : est().historico)  // do mais novo para o mais velho
    if (!t.visto && !t.teste) { if (!n++ && ultima) *ultima = &t; }
  return n;
}
void ver_visitas() {
  if (visitas_perdidas()) mandar(pedido(Intencao::Tipo::VerToque));
}
AvisoTela aviso_do_momento() {
  AvisoTela a{txt::aviso_fixo(est()), nullptr};
  if (!a.texto.empty()) { a.resolver = mostrar_chave; return a; }
  if (est().avisos.empty()) return a;
  auto& v = est().avisos[0];
  a.texto = txt::aviso(est(), v);
  if (v.tipo == TipoAviso::CampainhaNaoConfigurada) a.resolver = [] { ir(T::Campainha); };
  return a;
}

void acompanhar(const EstadoUi& e) {
  if (g_desligando) {
    bool parcial = std::any_of(e.avisos.begin(), e.avisos.end(), [](auto& a) { return a.tipo == TipoAviso::GrupoParcial && !a.cena; });
    if (parcial || passou(g_desligando->ate)) g_desligando.reset();
    else if (apagaveis(e.aparelhos, g_desligando->comodo).empty()) { g_desligando.reset(); avisar("Tudo desligado."); }
  }
  for (auto it = g_pedidos.begin(); it != g_pedidos.end();) {
    const Aparelho* a = achar_aparelho(e.aparelhos, it->ap);
    const Controle* c = a ? achar_controle(*a, it->cod) : nullptr;
    if (c && c->desejado) { it->saiu = true; ++it; continue; }
    if (c && !it->saiu && c->fase != FaseComando::Falhou && !passou(it->ate)) { ++it; continue; }
    bool falhou = c && c->fase == FaseComando::Falhou, duvida = c && c->fase == FaseComando::SemConfirmacao;
    if ((falhou || duvida) && lugar_visivel() && !na_frente(*a)) avisar(a->nome + (falhou ? ": não deu certo." : ": não consegui confirmar."));
    it = g_pedidos.erase(it);
  }
}
}  // namespace ui
