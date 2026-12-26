// Defeitos achados no teste de usuário (docs/07-teste-usuario.md). Cada teste falhou antes do conserto.
#include <algorithm>
#include <set>
#include "contrato_json.h"
#include "doctest.h"
#include "mundo_falso.h"
#include "tempos.h"
using namespace casa;

namespace {
struct Casa : PainelFalso {
  explicit Casa(OpcoesPainel o = {}) : PainelFalso(o) {}
  template <class F> Ms ate(F f, Ms max) { Ms ini = t; while (t - ini <= max) { if (f()) return t - ini; passo(20); } return -1; }
  bool pronto() { return ate([&] { return e().conexao.estado == EstadoConexao::Pronto && nuvem.cont.detalhe >= (int)nuvem.aps.size() - 1; }, 90000) >= 0; }
  Erro mandar(const std::string& j) { Intencao i; Erro r = ler_intencao(j, i); return r == Erro::Nenhum ? n().executar(i) : r; }
  bool aviso(TipoAviso a) { return std::any_of(e().avisos.begin(), e().avisos.end(), [&](auto& x) { return x.tipo == a; }); }
  bool aberto() { return e().campainha.toque.has_value(); }
  void tocar() { cenario(R"({"tipo":"tocar","via":"direto"})"); }
  void fechar() { REQUIRE(aberto()); mandar(R"({"v":1,"tipo":"fechar_toque","toque_id":")" + e().campainha.toque->id + "\"}"); }
  // Lido do contrato, como a página faz.
  int nao_vistos() {
    JsonDocument d; deserializeJson(d, estado_para_json(e()));
    int n = 0;
    for (JsonObjectConst h : d["historico"].as<JsonArrayConst>()) { REQUIRE(h["visto"].is<bool>()); n += !h["visto"].as<bool>(); }
    return n;
  }
};
struct Dois {
  static OpcoesPainel op(const char* p, const char* id, int s) { OpcoesPainel o; o.papel = p; o.id = id; o.semente = s; return o; }
  Casa a{op("principal", "p1", 1)}, b{op("secundario", "p2", 7)};
  void anda(Ms q) { for (Ms i = 0; i < q; i += 20) { a.passo(20); b.passo(20); PainelFalso::trocar({&a, &b}); } }
};
}  // namespace

TEST_CASE("P4: depois de Fechar, um novo aperto avisa de novo; o mesmo aviso repetido, nao") {
  Casa c; REQUIRE(c.pronto());
  auto toque = [&](int64_t q) { return R"({"eventType":"devicePropertyChange","data":{"devId":"falso-campainha","status":[{"code":"toque_falso","value":"x","time":)" + std::to_string(q) + "}]}}"; };
  int64_t q1 = c.base_epoch + c.t;
  c.n().ao_ws_texto(toque(q1)); c.avancar(1000); c.fechar(); c.avancar(1000);
  int64_t q2 = c.base_epoch + c.t; int sons = c.sons;
  c.n().ao_ws_texto(toque(q2)); c.avancar(200);
  CHECK(c.aberto()); CHECK(c.sons == sons + 1);
  c.fechar(); c.avancar(500);
  CHECK(c.e().historico.size() == 2);
  for (int64_t q : {q1, q2}) { c.n().ao_ws_texto(toque(q)); c.avancar(200); CHECK_FALSE(c.aberto()); }  // entregues de novo, fora de ordem
  CHECK(c.e().historico.size() == 2);
}
TEST_CASE("P4: com o aviso ainda aberto, continua um toque so (T30)") {
  Casa c; REQUIRE(c.pronto());
  c.tocar(); c.avancar(5000); c.tocar(); c.avancar(400);
  CHECK(c.e().campainha.toque->repeticoes == 1);
}
TEST_CASE("P4: em dois paineis, fechar em um nao esconde o proximo toque de ninguem") {
  Dois d; d.anda(30000);
  auto ids = [](Casa& c) { std::set<std::string> s; size_t n = 0; for (auto& h : c.e().historico) { s.insert(h.id); ++n; } return s.size() == n; };
  d.a.tocar(); d.anda(1000); REQUIRE(d.a.aberto()); REQUIRE(d.b.aberto());
  SUBCASE("fechou no segundo") { d.b.fechar(); }
  SUBCASE("fechou no principal") { d.a.fechar(); }
  SUBCASE("fechou nos dois") { d.a.fechar(); d.b.fechar(); }
  d.anda(2000); d.a.tocar(); d.anda(1000);
  CHECK(d.a.aberto()); CHECK(d.b.aberto());
  d.anda(130000);
  CHECK(ids(d.a)); CHECK(ids(d.b));
}
TEST_CASE("P5: visita que ninguem atendeu fica marcada ate alguem ver") {
  Casa c; REQUIRE(c.pronto());
  c.tocar(); c.avancar(120000);
  REQUIRE_FALSE(c.aberto()); CHECK(c.nao_vistos() == 1);
  std::string id = c.e().historico[0].id;
  CHECK(c.mandar(R"({"v":1,"tipo":"ver_toque"})") == Erro::Nenhum); c.avancar(100);
  CHECK(c.nao_vistos() == 0);
  c.tocar(); c.avancar(1000); c.fechar(); c.avancar(100); CHECK(c.nao_vistos() == 0);  // fechou: viu
  c.avancar(20000); c.tocar(); c.avancar(1000);
  c.mandar(R"({"v":1,"tipo":"silenciar","toque_id":")" + c.e().campainha.toque->id + "\"}");
  c.avancar(120000); REQUIRE_FALSE(c.aberto()); CHECK(c.nao_vistos() == 0);  // silenciou: viu
  c.mandar(R"({"v":1,"tipo":"testar_campainha"})"); c.avancar(120000); CHECK(c.nao_vistos() == 0);
}
TEST_CASE("P5: silenciou, tocaram de novo e ninguem veio: conta como nao vista") {
  Casa c; REQUIRE(c.pronto());
  c.tocar(); c.avancar(1000);
  c.mandar(R"({"v":1,"tipo":"silenciar","toque_id":")" + c.e().campainha.toque->id + "\"}");
  c.avancar(25000); c.tocar(); c.avancar(120000);
  CHECK(c.nao_vistos() == 1);
}
TEST_CASE("P5: ver em um painel vale para o outro") {
  Dois d; d.anda(30000);
  d.a.tocar(); d.anda(120000);
  CHECK(d.a.nao_vistos() == 1); CHECK(d.b.nao_vistos() == 1);
  SUBCASE("no segundo") { d.b.mandar(R"({"v":1,"tipo":"ver_toque"})"); }
  SUBCASE("no principal") { d.a.mandar(R"({"v":1,"tipo":"ver_toque"})"); }
  d.anda(1000); CHECK(d.a.nao_vistos() == 0); CHECK(d.b.nao_vistos() == 0);
  d.a.tocar(); d.anda(1000); d.b.fechar(); d.anda(500);
  CHECK(d.a.aberto());  // fechar continua sendo só deste painel
  d.anda(120000); CHECK(d.a.nao_vistos() == 0); CHECK(d.b.nao_vistos() == 0);
}
TEST_CASE("P7: internet cortada logo depois de ligar aparece em ate 40 s") {
  for (Ms corte : {7000, 8000, 10000, 15000, 20000, 30000, 39000, 45000, 50000, 90000}) {
    CAPTURE(corte);
    Casa c; c.avancar(corte);
    c.cenario(R"({"tipo":"rede","internet":false})");
    CHECK(c.ate([&] { return c.aviso(TipoAviso::SemInternet); }, 40000) >= 0);
  }
}
TEST_CASE("P7: uma queda dos avisos seguida do corte tambem aparece em ate 45 s") {
  Casa c; c.avancar(10000);
  c.cenario(R"({"tipo":"ws","acao":"fechar","codigo":1006})"); c.avancar(4000);
  c.cenario(R"({"tipo":"rede","internet":false})");
  CHECK(c.ate([&] { return c.aviso(TipoAviso::SemInternet); }, 45000) >= 0);
}
TEST_CASE("P7: avisos que abrem e caem mudos o dia todo nao geram tempestade") {
  Casa c; c.base_epoch = 1798243200000; c.reiniciar(); c.avancar(20000); c.nuvem.cont = {};
  for (Ms f = c.t + 24 * 3600 * 1000LL; c.t < f;) { c.passo(200); if (c.nuvem.ws_aberto()) c.cenario(R"({"tipo":"ws","acao":"fechar","codigo":1006})"); }
  MESSAGE("em 24 h: " << c.nuvem.cont.ws_abrir << " aberturas, " << c.nuvem.cont.lista << " listas, " << c.nuvem.cont.total() << " pedidos");
  CHECK(c.nuvem.cont.lista <= 110);
  CHECK(c.nuvem.cont.total() <= tempos::kTetoDiario + 10);
}
TEST_CASE("P9: o aviso de grupo diz quem falhou") {
  Casa c; REQUIRE(c.pronto());
  c.cenario(R"({"tipo":"comando","comportamento":"erro","aparelho_id":"falso-luz-1"})");
  c.mandar(R"({"v":1,"tipo":"apagar_tudo"})");
  REQUIRE(c.ate([&] { return c.aviso(TipoAviso::GrupoParcial); }, 60000) >= 0);
  std::string j = estado_para_json(c.e());
  CHECK(j.find("\"total\":") != std::string::npos);
  for (auto& a : c.e().avisos) if (a.tipo == TipoAviso::GrupoParcial) CHECK(a.nome == achar_aparelho(c.e().aparelhos, "tuya:falso-luz-1")->nome);
}
