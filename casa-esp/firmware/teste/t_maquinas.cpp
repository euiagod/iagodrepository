// Máquinas de estado isoladas, com relógio falso.
#include "campainha.h"
#include "comando.h"
#include "doctest.h"
#include "foto.h"
#include "lan_protocolo.h"
#include "orcamento.h"
#include "regra_toque.h"
using namespace casa;

struct Rel : IRelogio { Ms t = 0; int64_t e = 1798300800000; Ms agora() override { return t; } int64_t epoch_ms() override { return e ? e + t : 0; } };
struct Ale : IAleatorio { uint8_t n = 0; void preencher(uint8_t* b, size_t k) override { while (k--) *b++ = n += 37; } };
struct HttpF : IHttp {
  std::vector<PedidoHttp> v; std::vector<IdPedido> canc;
  void enviar(PedidoHttp p) override { v.push_back(p); }
  void cancelar(IdPedido i) override { canc.push_back(i); }
};

TEST_CASE("cliente: prioridade, espaco entre comandos, teto, pausa e guarda") {
  Rel r; HttpF h; Cliente c(h, r);
  std::vector<int> st;
  auto cb = [&](const RespostaHttp& x) { st.push_back(x.status); };
  auto ped = [&](Prioridade p, bool chave = true) { PedidoHttp q; q.url = std::to_string((int)p); q.prioridade = p; q.com_chave = chave; return c.pedir(q, cb); };
  auto ok = [&] { RespostaHttp x; x.id = h.v.back().id; x.status = 200; c.ao_http(x); };
  ped(Prioridade::Sincronia); ped(Prioridade::Foto); ped(Prioridade::Comando); ped(Prioridade::Comando);
  c.passo(); c.passo();
  REQUIRE(h.v.size() == 1);  // um por vez
  CHECK(h.v[0].prioridade == Prioridade::Comando);
  ok(); r.t = 100; c.passo();
  CHECK(h.v[1].prioridade == Prioridade::Foto);  // o 2º comando espera 500 ms
  ok(); r.t = 500; c.passo();
  CHECK(h.v[2].prioridade == Prioridade::Comando);
  ok(); c.passo(); ok();
  CHECK(c.pedidos_hoje() == 4);

  SUBCASE("pausa derruba a fila na hora e recusa os novos") {
    st.clear();
    ped(Prioridade::Comando); c.pausar(30000); c.passo();
    CHECK(st == std::vector<int>{kStatusLimitado});
    CHECK(c.pausa_restante_s() == 30);
    ped(Prioridade::Comando); c.passo();
    CHECK(st.size() == 2);
    CHECK(h.v.size() == 4);
    r.t += 30001; ped(Prioridade::Comando); c.passo();
    CHECK(h.v.size() == 5);
  }
  SUBCASE("teto para so a sincronia, e zera no outro dia") {
    c.teto_diario(4); st.clear();
    ped(Prioridade::Sincronia); c.passo();
    CHECK(st == std::vector<int>{kStatusTeto});
    r.t += 1000; ped(Prioridade::Comando); c.passo();
    CHECK(h.v.size() == 5);
    ok(); r.t += 86400000; ped(Prioridade::Sincronia); c.passo();
    CHECK(h.v.size() == 6);
  }
  SUBCASE("porta muda: a guarda responde e cancela") {
    st.clear(); r.t += 1000; ped(Prioridade::Comando); c.passo();
    r.t += 10001; c.passo();
    CHECK(st == std::vector<int>{0});
    CHECK(h.canc.size() == 1);
    ok();  // resposta atrasada é ignorada
    CHECK(st.size() == 1);
  }
  SUBCASE("a foto vai em outra via") {
    r.t += 1000; ped(Prioridade::Comando); ped(Prioridade::Foto, false); c.passo();
    CHECK(h.v.size() == 6);
    CHECK_FALSE(h.v.back().com_chave);
    CHECK(c.pedidos_hoje() == 5);
  }
}

TEST_CASE("recuo cresce ate 60 s com variacao de 20%") {
  Ale a; Recuo r(a);
  Ms esperado = 1000;
  for (int i = 0; i < 12; ++i) {
    Ms x = r.proximo();
    CHECK(x >= esperado * 8 / 10);
    CHECK(x <= esperado * 12 / 10);
    esperado = std::min<Ms>(esperado * 2, 60000);
  }
  r.zerar();
  CHECK(r.proximo() <= 1200);
}

struct Cmd {
  Controle ctl; std::vector<Valor> env; std::function<void(Comandos::Envio)> resp; std::function<void(bool)> lido;
  int leituras = 0, velho = 0; std::vector<bool> fim;
  Comandos c{{[this](auto&, auto&, const Valor& v, auto cb) { env.push_back(v); resp = cb; },
              [this](auto&, auto cb) { ++leituras; lido = cb; }, [this](auto&, auto&) { return &ctl; },
              [this](auto&) { ++velho; }, [this](auto&, auto&, bool ok) { fim.push_back(ok); }, [] {}}};
  Cmd() { ctl.confirmado = Valor(false); }
  void chega(Ms t, bool v) { ctl.confirmado = Valor(v); c.ao_valor(t, "a", "s", Valor(v)); }
};

TEST_CASE("comando confirma pelo aviso e nunca mostra ligada antes") {
  Cmd k;
  k.c.pedir(0, "a", "s", Valor(true));
  CHECK(k.ctl.fase == FaseComando::Enviando);
  CHECK(k.ctl.confirmado == Valor(false));
  CHECK(k.ctl.desejado == Valor(true));
  k.resp(Comandos::Envio::Aceito);
  CHECK(k.ctl.fase == FaseComando::Aguardando);
  CHECK(k.ctl.confirmado == Valor(false));
  k.chega(500, true);
  CHECK(k.ctl.fase == FaseComando::Ocioso);
  CHECK(k.fim == std::vector<bool>{true});
  k.c.passo(10000);
  CHECK(k.leituras == 0);
}
TEST_CASE("comando sem aviso: detail aos 2 s e 5 s, depois desiste") {
  Cmd k;
  k.c.pedir(0, "a", "s", Valor(true)); k.resp(Comandos::Envio::Aceito);
  k.c.passo(1999); CHECK(k.leituras == 0);
  k.c.passo(2000); CHECK(k.leituras == 1); k.lido(true);
  k.c.passo(4999); CHECK(k.leituras == 1);
  k.c.passo(5000); CHECK(k.leituras == 2); k.lido(true);
  CHECK(k.ctl.fase == FaseComando::SemConfirmacao);
  CHECK_FALSE(k.ctl.desejado.has_value());
  k.c.passo(5000 + 4999); CHECK(k.ctl.fase == FaseComando::SemConfirmacao);
  k.c.passo(5000 + 5000); CHECK(k.ctl.fase == FaseComando::Ocioso);
}
TEST_CASE("comando com erro confere antes de dizer que falhou") {
  Cmd k;
  k.c.pedir(0, "a", "s", Valor(true)); k.resp(Comandos::Envio::Erro);
  CHECK(k.leituras == 1);
  SUBCASE("tinha chegado") { k.chega(1, true); k.lido(true); CHECK(k.ctl.fase == FaseComando::Ocioso); }
  SUBCASE("nao chegou") { k.lido(true); CHECK(k.ctl.fase == FaseComando::Falhou); CHECK(k.velho == 0); }
  SUBCASE("nem o detail respondeu") { k.lido(false); CHECK(k.ctl.fase == FaseComando::Falhou); CHECK(k.velho == 1); }
}
TEST_CASE("recusado antes de sair falha sem consultar") {
  Cmd k;
  k.c.pedir(0, "a", "s", Valor(true)); k.resp(Comandos::Envio::Recusado);
  CHECK(k.leituras == 0);
  CHECK(k.ctl.fase == FaseComando::Falhou);
}
TEST_CASE("cinco toques: um envio por vez e vale o ultimo") {
  Cmd k;
  for (bool v : {true, false, true, false, true}) k.c.pedir(0, "a", "s", Valor(v));
  CHECK(k.env.size() == 1);
  k.resp(Comandos::Envio::Aceito); k.chega(1, true);
  CHECK(k.env.size() == 1);  // o último pedido já é o estado
  CHECK(k.ctl.fase == FaseComando::Ocioso);
  k.c.pedir(2, "a", "s", Valor(false)); k.c.pedir(3, "a", "s", Valor(true));
  k.resp(Comandos::Envio::Aceito); k.chega(4, false);
  CHECK(k.env.size() == 3);
  CHECK(k.env.back() == Valor(true));
}

struct Toc { int fotos = 0, sons = 0, paradas = 0; Campainha c{{[this](auto&) { ++fotos; }, [this] { ++sons; }, [this] { ++paradas; }, [](auto&) {}}}; };
TEST_CASE("campainha: repeticao, contador, som e fechamento") {
  Toc k;
  CHECK(k.c.tocar(0, 1, false, "a"));
  CHECK_FALSE(k.c.tocar(9999, 1, false, "b"));
  CHECK(k.sons == 1);
  CHECK(k.c.tocar(25000, 1, false, "c"));
  CHECK(k.c.aberto()->t.id == "a");
  CHECK(k.c.aberto()->repeticoes == 2);
  CHECK(k.fotos == 2);
  CHECK(k.c.silenciar("a"));
  CHECK(k.paradas == 1);
  CHECK(k.c.aberto());
  int s = k.sons; k.c.passo(31000); CHECK(k.sons == s);
  k.c.passo(84999); CHECK(k.c.aberto());
  k.c.passo(85000); CHECK_FALSE(k.c.aberto());
  CHECK(k.c.historico().size() == 1);
}
TEST_CASE("campainha: nova foto so se a anterior terminou") {
  Toc k; k.c.tocar(0, 1, false, "a");
  k.c.foto(1, "a", EstadoFoto::Aguardando, MotivoSemFoto::Nenhum);
  k.c.tocar(25000, 1, false, "b");
  CHECK(k.fotos == 1);
}
TEST_CASE("campainha: foto que chega tarde estica o aviso e vai para o historico") {
  Toc k; k.c.tocar(0, 1, false, "a");
  auto im = std::make_shared<Imagem>();
  k.c.foto(45000, "a", EstadoFoto::Pronta, MotivoSemFoto::Nenhum, im);
  k.c.passo(74999); CHECK(k.c.aberto());
  k.c.passo(75000); CHECK_FALSE(k.c.aberto());
  k.c.tocar(80000, 1, false, "b"); k.c.fechar("b");
  k.c.foto(90000, "b", EstadoFoto::Pronta, MotivoSemFoto::Nenhum, im);
  CHECK(k.c.historico()[0]->imagem == im);
  CHECK_FALSE(k.c.aberto());
}
TEST_CASE("campainha: guarda 5; teste nao entra nem esconde toque real") {
  Toc k; Ms t = 0;
  for (int i = 0; i < 7; ++i, t += 20000) { std::string id = "x" + std::to_string(i); k.c.tocar(t, 1, false, id); k.c.fechar(id); }
  CHECK(k.c.historico().size() == 5);
  CHECK(k.c.historico()[0]->t.id == "x6");
  k.c.tocar(t, 1, true, "teste");
  CHECK(k.c.aberto()->teste);
  CHECK(k.c.tocar(t + 1000, 1, false, "real"));
  CHECK(k.c.aberto()->t.id == "real");
  CHECK_FALSE(k.c.tocar(t + 20000, 1, true, "t2"));
  CHECK(k.c.historico().size() == 5);
}

TEST_CASE("regra de toque") {
  Rel r; FonteToqueRegra f(r); int n = 0;
  f.ao_tocar([&](int64_t) { ++n; });
  auto ev = [&](Valor v, int64_t q = 0, const char* ap = "a", const char* c = "s") { f.evento({ap, c, v, q}); };
  ev(true); CHECK(n == 0);  // sem regra
  f.regra(RegraToque{"a", "s", Comparacao::Subiu, {}});
  ev(true); CHECK(n == 1);                       // anterior desconhecido, sem horário: aceita
  ev(true); CHECK(n == 1);                       // não subiu
  ev(false); ev(true); CHECK(n == 2);
  ev(false); ev(true, r.e - 61000); CHECK(n == 2);  // velho
  ev(true, 0, "b"); ev(true, 0, "a", "z"); CHECK(n == 2);
  f.esquecer_anterior(); ev(true, r.e); CHECK(n == 3);
  f.regra(RegraToque{"a", "s", Comparacao::QualquerMudanca, {}});
  ev(std::string("x")); ev(std::string("x")); CHECK(n == 5);
  f.regra(RegraToque{"a", "s", Comparacao::Igual, Valor((int64_t)3)});
  ev((int64_t)2); ev((int64_t)3); CHECK(n == 6);
}

TEST_CASE("aprender: tres toques, sem ruido") {
  Aprendizado a; Ms t = 0; a.comecar(t);
  auto ate = [&](FaseAprendizado f) { for (int i = 0; i < 1000 && a.ui()->fase != f; ++i) a.passo(t += 100); return a.ui()->fase == f; };
  a.evento(1000, {"luz", "bri", (int64_t)5, 0});  // muda no silêncio: descartado
  for (int i = 1; i <= 3; ++i) {
    REQUIRE(ate(FaseAprendizado::Aperte));
    CHECK(a.ui()->passo == i);
    a.evento(t, {"luz", "bri", (int64_t)i, 0});
    a.evento(t, {"camp", "img", std::string("x"), 0});
    a.evento(t, {"esp", "s1", true, 0});
    if (i == 2) a.evento(t, {"camp", "bat", (int64_t)80, 0});
    a.evento(t + 3000, {"camp", "img", std::string("x"), 0});
    if (i < 3) REQUIRE(ate(FaseAprendizado::Silencio));
    a.evento(t + 1000, {"esp", "s1", false, 0});
    a.evento(t + 1500, {"camp", "img", std::string("x"), 0});  // eco do mesmo toque
  }
  REQUIRE(ate(FaseAprendizado::Escolher));
  REQUIRE(a.ui()->candidatos.size() == 2);
  CHECK(a.ui()->candidatos[0].codigo == "img");
  CHECK(a.ui()->candidatos[0].comparacao == Comparacao::QualquerMudanca);
  CHECK(a.ui()->candidatos[1].comparacao == Comparacao::Subiu);
}
TEST_CASE("aprender: nada chegou") {
  Aprendizado a; a.comecar(0);
  for (Ms t = 0; t < 60000; t += 100) a.passo(t);
  CHECK(a.ui()->fase == FaseAprendizado::NadaChegou);
}

TEST_CASE("cifra entre paineis: abre, recusa repetida, alterada e outra chave") {
  std::string n1 = "AAECAwQFBgcICQoLDA0ODw==", n2 = "EBESExQVFhcYGRobHB0eHw==", k(32, 'k');
  lan::Sessao c, s, x;
  REQUIRE(c.abrir(k, "p2", "p1", n1, n2, true));
  REQUIRE(s.abrir(k, "p2", "p1", n1, n2, false));
  REQUIRE(x.abrir(std::string(32, 'z'), "p2", "p1", n1, n2, false));
  std::string t, a = c.cifrar("um"), b = c.cifrar("dois");
  CHECK(a.find("um") == std::string::npos);
  CHECK_FALSE(x.decifrar(a, t));
  REQUIRE(s.decifrar(a, t)); CHECK(t == "um");
  CHECK_FALSE(s.decifrar(a, t));  // repetida
  std::string alt = b; alt[alt.size() - 5] ^= 1;
  CHECK_FALSE(s.decifrar(alt, t));
  std::string num = "C1|9" + b.substr(4);  // contador trocado
  CHECK_FALSE(s.decifrar(num, t));
  REQUIRE(s.decifrar(b, t)); CHECK(t == "dois");
  CHECK_FALSE(s.decifrar(c.cifrar("x").substr(0, 10), t));
  CHECK_FALSE(c.decifrar(b, t));  // refletida
  REQUIRE(c.decifrar(s.cifrar("oi"), t));
  CHECK(lan::derivar(k, "a") != lan::derivar(k, "b"));
}
