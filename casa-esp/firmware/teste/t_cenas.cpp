// Cenas por cômodo: só o que cada luz declara, falha dita, sem pedido à toa.
#include <ArduinoJson.h>
#include <algorithm>
#include "capacidades.h"
#include "contrato_json.h"
#include "doctest.h"
#include "mundo_falso.h"
using namespace casa;
namespace {
struct Casa : PainelFalso {
  explicit Casa(OpcoesPainel o = {}) : PainelFalso(o) {}
  Erro mandar(const std::string& j) { Intencao i; Erro r = ler_intencao(j, i); return r == Erro::Nenhum ? n().executar(i) : r; }
  Erro cena(const char* c, const std::string& comodo = "c1") { return mandar(R"({"v":1,"tipo":"aplicar_cena","comodo_id":")" + comodo + R"(","cena":")" + c + "\"}"); }
  const Aparelho& ap(const char* id) { return *achar_aparelho(e().aparelhos, std::string("tuya:") + id); }
  Valor v(const char* id, const char* cod) { return achar_controle(ap(id), cod)->confirmado.value_or(Valor(std::string("?"))); }
  int pct(const char* id, const char* cod) { auto* c = achar_controle(ap(id), cod); return para_pct(*c, std::get<int64_t>(*c->confirmado)); }
  const Aviso* parcial() { for (auto& a : e().avisos) if (a.tipo == TipoAviso::GrupoParcial) return &a; return nullptr; }
  SituacaoCena esta(Cena c) { return situacao_cena(e().aparelhos, "c1", c); }
};
}
TEST_CASE("cena: cada luz recebe so o que declara, sem repetir pedido") {
  Casa c; c.cenario(R"({"tipo":"casa","nome":"sensores"})"); c.avancar(60000);
  int n = c.nuvem.cont.comando;
  CHECK(c.cena("cinema") == Erro::Nenhum); c.avancar(100);
  CHECK(c.esta(Cena::Cinema) == SituacaoCena::Indo);
  c.avancar(15000);
  CHECK(c.esta(Cena::Cinema) == SituacaoCena::Sim); CHECK(c.esta(Cena::Claro) == SituacaoCena::Nao); CHECK_FALSE(c.parcial());
  for (auto* id : {"falso-luz-1", "falso-luz-2", "falso-fita"}) { CHECK(c.v(id, "switch_led") == Valor(true)); CHECK(c.pct(id, "bright_value") == 15); }
  CHECK(c.v("falso-fita", "work_mode") == Valor(std::string("white"))); CHECK(c.v("falso-fita", "temp_value") == Valor(int64_t{0}));
  CHECK(c.v("falso-tomada-1", "switch_1") == Valor(true));  // tomada não é luz
  int usados = c.nuvem.cont.comando - n; MESSAGE("cinema na sala: " << usados << " comandos"); CHECK(usados <= 10);
  n = c.nuvem.cont.comando; CHECK(c.cena("cinema") == Erro::Nenhum); c.avancar(5000);
  CHECK(c.nuvem.cont.comando == n);  // já está assim
}
TEST_CASE("cena: luz sem brilho acende em Claro e apaga em Cinema e Noite") {
  Casa c; c.cenario(R"({"tipo":"casa","nome":"sensores"})"); c.avancar(60000);
  std::string cozinha = c.ap("falso-simples").comodo_id;
  CHECK(c.cena("claro", cozinha) == Erro::Nenhum); c.avancar(8000); CHECK(c.v("falso-simples", "switch_led") == Valor(true));
  CHECK(c.cena("noite", cozinha) == Erro::Nenhum); c.avancar(8000); CHECK(c.v("falso-simples", "switch_led") == Valor(false));
  Aparelho a = c.ap("falso-simples"); a.fora_do_apagar_tudo = true; CHECK(plano_cena(a, Cena::Noite).empty());  // quem não se apaga em grupo, não se apaga
}
TEST_CASE("cena: luz que so tem cor usa cor quente no formato dela") {
  Aparelho a; a.controles.resize(2); a.principal = "switch_led";
  a.controles[0].codigo = "switch_led"; a.controles[0].tipo = TipoControle::Liga;
  a.controles[1].codigo = "colour_data"; a.controles[1].tipo = TipoControle::Cor; a.controles[1].confirmado = Valor(std::string("00d203e80320"));
  auto p = plano_cena(a, Cena::Cinema);
  REQUIRE(p.size() == 2); auto k = ler_cor(a.controles[1], p[1].valor); REQUIRE(k.has_value()); CHECK(k->h == 30); CHECK(k->v == 15);
  a.controles[1].confirmado = Valor(std::string("???")); CHECK(plano_cena(a, Cena::Cinema).size() <= 1);  // formato desconhecido: não arrisca
}
TEST_CASE("cena: falha e luz sem sinal sao ditas pelo nome") {
  Casa c; c.avancar(40000);
  c.cenario(R"({"tipo":"comando","comportamento":"erro","aparelho_id":"falso-luz-2"})");
  CHECK(c.cena("noite") == Erro::Nenhum); c.avancar(4000);
  REQUIRE(c.parcial()); CHECK(c.parcial()->cena == Cena::Noite); CHECK(c.parcial()->ok == 1); CHECK(c.parcial()->total == 2); CHECK(c.parcial()->nome == "Abajur");
  CHECK(estado_para_json(c.e()).find("\"cena\":\"noite\"") != std::string::npos);
  c.cenario(R"({"tipo":"comando","comportamento":"normal"})"); c.avancar(20000); CHECK_FALSE(c.parcial());
  c.cenario(R"({"tipo":"aparelho","aparelho_id":"falso-luz-1","online":false})"); c.avancar(500);
  CHECK(c.cena("claro") == Erro::Nenhum); c.avancar(6000);
  REQUIRE(c.parcial()); CHECK(c.parcial()->nome == "Luz da sala"); CHECK(c.pct("falso-luz-2", "bright_value") == 100);
}
TEST_CASE("cena: a ultima escolhida vale, e pedidos ruins sao recusados") {
  Casa c; c.avancar(40000);
  c.cena("claro"); c.avancar(300); c.cena("noite"); c.avancar(20000);
  CHECK(c.esta(Cena::Noite) == SituacaoCena::Sim); CHECK_FALSE(c.parcial());
  CHECK(c.cena("festa") == Erro::CampoInvalido); CHECK(c.cena("claro", "c99") == Erro::CampoInvalido);
  c.cenario(R"({"tipo":"rede","wifi":false})"); c.avancar(3000);
  int n = c.nuvem.cont.comando; CHECK(c.cena("claro") != Erro::Nenhum); CHECK(c.nuvem.cont.comando == n);
}
TEST_CASE("cena: o segundo painel pede ao principal") {
  OpcoesPainel a, b; a.papel = "principal"; b.id = "p2"; b.papel = "secundario"; b.semente = 7;
  Casa p(a), s(b);
  auto anda = [&](Ms m) { for (Ms i = 0; i < m; i += 20) { p.passo(20); s.passo(20); PainelFalso::trocar({&p, &s}); } };
  anda(40000); CHECK(s.cena("noite") == Erro::Nenhum); anda(9000);
  CHECK(s.esta(Cena::Noite) == SituacaoCena::Sim); CHECK(s.nuvem.cont.comando == 0);
}
