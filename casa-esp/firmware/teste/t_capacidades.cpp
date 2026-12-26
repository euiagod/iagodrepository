// Sensores (só leitura) e luzes: só existe o que o aparelho declarou.
#include "contrato_json.h"
#include "doctest.h"
#include "mundo_falso.h"
#include "tempos.h"
#include "tuya_protocolo.h"
using namespace casa;
namespace {
Erro mandar(PainelFalso& p, const std::string& j) { Intencao i; Erro e = ler_intencao(j, i); return e == Erro::Nenhum ? p.n().executar(i) : e; }
const Aparelho& ap(PainelFalso& p, const char* id) { auto* a = achar_aparelho(p.e().aparelhos, id); REQUIRE(a); return *a; }
std::string na_nuvem(PainelFalso& p, const char* id, const char* cod) {
  for (auto& a : p.nuvem.aps) if (a.id == id) for (auto& [k, v] : a.props) if (k == cod) if (auto* s = std::get_if<std::string>(&v)) return *s;
  return "";
}
void com_sensores(PainelFalso& p) { p.cenario(R"({"tipo":"casa","nome":"sensores"})"); p.avancar(90000); }
std::string sala(PainelFalso& p) { for (auto& c : p.e().comodos) if (c.nome == "Sala") return c.id; p.n().executar([] { Intencao i; i.tipo = Intencao::Tipo::CriarComodo; i.nome = "Sala"; return i; }()); p.avancar(50); return p.e().comodos.back().id; }
const ComodoUi& comodo(PainelFalso& p, const std::string& id) { for (auto& c : p.e().comodos) if (c.id == id) return c; FAIL("sem comodo"); return p.e().comodos[0]; }
}
TEST_CASE("escala e unidade vem do aparelho") {
  CHECK(com_escala(215, 1) == "21,5"); CHECK(com_escala(-5, 1) == "-0,5"); CHECK(com_escala(7, 2) == "0,07"); CHECK(com_escala(22, 0) == "22"); CHECK(com_escala(0, 1) == "0,0");
  RespostaHttp r; r.status = 200;
  std::string j = R"({"success":true,"result":{"model":"{\"services\":[{\"properties\":[{\"code\":\"temp_current\",\"accessMode\":\"ro\",\"typeSpec\":{\"type\":\"value\",\"min\":-400,\"max\":2000,\"scale\":2,\"unit\":\"℉\"}},{\"code\":\"battery_state\",\"accessMode\":\"ro\",\"typeSpec\":{\"type\":\"enum\",\"range\":[\"low\",\"middle\",\"high\"]}},{\"code\":\"humidity_value\",\"accessMode\":\"ro\",\"typeSpec\":{\"type\":\"value\",\"min\":0,\"max\":100,\"scale\":99}},{\"code\":\"temp_value\",\"accessMode\":\"ro\",\"typeSpec\":{\"type\":\"value\",\"min\":0,\"max\":100}}]}]}"}})";
  r.corpo.assign(j.begin(), j.end());
  Aparelho a; a.online = true;
  REQUIRE(tuya::ler_modelo(tuya::ler_envelope(r), a.controles));
  CHECK(leituras(a).empty()); CHECK(eh_sensor(a));  // declara, mas sem valor não se mostra nada
  a.controles[0].confirmado = Valor((int64_t)7012); a.controles[1].confirmado = Valor(std::string("low")); a.controles[2].confirmado = Valor((int64_t)40); a.controles[3].confirmado = Valor((int64_t)50);
  auto l = leituras(a);
  REQUIRE(l.size() == 3);  // o tom do branco não é temperatura ambiente
  CHECK(l[0].texto == "70,12 °F"); CHECK(l[1].texto == "40"); CHECK(l[2].texto == "baixa");
}
TEST_CASE("comodo aponta para um sensor; sem sensor nao ha temperatura") {
  PainelFalso p; com_sensores(p);
  std::string c = sala(p);
  CHECK_FALSE(comodo(p, c).temperatura);  // existe sensor na conta, mas ninguém escolheu
  auto def = [&](const char* id) { return mandar(p, std::string(R"({"v":1,"tipo":"definir_sensor","comodo_id":")") + c + R"(","aparelho_id":")" + id + "\"}"); };
  CHECK(def("tuya:falso-simples") == Erro::ControleDesconhecido); CHECK(def("tuya:nada") == Erro::AparelhoDesconhecido);
  CHECK(mandar(p, R"({"v":1,"tipo":"definir_sensor","comodo_id":"c99","aparelho_id":""})") == Erro::CampoInvalido);
  CHECK(mandar(p, R"({"v":1,"tipo":"definir_sensor","comodo_id":"c1"})") == Erro::CampoInvalido);
  REQUIRE(def("tuya:falso-termometro") == Erro::Nenhum); p.avancar(100);
  REQUIRE(comodo(p, c).temperatura); CHECK(comodo(p, c).temperatura->texto == "21,5 °C"); CHECK(comodo(p, c).umidade->texto == "58%");
  CHECK(comodo(p, c).temperatura->atualizado_ms == 0);  // só lido da nuvem: a hora do sensor não se sabe
  auto ls = leituras(ap(p, "tuya:falso-termometro")); REQUIRE(ls.size() == 3); CHECK(ls[2].texto == "76%");
  CHECK(mandar(p, R"({"v":1,"tipo":"definir","aparelho_id":"tuya:falso-termometro","codigo":"va_temperature","valor":300})") == Erro::ControleDesconhecido);
  p.cenario(R"({"tipo":"mudou_fora","aparelho_id":"falso-termometro","codigo":"va_temperature","valor":-3})"); p.avancar(1000);
  CHECK(comodo(p, c).temperatura->texto == "-0,3 °C"); CHECK(comodo(p, c).temperatura->atualizado_ms > 1700000000000);
  std::string j = estado_para_json(p.e()); CHECK(j.find("\"temperatura\":{\"tipo\":\"temperatura\",\"codigo\":\"va_temperature\",\"texto\":\"-0,3 °C\"") != std::string::npos);
  p.reiniciar(); p.avancar(60000);
  REQUIRE(comodo(p, c).temperatura); CHECK(comodo(p, c).temperatura->texto == "-0,3 °C");  // escala guardada com o modelo
  REQUIRE(def("") == Erro::Nenhum); p.avancar(100); CHECK_FALSE(comodo(p, c).temperatura);
}
TEST_CASE("leitura velha: calada por horas, sem sinal ou sem conexao") {
  PainelFalso p; com_sensores(p);
  auto t = [&] { return leituras(ap(p, "tuya:falso-termometro"))[0]; };
  CHECK_FALSE(t().velha);
  p.avancar(tempos::kLeituraVale - 600000, 250); CHECK_FALSE(t().velha);
  p.avancar(700000, 250); CHECK(t().velha); CHECK(t().texto == "21,5 °C");
  p.cenario(R"({"tipo":"mudou_fora","aparelho_id":"falso-termometro","codigo":"va_temperature","valor":220})"); p.avancar(1000);
  CHECK_FALSE(t().velha); CHECK(t().texto == "22,0 °C");
  p.cenario(R"({"tipo":"aparelho","aparelho_id":"falso-termometro","online":false})"); p.avancar(1000); CHECK(t().velha);
  p.cenario(R"({"tipo":"aparelho","aparelho_id":"falso-termometro","online":true})"); p.avancar(1000); CHECK_FALSE(t().velha);
  p.cenario(R"({"tipo":"rede","internet":false})"); p.avancar(60000); CHECK(t().velha);
}
TEST_CASE("luz: so aparece o que foi declarado") {
  PainelFalso p; com_sensores(p);
  auto s = luz(ap(p, "tuya:falso-simples")); CHECK(s.liga); CHECK_FALSE(s.brilho); CHECK_FALSE(s.branco); CHECK_FALSE(s.cor);
  auto b = luz(ap(p, "tuya:falso-luz-1")); CHECK(b.liga); CHECK(b.brilho); CHECK_FALSE(b.branco); CHECK_FALSE(b.cor);
  auto f = luz(ap(p, "tuya:falso-fita")); CHECK(f.liga); CHECK(f.brilho); CHECK(f.branco); REQUIRE(f.cor);
  Cor c = *cor_atual(*f.cor); CHECK(c.h == 210); CHECK(c.s == 100); CHECK(c.v == 80);
  CHECK(mandar(p, R"({"v":1,"tipo":"definir","aparelho_id":"tuya:falso-simples","codigo":"bright_value","valor":500})") == Erro::ControleDesconhecido);
}
TEST_CASE("cor: vai no formato do aparelho e confirma mesmo com outra grafia") {
  PainelFalso p; com_sensores(p);
  auto cor = [&](const char* v) { return mandar(p, std::string(R"({"v":1,"tipo":"definir","aparelho_id":"tuya:falso-fita","codigo":"colour_data","valor":)") + v + "}"); };
  for (const char* v : {"\"0,100\"", "\"361,1,1\"", "\"1,101,1\"", "\"1,1,0\"", "\"1,1,1x\"", "\"00d203e80320\"", "true", "5"}) CHECK(cor(v) == Erro::ValorForaDaFaixa);
  REQUIRE(cor("\"30,100,80\"") == Erro::Nenhum); p.avancar(3000);
  CHECK(na_nuvem(p, "falso-fita", "colour_data") == "001e03e80320");
  auto* c = achar_controle(ap(p, "tuya:falso-fita"), "colour_data"); CHECK(cor_atual(*c)->h == 30); CHECK_FALSE(c->desejado); CHECK(c->fase == FaseComando::Ocioso);
  int n = p.nuvem.cont.comando;  // tom do branco troca o modo junto; cor volta o modo
  REQUIRE(mandar(p, R"({"v":1,"tipo":"definir","aparelho_id":"tuya:falso-fita","codigo":"temp_value","valor":900})") == Erro::Nenhum); p.avancar(4000);
  CHECK(p.nuvem.cont.comando - n == 2); CHECK(na_nuvem(p, "falso-fita", "work_mode") == "white");
  Controle k; k.codigo = "colour_data"; k.tipo = TipoControle::Cor;
  CHECK_FALSE(escrever_cor(k, {1, 1, 1}));  // nunca respondeu: formato desconhecido
  k.confirmado = Valor(std::string("ff0000001e6464")); CHECK_FALSE(cor_atual(k)); CHECK_FALSE(escrever_cor(k, {1, 1, 1}));
  k.confirmado = Valor(std::string(R"({"h":10,"s":255,"v":128})")); CHECK(cor_atual(k)->v == 50); CHECK(*escrever_cor(k, {200, 50, 100}) == R"({"h":200,"s":127,"v":255})");
  CHECK(mesmo_valor(&k, Valor(std::string(R"({"v":255,"s":127,"h":200})")), Valor(std::string(R"({"h":200,"s":127,"v":255})"))));
  k.codigo = "colour_data_v2"; CHECK(cor_atual(k)->s == 26);
  k.confirmado = Valor(std::string(R"({"h":10.5,"s":"x"})")); CHECK_FALSE(cor_atual(k));
}
TEST_CASE("sensor e fita chegam ao segundo painel") {
  OpcoesPainel o; o.papel = "principal"; PainelFalso p(o); com_sensores(p);
  std::string c = sala(p);
  mandar(p, std::string(R"({"v":1,"tipo":"definir_sensor","comodo_id":")") + c + R"(","aparelho_id":"tuya:falso-termometro"})"); p.avancar(100);
  JsonDocument d; por(d.to<JsonObject>(), ap(p, "tuya:falso-termometro")); Aparelho a; REQUIRE(ler(d.as<JsonObjectConst>(), a));
  CHECK(leituras(a)[0].texto == "21,5 °C"); CHECK(luz(a).liga == nullptr);
  JsonDocument k; por(k.to<JsonObject>(), comodo(p, c)); ComodoUi u; ler(k.as<JsonObjectConst>(), u); CHECK(u.sensor_id == "tuya:falso-termometro");
}
