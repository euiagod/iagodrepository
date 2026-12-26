// O núcleo inteiro contra a nuvem falsa. Os números T vêm do doc 03, seção 8.1.
#include <algorithm>
#include "contrato_json.h"
#include "doctest.h"
#include "mundo_falso.h"
#include "registro.h"
using namespace casa;

namespace {
struct Casa : PainelFalso {
  explicit Casa(OpcoesPainel o = {}) : PainelFalso(o) {}
  const Aparelho& ap(const std::string& id) { auto* a = achar_aparelho(e().aparelhos, "tuya:" + id); REQUIRE(a); return *a; }
  const Controle& ct(const std::string& id, const std::string& c) { auto* x = achar_controle(ap(id), c); REQUIRE(x); return *x; }
  Erro mandar(const std::string& j) { Intencao i; Erro r = ler_intencao(j, i); return r == Erro::Nenhum ? n().executar(i) : r; }
  Erro luz(const std::string& id, bool v, const std::string& cod = "switch_led") {
    return mandar(R"({"v":1,"tipo":"definir","aparelho_id":"tuya:)" + id + R"(","codigo":")" + cod + R"(","valor":)" + (v ? "true}" : "false}"));
  }
  template <class F> Ms ate(F f, Ms max) {  // quanto demorou; -1 se não aconteceu
    Ms ini = t;
    while (t - ini <= max) { if (f()) return t - ini; passo(20); }
    return -1;
  }
  bool pronto() { return ate([&] { return e().conexao.estado == EstadoConexao::Pronto && n().estado().conexao.pedidos_hoje >= 1 && nuvem.cont.detalhe >= (int)nuvem.aps.size() - 1; }, 90000) >= 0; }
  bool aviso(TipoAviso a) { return std::any_of(e().avisos.begin(), e().avisos.end(), [&](auto& x) { return x.tipo == a; }); }
  void zera() { nuvem.cont = {}; nuvem.diario.clear(); }
};
const Valor V(true), F(false);
}  // namespace

TEST_CASE("T1 T2: do desconhecido ao estado real em ate 15 s") {
  Casa c;
  CHECK(c.e().comodos.size() == 3);
  while (c.nuvem.cont.detalhe == 0) {
    for (auto& a : c.e().aparelhos) for (auto& k : a.controles) CHECK_FALSE(k.confirmado.has_value());
    c.passo(20);
  }
  Ms d = c.ate([&] { return c.e().comodos[0].ligados == 2 && c.e().comodos[1].ligados == 1 && c.e().comodos[2].ligados == 1 &&
                       c.e().comodos[0].desconhecidos + c.e().comodos[1].desconhecidos + c.e().comodos[2].desconhecidos == 0; }, 15000);
  CHECK(d >= 0);
  CHECK(c.t <= 15000);
  // WebSocket abre antes das leituras (6.1)
  CHECK(c.nuvem.cont.ws_abrir == 1);
}
TEST_CASE("segunda vez ligado: os modelos vem do cofre") {
  Casa c; REQUIRE(c.pronto());
  CHECK(c.nuvem.cont.modelo == 7);  // o espelho está oculto
  c.reiniciar(); c.zera();
  CHECK_FALSE(c.ap("falso-luz-1").controles.empty());  // já na primeira tela
  CHECK_FALSE(c.ct("falso-luz-1", "switch_led").confirmado.has_value());
  REQUIRE(c.pronto());
  CHECK(c.nuvem.cont.modelo == 0);
}
TEST_CASE("T3 T5 T6: casas vazia, estranha e com outros nomes") {
  Casa c;
  c.cenario(R"({"tipo":"casa","nome":"vazia"})"); c.avancar(60000);
  CHECK(c.e().aparelhos.empty());
  CHECK(c.e().conexao.estado == EstadoConexao::Pronto);
  c.cenario(R"({"tipo":"casa","nome":"estranha"})"); c.avancar(60000);
  CHECK(c.ap("falso-sensor").principal.empty());
  CHECK_FALSE(c.ap("falso-sensor").carregando);
  CHECK(c.ap("falso-dps").controles.empty());
  CHECK(c.ap("falso-dps").nome == "Só raw");
  CHECK_FALSE(c.ap("falso-fantasma").online);
  CHECK(c.nuvem.cont.lista <= 3);  // o fantasma não vira laço
  CHECK(c.luz("falso-luz-1", false) == Erro::Nenhum);
  c.cenario(R"({"tipo":"casa","nome":"padrao","nomes":{"falso-luz-1":"Lustre","Sala":"Varanda"}})"); c.avancar(20000);
  CHECK(c.ap("falso-luz-1").nome == "Lustre");
  CHECK(c.e().comodos[0].nome == "Varanda");
}

TEST_CASE("T7 T14: ligando ate confirmar; mudanca de fora aparece") {
  Casa c; REQUIRE(c.pronto());
  CHECK(c.luz("falso-luz-2", true) == Erro::Nenhum);
  CHECK(c.ct("falso-luz-2", "switch_led").desejado == V);
  CHECK(c.ct("falso-luz-2", "switch_led").confirmado == F);
  CHECK(c.ate([&] { return c.ct("falso-luz-2", "switch_led").confirmado == V; }, 2000) >= 0);
  CHECK(c.ct("falso-luz-2", "switch_led").fase == FaseComando::Ocioso);
  c.cenario(R"({"tipo":"mudou_fora","aparelho_id":"tuya:falso-luz-2","codigo":"switch_led","valor":false})"); c.avancar(100);
  CHECK(c.ct("falso-luz-2", "switch_led").confirmado == F);
}
TEST_CASE("T8: aceita mas nao executa") {
  Casa c; REQUIRE(c.pronto());
  c.cenario(R"({"tipo":"comando","comportamento":"aceita_mas_nao_executa"})"); c.luz("falso-luz-2", true);
  Ms d = c.ate([&] { CHECK(c.ct("falso-luz-2", "switch_led").confirmado == F); return c.ct("falso-luz-2", "switch_led").fase == FaseComando::SemConfirmacao; }, 8000);
  CHECK(d >= 0);
}
TEST_CASE("T9 T10: erro volta; executa sem responder termina ligada pelo detail") {
  Casa c; REQUIRE(c.pronto());
  c.cenario(R"({"tipo":"comando","comportamento":"erro"})"); c.luz("falso-luz-2", true);
  CHECK(c.ate([&] { return c.ct("falso-luz-2", "switch_led").fase == FaseComando::Falhou; }, 5000) >= 0);
  CHECK(c.ct("falso-luz-2", "switch_led").confirmado == F);
  c.avancar(6000);
  c.cenario(R"({"tipo":"comando","comportamento":"executa_sem_responder"})"); c.zera(); c.luz("falso-luz-2", true);
  CHECK(c.ate([&] { return c.ct("falso-luz-2", "switch_led").confirmado == V; }, 15000) >= 0);
  CHECK(c.ct("falso-luz-2", "switch_led").fase == FaseComando::Ocioso);
  CHECK(c.nuvem.cont.detalhe >= 1);
}
TEST_CASE("T11 T13 T15: rajada, duas teclas, sem sinal, valores ruins") {
  Casa c; REQUIRE(c.pronto()); c.zera();
  for (bool v : {true, false, true, false, true}) c.luz("falso-luz-2", v);
  c.avancar(10000);
  CHECK(c.ct("falso-luz-2", "switch_led").confirmado == V);
  CHECK(c.nuvem.cont.comando <= 2);
  c.luz("falso-duplo", true, "switch_2"); c.avancar(3000);
  CHECK(c.ct("falso-duplo", "switch_1").confirmado == V);
  CHECK(c.ct("falso-duplo", "switch_2").confirmado == V);
  c.luz("falso-duplo", false, "switch_1"); c.avancar(3000);
  CHECK(c.ct("falso-duplo", "switch_1").confirmado == F);
  CHECK(c.ct("falso-duplo", "switch_2").confirmado == V);
  c.zera();
  c.cenario(R"({"tipo":"aparelho","aparelho_id":"tuya:falso-luz-1","online":false})"); c.avancar(100);
  CHECK(c.luz("falso-luz-1", true) == Erro::AparelhoSemSinal);
  auto def = [&](const char* cod, const char* v) { return c.mandar(std::string(R"({"v":1,"tipo":"definir","aparelho_id":"tuya:falso-luz-2","codigo":")") + cod + R"(","valor":)" + v + "}"); };
  CHECK(def("bright_value", "5000") == Erro::ValorForaDaFaixa);
  CHECK(def("bright_value", "true") == Erro::ValorForaDaFaixa);
  CHECK(def("work_mode", "\"explodir\"") == Erro::ValorForaDaFaixa);
  CHECK(def("do_not_disturb", "true") == Erro::ControleDesconhecido);
  CHECK(def("nada", "true") == Erro::ControleDesconhecido);
  c.avancar(3000);
  CHECK(c.nuvem.cont.comando == 0);
  CHECK(def("bright_value", "700") == Erro::Nenhum); c.avancar(3000);
  CHECK(c.ct("falso-luz-2", "bright_value").confirmado == Valor((int64_t)700));
}
TEST_CASE("T16: apagar tudo com excecao e falha parcial") {
  Casa c; REQUIRE(c.pronto());
  c.mandar(R"({"v":1,"tipo":"organizar","aparelho_id":"tuya:falso-tomada-1","fora_do_apagar_tudo":true})");
  CHECK(apagaveis(c.e().aparelhos, std::nullopt).size() == 3);
  CHECK(apagaveis(c.e().aparelhos, std::string("c1")).size() == 1);
  c.cenario(R"({"tipo":"comando","comportamento":"erro","aparelho_id":"tuya:falso-luz-3"})"); c.zera();
  CHECK(c.mandar(R"({"v":1,"tipo":"apagar_tudo","comodo_id":null})") == Erro::Nenhum);
  REQUIRE(c.ate([&] { return c.aviso(TipoAviso::GrupoParcial); }, 10000) >= 0);
  auto a = std::find_if(c.e().avisos.begin(), c.e().avisos.end(), [](auto& x) { return x.tipo == TipoAviso::GrupoParcial; });
  CHECK(a->ok == 2); CHECK(a->total == 3);
  CHECK(c.ct("falso-tomada-1", "switch_1").confirmado == V);
  CHECK(c.nuvem.cont.comando == 3);
  Ms ult = -1000;
  for (auto& [t, r] : c.nuvem.diario) if (r == "comando") { CHECK(t - ult >= 500); ult = t; }
  c.avancar(9000); CHECK_FALSE(c.aviso(TipoAviso::GrupoParcial));
}

TEST_CASE("T17: sem internet avisa, recusa, e volta sozinho") {
  Casa c; REQUIRE(c.pronto()); c.avancar(60000);
  c.cenario(R"({"tipo":"rede","internet":false})");
  CHECK(c.ate([&] { return c.aviso(TipoAviso::SemInternet); }, 40000) >= 0);
  CHECK(c.ap("falso-luz-1").desatualizado);
  CHECK(c.luz("falso-luz-1", false) == Erro::SemConexao);
  c.avancar(120000); c.nuvem.aps[0].props[0].second = Valor(false);  // mudou enquanto estava fora
  c.cenario(R"({"tipo":"rede","internet":true})");
  CHECK(c.ate([&] { return c.e().conexao.estado == EstadoConexao::Pronto && c.ct("falso-luz-1", "switch_led").confirmado == F; }, 150000) >= 0);
  CHECK_FALSE(c.ap("falso-luz-1").desatualizado);
  CHECK(c.aviso(TipoAviso::FicouSemConexao));
}
TEST_CASE("sem wifi: estados do doc 03 e volta") {
  Casa c; REQUIRE(c.pronto());
  c.cenario(R"({"tipo":"rede","wifi":false})"); c.passo(20);
  CHECK(c.e().conexao.estado == EstadoConexao::ConectandoWifi);
  CHECK(c.luz("falso-luz-1", false) == Erro::SemConexao);
  c.avancar(21000);
  CHECK(c.e().conexao.estado == EstadoConexao::SemWifi);
  CHECK(c.aviso(TipoAviso::SemWifi));
  c.cenario(R"({"tipo":"rede","wifi":true})");
  CHECK(c.ate([&] { return c.e().conexao.estado == EstadoConexao::Pronto; }, 130000) >= 0);
}
TEST_CASE("T18: 1006 reconecta com espera crescente e rele") {
  Casa c; REQUIRE(c.pronto()); c.avancar(70000); c.zera();
  c.cenario(R"({"tipo":"ws","acao":"fechar","codigo":1006})");
  CHECK(c.ate([&] { return c.nuvem.ws_aberto(); }, 3000) >= 0);
  c.avancar(20000);
  CHECK(c.nuvem.cont.detalhe >= 7);
  // servidor de avisos que sempre derruba: os intervalos crescem
  std::vector<Ms> q; int antes = c.nuvem.cont.ws_abrir;
  for (Ms f = c.t + 300000; c.t < f;) { c.passo(20); if (c.nuvem.cont.ws_abrir != antes) { antes = c.nuvem.cont.ws_abrir; q.push_back(c.t); } if (c.nuvem.ws_aberto()) c.cenario(R"({"tipo":"ws","acao":"fechar","codigo":1006})"); }
  REQUIRE(q.size() >= 5);
  CHECK(q.size() < 14);
  CHECK(q[4] - q[3] > q[2] - q[1]);
}
TEST_CASE("T19: chave invalida em duas chamadas, sem insistir") {
  Casa c; c.nuvem.cenario([] { static JsonDocument d; deserializeJson(d, R"({"tipo":"chave","situacao":"invalida"})"); return d.as<JsonObjectConst>(); }());
  CHECK(c.ate([&] { return c.e().conexao.estado == EstadoConexao::ChaveInvalida; }, 15000) >= 0);
  CHECK(c.nuvem.cont.total() == 2);
  CHECK(c.nuvem.cont.ws_abrir == 0);
  c.avancar(5 * 3600 * 1000, 500);
  CHECK(c.nuvem.cont.total() == 2);
  CHECK(c.luz("falso-luz-1", false) != Erro::Nenhum);
  c.cenario(R"({"tipo":"chave","situacao":"valida"})");
  c.mandar(R"({"v":1,"tipo":"tentar_de_novo"})");
  CHECK(c.ate([&] { return c.e().conexao.estado == EstadoConexao::Pronto; }, 60000) >= 0);
}
TEST_CASE("chave cancelada com tudo funcionando") {
  Casa c; REQUIRE(c.pronto());
  c.cenario(R"({"tipo":"chave","situacao":"invalida"})");
  CHECK(c.ate([&] { return c.e().conexao.estado == EstadoConexao::ChaveInvalida; }, 10000) >= 0);
}
TEST_CASE("T20: 1008 com REST ok nao e chave vencida") {
  Casa c; REQUIRE(c.pronto()); c.avancar(60000);
  c.cenario(R"({"tipo":"ws","acao":"recusar_1008"})");
  CHECK(c.ate([&] { return c.aviso(TipoAviso::SemTempoReal); }, 15000) >= 0);
  int abriu = c.nuvem.cont.ws_abrir;
  for (Ms f = c.t + 1700000; c.t < f;) { c.passo(100); REQUIRE(c.e().conexao.estado == EstadoConexao::SemTempoReal); }
  CHECK(c.nuvem.cont.ws_abrir == abriu);  // fatal: só a cada 30 min
  CHECK(c.luz("falso-luz-2", true) == Erro::Nenhum);
  CHECK(c.ate([&] { return c.ct("falso-luz-2", "switch_led").confirmado == V; }, 6000) >= 0);  // pelo detail
  c.cenario(R"({"tipo":"ws","acao":"abrir"})"); c.mandar(R"({"v":1,"tipo":"tentar_de_novo"})");
  CHECK(c.ate([&] { return c.e().conexao.estado == EstadoConexao::Pronto; }, 60000) >= 0);
}
TEST_CASE("T21: regiao desconhecida nao envia nada") {
  Casa c; c.cenario(R"({"tipo":"chave","situacao":"regiao_desconhecida"})"); c.zera(); c.avancar(120000);
  CHECK(c.e().conexao.estado == EstadoConexao::RegiaoDesconhecida);
  CHECK(c.nuvem.cont.total() == 0);
  CHECK(c.nuvem.cont.ws_abrir == 0);
}
TEST_CASE("T22: limite com Retry-After 30") {
  Casa c; REQUIRE(c.pronto());
  c.cenario(R"({"tipo":"limite","retry_after_s":30})"); c.luz("falso-luz-2", true); c.avancar(500);
  CHECK(c.e().conexao.estado == EstadoConexao::Limitado);
  CHECK(c.e().conexao.nova_tentativa_s.value_or(0) >= 28);
  CHECK(c.ct("falso-luz-2", "switch_led").fase == FaseComando::Falhou);
  CHECK(c.luz("falso-luz-2", true) == Erro::Limitado);
  Ms ini = c.t; c.zera(); c.avancar(29000);
  CHECK(c.nuvem.cont.total() == 0);
  c.avancar(40000);
  CHECK(c.nuvem.cont.total() > 0);
  CHECK(c.nuvem.diario[0].first - ini >= 29000);
  CHECK(c.e().conexao.estado == EstadoConexao::Pronto);
}
TEST_CASE("T23: 24 h parado gasta pouco") {
  Casa c; c.avancar(60000); c.avancar(86400000 - 60000, 250);
  MESSAGE("pedidos em 24 h: " << c.nuvem.cont.total());
  CHECK(c.nuvem.cont.total() < 100);
  Casa d; d.cenario(R"({"tipo":"ws","acao":"recusar_1008"})"); d.avancar(86400000, 250);
  MESSAGE("pedidos em 24 h sem avisos ao vivo: " << d.nuvem.cont.total());
  CHECK(d.nuvem.cont.total() < 500);
}

TEST_CASE("T24 T25: toca na hora; foto com ACCEPTED e READY, inteira") {
  for (const char* st : {"ACCEPTED", "READY"}) {
    Casa c; REQUIRE(c.pronto());
    c.cenario(std::string(R"({"tipo":"foto","comportamento":"pronta_apos_ms","ms":5000,"status":")") + st + "\"}");
    c.cenario(R"({"tipo":"tocar","via":"direto"})");
    CHECK(c.ate([&] { return c.e().campainha.toque.has_value(); }, 300) >= 0);
    CHECK(c.sons == 1);
    CHECK(c.brilho >= 80);
    REQUIRE(c.ate([&] { return c.e().campainha.toque->foto.estado == EstadoFoto::Pronta; }, 12000) >= 0);
    auto f = c.e().campainha.toque->foto;
    CHECK(f.largura == 352); CHECK(f.altura == 264);
    auto img = c.n().foto(c.e().campainha.toque->id);
    REQUIRE(img);
    // marcas claras nos quatro cantos = nada cortado
    auto px = [&](int x, int y) { return img->pixels[(size_t)y * 352 + x]; };
    for (auto [x, y] : {std::pair{20, 9}, {331, 9}, {20, 254}, {331, 254}}) { CHECK((px(x, y) >> 11) > 26); CHECK((px(x, y) & 31) > 26); }
    // céu azulado e sol amarelo = cores na ordem certa
    CHECK((px(308, 38) >> 11) > 28); CHECK((px(308, 38) & 31) < 18);
    CHECK((px(100, 40) & 31) > (px(100, 40) >> 11));
    CHECK_FALSE(c.nuvem.foto_com_chave);
  }
}
TEST_CASE("T26 T27 T28: cada motivo de falta de foto") {
  struct { const char* modo; MotivoSemFoto m; } casos[] = {{"nunca", MotivoSemFoto::TempoEsgotado}, {"url_vazia", MotivoSemFoto::ErroBaixar},
      {"recusada", MotivoSemFoto::Recusada}, {"erro_baixar", MotivoSemFoto::ErroBaixar}, {"progressivo", MotivoSemFoto::FormatoNaoSuportado}};
  for (auto& k : casos) {
    CAPTURE(k.modo);
    Casa c; REQUIRE(c.pronto()); c.zera();
    c.cenario(std::string(R"({"tipo":"foto","comportamento":")") + k.modo + R"(","ms":3000})"); c.cenario(R"({"tipo":"tocar","via":"direto"})");
    c.avancar(200); std::string id = c.e().campainha.toque->id;
    REQUIRE(c.ate([&] { auto t = c.e().campainha.toque; return t && t->foto.estado == EstadoFoto::Indisponivel; }, 59000) >= 0);
    CHECK(c.e().campainha.toque->foto.motivo == k.m);
    CHECK(c.nuvem.cont.alocar == 1);
    CHECK(c.nuvem.cont.resolver <= 18);
    if (!strcmp(k.modo, "nunca")) CHECK(c.nuvem.cont.resolver == 18);
  }
  Casa c; REQUIRE(c.pronto()); c.zera();
  c.mandar(R"({"v":1,"tipo":"permitir_foto","permitir":false})"); c.cenario(R"({"tipo":"tocar","via":"direto"})"); c.avancar(5000);
  CHECK(c.e().campainha.toque->foto.motivo == MotivoSemFoto::SemConsentimento);
  CHECK(c.nuvem.cont.alocar == 0);
}
TEST_CASE("T29 T30 T33: espelho so muda a configuracao; repeticao; luz nao toca") {
  Casa c; REQUIRE(c.pronto());
  c.cenario(R"({"tipo":"tocar","via":"espelho"})"); c.avancar(1000);
  CHECK_FALSE(c.e().campainha.toque.has_value());
  CHECK(c.mandar(R"({"v":1,"tipo":"salvar_regra_toque","aparelho_id":"tuya:falso-espelho","codigo":"switch_1","comparacao":"subiu","alvo":null})") == Erro::Nenhum);
  c.avancar(10000);
  c.cenario(R"({"tipo":"tocar","via":"espelho"})"); c.avancar(400);
  REQUIRE(c.e().campainha.toque.has_value());
  c.avancar(5000); c.cenario(R"({"tipo":"tocar","via":"espelho"})"); c.avancar(400);
  CHECK(c.e().campainha.toque->repeticoes == 1);
  c.avancar(20000); c.cenario(R"({"tipo":"tocar","via":"espelho"})"); c.avancar(400);
  CHECK(c.e().campainha.toque->repeticoes == 2);
  c.avancar(120000); CHECK_FALSE(c.e().campainha.toque.has_value());
  c.luz("falso-luz-1", false); c.avancar(3000); c.luz("falso-luz-1", true); c.avancar(3000);
  CHECK_FALSE(c.e().campainha.toque.has_value());
}
TEST_CASE("T31 T34 T35: silenciar, fechar, horario silencioso, historico") {
  Casa c; REQUIRE(c.pronto());
  c.cenario(R"({"tipo":"tocar","via":"direto"})"); c.avancar(500);
  std::string id = c.e().campainha.toque->id;
  CHECK(c.mandar(R"({"v":1,"tipo":"silenciar","toque_id":")" + id + "\"}") == Erro::Nenhum);
  CHECK_FALSE(c.tocando);
  CHECK_FALSE(c.e().campainha.toque->som);
  int s = c.sons; c.avancar(6000); CHECK(c.sons == s);
  c.mandar(R"({"v":1,"tipo":"fechar_toque","toque_id":")" + id + "\"}");
  CHECK_FALSE(c.e().campainha.toque.has_value());
  c.avancar(10000);
  REQUIRE(c.e().historico.size() == 1);
  CHECK(c.e().historico[0].foto.estado == EstadoFoto::Pronta);  // fechar não cancela a foto
  c.mandar(R"({"v":1,"tipo":"definir_silencio","ativo":true,"de":"13:00","ate":"15:00"})"); s = c.sons;
  c.cenario(R"({"tipo":"tocar","via":"direto"})"); c.avancar(500);
  CHECK(c.e().campainha.toque.has_value());
  CHECK(c.sons == s);
  CHECK(c.brilho == 20);
  c.mandar(R"({"v":1,"tipo":"definir_silencio","ativo":true,"de":"22:00","ate":"07:00"})");
  for (int i = 0; i < 6; ++i) { c.avancar(100000); c.cenario(R"({"tipo":"tocar","via":"direto"})"); }
  CHECK(c.sons > s);
  c.avancar(100000);
  CHECK(c.e().historico.size() == 5);
}
TEST_CASE("T32: aprender de ponta a ponta") {
  Casa c; REQUIRE(c.pronto());
  c.mandar(R"({"v":1,"tipo":"aprender_campainha","acao":"comecar"})");
  for (int i = 0; i < 3; ++i) {
    REQUIRE(c.ate([&] { auto& a = c.e().campainha.aprendizado; return a && a->fase == FaseAprendizado::Aperte; }, 20000) >= 0);
    c.cenario(R"({"tipo":"tocar","via":"espelho"})"); c.avancar(4500);
  }
  REQUIRE(c.ate([&] { return c.e().campainha.aprendizado->fase == FaseAprendizado::Escolher; }, 10000) >= 0);
  auto k = c.e().campainha.aprendizado->candidatos;
  REQUIRE(k.size() == 1);
  CHECK(k[0].aparelho_id == "tuya:falso-espelho");
  CHECK(k[0].comparacao == Comparacao::Subiu);
  CHECK_FALSE(c.e().campainha.toque.has_value());
  c.mandar(R"({"v":1,"tipo":"aprender_campainha","acao":"comecar"})");
  CHECK(c.ate([&] { return c.e().campainha.aprendizado->fase == FaseAprendizado::NadaChegou; }, 60000) >= 0);
}
TEST_CASE("T47: sem hora a campainha ainda funciona") {
  Casa c; c.hora_conhecida = false; c.reiniciar();
  CHECK(c.ate([&] { return c.e().conexao.estado == EstadoConexao::Pronto; }, 120000) >= 0);
  CHECK(c.e().hora_ms == 0);
  c.cenario(R"({"tipo":"tocar","via":"direto"})"); c.avancar(300);
  REQUIRE(c.e().campainha.toque.has_value());
  CHECK(c.e().campainha.toque->quando_ms == 0);
  c.avancar(3000); CHECK(c.e().campainha.toque->ha_s == 3);
}

TEST_CASE("T48: portal, cada resultado e o caminho certo") {
  OpcoesPainel o; o.configurado = false;
  Casa c(o);
  c.avancar(100);
  CHECK(c.e().configuracao);
  REQUIRE(c.e().portal);
  CHECK(c.e().portal->senha.size() == 10);
  CHECK(c.portal_aberto);
  c.cenario(R"({"tipo":"portal_enviar","resultado":"regiao_desconhecida"})"); c.avancar(100);
  CHECK(c.e().portal->passo == PassoPortal::RegiaoDesconhecida);
  CHECK(c.nuvem.cont.total() == 0);
  CHECK(c.cofre["chave"].empty());
  c.cenario(R"({"tipo":"portal_enviar","resultado":"senha_wifi_errada"})"); c.avancar(100);
  CHECK(c.e().portal->passo == PassoPortal::Testando);
  c.avancar(2000); CHECK(c.e().portal->passo == PassoPortal::SenhaWifiErrada);
  c.cenario(R"({"tipo":"portal_enviar","resultado":"chave_recusada"})"); c.avancar(20000);
  CHECK(c.e().portal->passo == PassoPortal::ChaveRecusada);
  c.cenario(R"({"tipo":"portal_enviar","resultado":"ok"})"); c.avancar(3000);
  CHECK(c.e().portal->passo == PassoPortal::Pronto);
  CHECK(c.e().portal->encontrados == 8);
  c.avancar(5000);
  CHECK_FALSE(c.e().portal.has_value());
  CHECK_FALSE(c.e().configuracao);
  CHECK(c.e().aparelhos.size() == 8);
}
TEST_CASE("portal: trocar chave e desistir devolve a configuracao antiga") {
  Casa c; REQUIRE(c.pronto());
  c.mandar(R"({"v":1,"tipo":"abrir_portal"})");
  c.senha_wifi_errada = true;
  c.n().ao_portal({"Outra rede", "x", "sk-AZoutrachave", "", ""}); c.avancar(2000);
  CHECK(c.e().portal->passo == PassoPortal::SenhaWifiErrada);
  c.senha_wifi_errada = false;
  c.mandar(R"({"v":1,"tipo":"fechar_portal"})");
  CHECK(c.cofre["chave"] == kChaveFalsa);
  CHECK(c.cofre["wifi_ssid"] == "Casa falsa");
  CHECK(c.ate([&] { return c.e().conexao.estado == EstadoConexao::Pronto; }, 90000) >= 0);
}
TEST_CASE("portal expira em 10 min; apagar configuracao limpa tudo") {
  OpcoesPainel o; o.configurado = false;
  Casa c(o); c.avancar(601000, 100);
  CHECK_FALSE(c.portal_aberto);
  CHECK(c.e().configuracao);
  Casa d; REQUIRE(d.pronto());
  d.mandar(R"({"v":1,"tipo":"apagar_configuracao"})"); d.avancar(100);
  CHECK(d.cofre["chave"].empty());
  CHECK(d.cofre["wifi_senha"].empty());
  CHECK(d.e().configuracao);
  CHECK(d.portal_aberto);
  CHECK(d.e().aparelhos.empty());
}

TEST_CASE("comodos: criar, renomear, apagar, organizar, e sobreviver ao desligar") {
  Casa c; REQUIRE(c.pronto());
  CHECK(c.mandar(R"({"v":1,"tipo":"criar_comodo","nome":"Varanda 🌴"})") == Erro::Nenhum);
  CHECK(c.e().comodos.back().nome == "Varanda");
  std::string id = c.e().comodos.back().id;
  CHECK(c.mandar(R"({"v":1,"tipo":"organizar","aparelho_id":"tuya:falso-luz-1","comodo_id":")" + id + R"(","icone":"tomada","oculto":false})") == Erro::Nenhum);
  CHECK(c.mandar(R"({"v":1,"tipo":"organizar","aparelho_id":"tuya:falso-luz-1","comodo_id":"c99"})") == Erro::CampoInvalido);
  c.mandar(R"({"v":1,"tipo":"renomear_comodo","comodo_id":"c1","nome":"Estar"})");
  c.mandar(R"({"v":1,"tipo":"configurar_painel","brilho":55,"nome":"Corredor"})");
  c.reiniciar();
  CHECK(c.e().comodos[0].nome == "Estar");
  CHECK(c.ap("falso-luz-1").comodo_id == id);
  CHECK(c.ap("falso-luz-1").icone == "tomada");
  CHECK(c.e().painel_cfg.brilho == 55);
  CHECK(c.e().painel_nome == "Corredor");
  c.mandar(R"({"v":1,"tipo":"apagar_comodo","comodo_id":")" + id + "\"}");
  CHECK(c.ap("falso-luz-1").comodo_id.empty());
}
TEST_CASE("mensagem grande demais, cortada ou estranha nao derruba nem vira estado") {
  Casa c; REQUIRE(c.pronto());
  uint32_t d = c.e().diagnostico.descartados;
  c.n().ao_ws_texto(std::string(70000, 'x')); c.n().ao_ws_texto("{"); c.n().ao_ws_texto("");
  c.n().ao_ws_texto(R"({"data":{"devId":"ninguem","status":[{"code":"switch_led","value":true}]},"eventType":"devicePropertyChange"})");
  c.avancar(100);
  CHECK(c.e().diagnostico.descartados == d + 3);
  CHECK(c.ct("falso-luz-1", "switch_led").confirmado == V);
}
TEST_CASE("evento mais velho que a leitura nao desfaz o estado") {
  Casa c; REQUIRE(c.pronto());
  c.n().ao_ws_texto(R"({"data":{"devId":"falso-luz-1","status":[{"code":"switch_led","value":false,"time":1000}]},"eventType":"devicePropertyChange"})");
  c.avancar(100);
  CHECK(c.ct("falso-luz-1", "switch_led").confirmado == V);
}

TEST_CASE("T45: a chave e a senha nao aparecem em lugar nenhum") {
  std::string log;
  definir_registro([&](const std::string& s) { log += s + "\n"; });
  Casa c; std::string tudo;
  auto junta = [&] { tudo += estado_para_json(c.e()); };
  for (int i = 0; i < 80; ++i) { c.avancar(500); junta(); }
  c.mandar(R"({"v":1,"tipo":"modo_diagnostico","ativo":true})");
  c.cenario(R"({"tipo":"tocar","via":"direto"})"); c.avancar(8000); junta();
  c.cenario(R"({"tipo":"chave","situacao":"invalida"})"); c.luz("falso-luz-1", false); c.avancar(20000); junta();
  c.mandar(R"({"v":1,"tipo":"abrir_portal"})"); c.avancar(100); c.cenario(R"({"tipo":"portal_enviar","resultado":"chave_recusada"})"); c.avancar(9000); junta();
  definir_registro(nullptr);
  CHECK(log.size() > 100);
  for (auto* s : {&tudo, &log}) {
    CHECK(s->find("MARCADA") == std::string::npos);
    CHECK(s->find("segredo-da-url") == std::string::npos);
    CHECK(s->find("cifra-falsa") == std::string::npos);
  }
}

// ------------------------------------------------------------------ vários painéis
namespace {
struct Par {
  Casa a, b;
  Par() : a([] { OpcoesPainel o; o.papel = "principal"; return o; }()), b([] { OpcoesPainel o; o.id = "p2"; o.nome = "Painel da cozinha"; o.papel = "secundario"; o.semente = 7; return o; }()) {}
  void anda(Ms m, Ms q = 20) { for (Ms i = 0; i < m; i += q) { a.passo(q); b.passo(q); PainelFalso::trocar({&a, &b}); } }
  template <class F> Ms ate(F f, Ms max) { for (Ms i = 0; i <= max; i += 20) { if (f()) return i; anda(20); } return -1; }
};
}  // namespace

TEST_CASE("T36 T37 T38: dois paineis, uma foto, um silencio") {
  Par p;
  REQUIRE(p.ate([&] { return p.b.e().conexao.estado == EstadoConexao::Pronto && p.a.nuvem.cont.detalhe >= 7; }, 70000) >= 0);
  p.anda(3000);
  CHECK(p.b.nuvem.cont.total() == 0);  // o secundário não fala com a Tuya
  CHECK(p.b.e().comodos.size() == 3);
  CHECK(p.b.e().comodos[0].ligados == 2);
  CHECK(p.b.luz("falso-luz-2", true) == Erro::Nenhum);
  CHECK(p.ate([&] { return p.a.ct("falso-luz-2", "switch_led").confirmado == V && p.b.ct("falso-luz-2", "switch_led").confirmado == V; }, 2000) >= 0);
  CHECK(p.b.luz("nao-existe", true) == Erro::AparelhoDesconhecido);
  p.a.cenario(R"({"tipo":"tocar","via":"direto"})");
  REQUIRE(p.ate([&] { return p.a.e().campainha.toque && p.b.e().campainha.toque; }, 500) >= 0);
  CHECK(p.a.e().campainha.toque->id == p.b.e().campainha.toque->id);
  CHECK(p.b.sons == 1);
  REQUIRE(p.ate([&] { return p.b.e().campainha.toque && p.b.e().campainha.toque->foto.estado == EstadoFoto::Pronta; }, 15000) >= 0);
  std::string id = p.a.e().campainha.toque->id;
  CHECK(p.a.n().foto(id)->pixels == p.b.n().foto(id)->pixels);
  CHECK(p.a.nuvem.cont.alocar + p.b.nuvem.cont.alocar == 1);
  p.b.mandar(R"({"v":1,"tipo":"silenciar","toque_id":")" + id + "\"}"); p.anda(200);
  CHECK_FALSE(p.a.tocando); CHECK_FALSE(p.b.tocando);
  p.b.mandar(R"({"v":1,"tipo":"fechar_toque","toque_id":")" + id + "\"}"); p.anda(200);
  CHECK(p.a.e().campainha.toque.has_value());  // fechar vale só para aquele
  // nem a chave nem conteúdo passam abertos
  for (auto* x : {&p.a, &p.b}) for (auto& q : x->lan_historico) { CHECK(q.find("MARCADA") == std::string::npos); CHECK(q.find("falso-luz") == std::string::npos); }
}
TEST_CASE("T39: principal desliga; com reserva, ela assume e depois se recolhe") {
  Par p;
  REQUIRE(p.ate([&] { return p.b.e().conexao.estado == EstadoConexao::Pronto; }, 70000) >= 0); p.anda(5000);
  SUBCASE("sem reserva: avisa e bloqueia") {
    p.a.cenario(R"({"tipo":"painel","ligado":false})");
    CHECK(p.ate([&] { return p.b.aviso(TipoAviso::SemPrincipal); }, 35000) >= 0);
    CHECK(p.b.ap("falso-luz-1").desatualizado);
    CHECK(p.b.luz("falso-luz-1", false) == Erro::SemConexao);
    CHECK(p.b.cofre["chave"].empty());
    p.a.cenario(R"({"tipo":"painel","ligado":true})");
    CHECK(p.ate([&] { return p.b.e().conexao.estado == EstadoConexao::Pronto; }, 60000) >= 0);
  }
  SUBCASE("com reserva") {
    CHECK(p.a.mandar(R"({"v":1,"tipo":"definir_reserva","painel_id":"p2","reserva":true})") == Erro::Nenhum); p.anda(1000);
    CHECK(p.b.cofre["chave"] == kChaveFalsa);
    for (auto& q : p.a.lan_historico) CHECK(q.find("MARCADA") == std::string::npos);
    p.a.cenario(R"({"tipo":"painel","ligado":false})");
    REQUIRE(p.ate([&] { return p.b.nuvem.ws_aberto(); }, 40000) >= 0); p.anda(12000);
    CHECK(p.b.e().assumiu);
    CHECK(p.b.luz("falso-luz-1", false) == Erro::Nenhum); p.anda(3000);
    CHECK(p.b.ct("falso-luz-1", "switch_led").confirmado == F);
    p.b.cenario(R"({"tipo":"tocar","via":"direto"})"); p.anda(500);
    CHECK(p.b.e().campainha.toque.has_value());
    p.a.cenario(R"({"tipo":"painel","ligado":true})");
    REQUIRE(p.ate([&] { return !p.b.e().assumiu; }, 60000) >= 0); p.anda(2000);
    CHECK(p.a.nuvem.ws_aberto()); CHECK_FALSE(p.b.nuvem.ws_aberto());
    CHECK(p.ate([&] { return p.b.e().conexao.estado == EstadoConexao::Pronto; }, 60000) >= 0);
    CHECK(p.a.ct("falso-luz-1", "switch_led").confirmado == F);
    // tirar a reserva apaga a chave de lá
    p.a.mandar(R"({"v":1,"tipo":"definir_reserva","painel_id":"p2","reserva":false})"); p.anda(1000);
    CHECK(p.b.cofre["chave"].empty());
  }
}
TEST_CASE("T40: dois sozinhos sincronizam pela nuvem e so um pede foto") {
  Casa a; OpcoesPainel o; o.id = "p2"; o.pede_foto = false; o.semente = 9; Casa b(o);
  auto anda = [&](Ms m) { for (Ms i = 0; i < m; i += 20) { a.passo(20); b.passo(20); PainelFalso::trocar({&a, &b}); } };
  anda(60000);
  b.luz("falso-luz-2", true); anda(2000);
  CHECK(a.ct("falso-luz-2", "switch_led").confirmado == V);
  CHECK(b.ct("falso-luz-2", "switch_led").confirmado == V);
  a.cenario(R"({"tipo":"tocar","via":"direto"})"); anda(500);
  CHECK(a.e().campainha.toque.has_value()); CHECK(b.e().campainha.toque.has_value());
  anda(10000);
  CHECK(a.nuvem.cont.alocar == 1); CHECK(b.nuvem.cont.alocar == 0);
}
TEST_CASE("T41: repetida, alterada ou de estranho e recusada") {
  Par p;
  REQUIRE(p.ate([&] { return p.b.e().conexao.estado == EstadoConexao::Pronto; }, 70000) >= 0); p.anda(5000);
  p.b.luz("falso-luz-2", true); std::string q = p.b.lan_saida.back().texto; p.anda(3000);
  p.b.luz("falso-luz-2", false); p.anda(3000);
  uint32_t r = p.a.e().diagnostico.descartados;
  p.a.n().ao_lan("p2", q);  // repetir "ligar"
  std::string alt = q; alt[alt.size() - 6] ^= 1; p.a.n().ao_lan("p2", alt);
  p.a.n().ao_lan("p9", R"({"v":1,"t":"ola","de":"p9","p":false,"n":"AAECAwQFBgcICQoLDA0ODw=="})");
  p.a.n().ao_lan("p2", "lixo");
  p.anda(2000);
  CHECK(p.a.e().diagnostico.descartados == r + 3);
  CHECK(p.a.ct("falso-luz-2", "switch_led").confirmado == F);
  // um "olá" forjado não derruba a sessão boa
  p.a.n().ao_lan("p2", R"({"v":1,"t":"ola","de":"p2","p":false,"n":"AAECAwQFBgcICQoLDA0ODw=="})"); p.anda(100);
  CHECK(p.b.luz("falso-luz-2", true) == Erro::Nenhum); p.anda(2000);
  CHECK(p.a.ct("falso-luz-2", "switch_led").confirmado == V);
}
TEST_CASE("o secundario nao manda no que e so do principal") {
  Par p;
  REQUIRE(p.ate([&] { return p.b.e().conexao.estado == EstadoConexao::Pronto; }, 70000) >= 0); p.anda(3000);
  for (const char* j : {R"({"v":1,"tipo":"definir_reserva","painel_id":"p2","reserva":true})", R"({"v":1,"tipo":"remover_painel","painel_id":"p2"})", R"({"v":1,"tipo":"mostrar_codigo_pareamento"})"})
    CHECK(p.b.mandar(j) == Erro::SoNoPrincipal);
  p.b.mandar(R"({"v":1,"tipo":"criar_comodo","nome":"Porão"})"); p.anda(500);  // config da casa passa
  CHECK(p.a.e().comodos.size() == 4);
  CHECK(p.b.e().comodos.size() == 4);
}
TEST_CASE("parear do zero, com tres paineis, e remover") {
  Casa a; OpcoesPainel o; o.configurado = false; o.id = "x"; o.semente = 5; Casa b(o); o.semente = 6; Casa c(o);
  // ids de verdade: sorteados pelo núcleo
  struct Rot { static void anda(std::vector<Casa*> v, Ms m) {
    for (Ms i = 0; i < m; i += 20) {
      for (auto* x : v) x->passo(20);
      for (auto* x : v) { std::deque<PainelFalso::Quadro> q; q.swap(x->lan_saida);
        for (auto& f : q) for (auto* y : v) if (x != y && x->ligado && y->ligado && (f.para == y->e().painel_id || (f.para == "*" && y->servindo))) y->n().ao_lan(x->e().painel_id, f.texto); }
      std::deque<std::string> s; for (auto* x : v) { s.swap(x->nuvem.saida); for (auto& t : s) for (auto* y : v) if (x != y) y->nuvem.entrar(t); s.clear(); }
    } } };
  std::vector<Casa*> todos{&a, &b, &c};
  Rot::anda(todos, 60000);
  for (Casa* x : {&b, &c}) {
    REQUIRE(a.mandar(R"({"v":1,"tipo":"mostrar_codigo_pareamento"})") == Erro::Nenhum);
    REQUIRE(a.e().codigo_pareamento);
    CHECK(a.e().codigo_pareamento->size() == 16);
    x->n().ao_portal({"Casa falsa", "s", "", "AAAA-AAAA-AAAA-AAAA", "Errado"}); Rot::anda(todos, 35000);
    CHECK(x->e().portal->passo == PassoPortal::CodigoRecusado);
    x->n().ao_portal({"Casa falsa", "s", "", *a.e().codigo_pareamento, x == &b ? "Cozinha" : "Quarto"}); Rot::anda(todos, 5000);
    CHECK(x->e().portal->passo == PassoPortal::Pronto);
    CHECK_FALSE(a.e().codigo_pareamento.has_value());
    Rot::anda(todos, 15000);
    CHECK(x->e().papel == Papel::Secundario);
    CHECK(x->e().conexao.estado == EstadoConexao::Pronto);
    CHECK(x->e().aparelhos.size() == 8);
  }
  REQUIRE(a.e().outros_paineis.size() == 2);
  CHECK(a.e().outros_paineis[0].nome == "Cozinha");
  CHECK(a.e().outros_paineis[0].ligado);
  // reserva com três: o terceiro segue a reserva e volta ao principal
  a.mandar(R"({"v":1,"tipo":"definir_reserva","painel_id":")" + b.e().painel_id + R"(","reserva":true})"); Rot::anda(todos, 2000);
  a.cenario(R"({"tipo":"painel","ligado":false})"); Rot::anda(todos, 60000);
  CHECK(b.e().assumiu);
  CHECK(c.e().conexao.estado != EstadoConexao::SemPrincipal);
  CHECK(c.luz("falso-luz-2", true) == Erro::Nenhum); Rot::anda(todos, 3000);
  CHECK(c.ct("falso-luz-2", "switch_led").confirmado == V);
  a.cenario(R"({"tipo":"painel","ligado":true})"); Rot::anda(todos, 70000);
  CHECK_FALSE(b.e().assumiu);
  c.luz("falso-luz-2", false); Rot::anda(todos, 3000);
  CHECK(a.ct("falso-luz-2", "switch_led").confirmado == F);
  CHECK(c.ct("falso-luz-2", "switch_led").confirmado == F);
  // remover
  std::string cid = c.e().painel_id;
  a.mandar(R"({"v":1,"tipo":"remover_painel","painel_id":")" + cid + "\"}"); Rot::anda(todos, 1000);
  CHECK(a.e().outros_paineis.size() == 1);
  CHECK(c.e().aparelhos.empty());
  CHECK(c.e().configuracao);
}
