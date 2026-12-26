// Decks configuráveis e ids separados por fonte.
#include "contrato_json.h"
#include "decks.h"
#include "doctest.h"
#include "mundo_falso.h"
#include "tuya_protocolo.h"
using namespace casa;
namespace {
Deck grade_cheia() {
  Deck g; g.id = "painel"; g.nome = "Painel"; g.colunas = 4; g.linhas = 3;
  auto por = [&](TipoBloco t, int c, int l, int w) { Bloco b; b.tipo = t; b.coluna = c; b.linha = l; b.largura = w; g.blocos.push_back(b); };
  por(TipoBloco::Relogio, 0, 0, 2); por(TipoBloco::Clima, 2, 0, 1); por(TipoBloco::Conexao, 3, 0, 1);
  for (int i = 0; i < 4; ++i) por(TipoBloco::Aparelho, i, 1, 1);
  por(TipoBloco::UltimaVisita, 0, 2, 2); por(TipoBloco::ApagarTudo, 2, 2, 2);
  return g;
}
}

TEST_CASE("ids: a fonte vai na frente e nunca chega ao endereco da Tuya") {
  CHECK(com_fonte("tuya", "abc") == "tuya:abc");
  CHECK(com_fonte("tuya", "") == "");
  CHECK(fonte_de("ha:light.sala") == "ha");
  CHECK(cru_de("ha:light.sala") == "light.sala");
  CHECK(cru_de("x:a:b") == "a:b");
  CHECK(fonte_de("semfonte") == "");
  CHECK_FALSE(tuya::id_valido("tuya:abc"));
}
TEST_CASE("ids no estado, no cofre e nas chamadas") {
  PainelFalso p; p.avancar(30000);
  for (auto& a : p.e().aparelhos) CHECK(fonte_de(a.id) == "tuya");
  CHECK(fonte_de(p.e().campainha.aparelho_id) == "tuya");
  CHECK(p.cofre["casa"].find("\"tuya:falso-luz-1\"") != std::string::npos);
  Intencao i; REQUIRE(ler_intencao(R"({"v":1,"tipo":"definir","aparelho_id":"falso-luz-1","codigo":"switch_led","valor":false})", i) == Erro::Nenhum);
  CHECK(p.n().executar(i) == Erro::AparelhoDesconhecido);  // sem a fonte, não é ninguém
}
TEST_CASE("decks: padrao, validacao e ida e volta em JSON") {
  auto v = decks_padrao();
  REQUIRE(v.size() == 2);
  CHECK(v[0].tipo == TipoDeck::Comodos);
  CHECK(deck_valido(v[1]));
  REQUIRE(deck_valido(grade_cheia())); v[1] = grade_cheia();
  JsonDocument d; por(d.to<JsonObject>(), v[1]);
  Deck x; REQUIRE(ler(d.as<JsonObjectConst>(), x));
  JsonDocument d2; por(d2.to<JsonObject>(), x);
  CHECK(d == d2);
  auto ruim = [&](auto f) { Deck k = v[1]; f(k); return !deck_valido(k); };
  CHECK(ruim([](Deck& k) { k.blocos[1].coluna = 1; }));                // por cima do relógio
  CHECK(ruim([](Deck& k) { k.blocos[1].largura = 3; }));               // sai da grade
  CHECK(ruim([](Deck& k) { k.blocos[1].largura = 2147483647; }));
  CHECK(ruim([](Deck& k) { k.blocos[0].linha = -1; }));
  CHECK(ruim([](Deck& k) { k.colunas = 7; }));
  CHECK(ruim([](Deck& k) { k.linhas = 0; }));
  CHECK(ruim([](Deck& k) { k.blocos[3].aparelho_id = "sem-fonte"; }));
  CHECK_FALSE(ruim([](Deck& k) { k.blocos[3].aparelho_id = "ha:light.sala"; }));  // fonte ainda inexistente: guarda, a tela mostra "não encontrado"
}
TEST_CASE("sem clima o bloco some e o vizinho ocupa o lugar") {
  Deck g = grade_cheia();
  ClimaUi c;
  auto v = blocos_visiveis(g, c);
  CHECK(v.size() == g.blocos.size() - 1);
  CHECK(v[0].largura == 3);
  Deck p = decks_padrao()[1];  // bloco alto e nenhum relógio: vira relógio no mesmo lugar
  v = blocos_visiveis(p, c);
  CHECK(v.size() == p.blocos.size()); CHECK(v[0].tipo == TipoBloco::Relogio); CHECK(v[0].altura == 2);
  c.valido = true;
  CHECK(blocos_visiveis(g, c).size() == g.blocos.size()); CHECK(blocos_visiveis(p, c)[0].tipo == TipoBloco::Clima);
}
TEST_CASE("decks: guardado estragado nao derruba o painel") {
  for (const char* g : {"[{\"id\":\"a\"}]", "[1,null]", "[{\"id\":\"casa\",\"nome\":\"x\",\"tipo\":\"grade\"}]", "[{\"id\":\"g\",\"nome\":\"G\",\"tipo\":\"grade\",\"blocos\":[{\"tipo\":\"foguete\",\"coluna\":0,\"linha\":0}]}]"}) {
    JsonDocument d; deserializeJson(d, g);
    auto v = ler_decks(d.as<JsonArrayConst>());
    CHECK(v.size() == 1); CHECK(v[0].id == "casa");
  }
  PainelFalso p; p.cofre["decks"] = "{lixo"; p.reiniciar();
  CHECK(p.e().decks.size() == 2);
}
TEST_CASE("salvar deck: vale so neste painel e sobrevive ao desligar") {
  PainelFalso p; p.avancar(1000);
  auto manda = [&](const std::string& j) { Intencao i; Erro e = ler_intencao(j, i); if (e != Erro::Nenhum) return e; Intencao k; REQUIRE(ler_intencao(intencao_para_json(i), k) == Erro::Nenhum); return p.n().executar(k); };
  CHECK(manda(R"({"v":1,"tipo":"salvar_deck","deck":{"id":"painel","nome":"Entrada","tipo":"grade","colunas":3,"linhas":2,"blocos":[{"tipo":"relogio","coluna":0,"linha":0,"largura":3},{"tipo":"aparelho","coluna":0,"linha":1,"aparelho_id":"tuya:falso-duplo","codigo":"switch_2"},{"tipo":"apagar_tudo","coluna":1,"linha":1,"comodo_id":"c1"}]}})") == Erro::Nenhum);
  p.reiniciar();
  REQUIRE(p.e().decks.size() == 2);
  CHECK(p.e().decks[1].nome == "Entrada");
  CHECK(p.e().decks[1].blocos[1].codigo == "switch_2");
  CHECK(p.e().decks[1].blocos[2].comodo_id == "c1");
  CHECK(estado_para_json(p.e()).find("\"decks\":[{\"id\":\"casa\"") != std::string::npos);
  CHECK(manda(R"({"v":1,"tipo":"salvar_deck"})") == Erro::CampoInvalido);
  CHECK(manda(R"({"v":1,"tipo":"salvar_deck","deck":{"id":"casa","nome":"X","tipo":"grade","blocos":[]}})") == Erro::CampoInvalido);
  CHECK(manda(R"({"v":1,"tipo":"salvar_deck","deck":{"id":"a","nome":"A","tipo":"grade","blocos":[]}})") == Erro::Nenhum);
  CHECK(manda(R"({"v":1,"tipo":"salvar_deck","deck":{"id":"b","nome":"B","tipo":"grade","blocos":[]}})") == Erro::Nenhum);
  CHECK(manda(R"({"v":1,"tipo":"salvar_deck","deck":{"id":"c","nome":"C","tipo":"grade","blocos":[]}})") == Erro::CampoInvalido);  // no máximo 4
}

namespace {
// Uma segunda fonte, só para provar a emenda. Não é Home Assistant.
struct FonteTeste : IFonteAparelhos {
  IDestinoFonte* d = nullptr;
  bool no_ar = true, luz = true;
  std::vector<std::string> comandos;
  std::string prefixo() const override { return "teste"; }
  void iniciar(IDestinoFonte& x) override { d = &x; d->lista("teste", {{"luz.um", "Luz de outra fonte", "", "", true}}); }
  Erro situacao() const override { return no_ar ? Erro::Nenhum : Erro::SemConexao; }
  void modelo(const std::string& c, std::function<void(Modelo)> cb) override {
    CHECK(c == "luz.um");
    Modelo m; m.situacao = Modelo::Veio;
    Controle k; k.codigo = "switch"; k.nome = "Ligada"; k.tipo = TipoControle::Liga; m.controles = {k};
    cb(m);
  }
  void detalhe(const std::string&, Prioridade, std::function<void(Detalhe)> cb) override { Detalhe x; x.veio = x.existe = true; x.valores = {{"switch", luz}}; cb(x); }
  void comandar(const std::string& c, const std::string& k, const Valor& v, std::function<void(Envio)> cb) override {
    comandos.push_back(c + "/" + k); luz = std::get<bool>(v); cb(Envio::Aceito); d->valor("teste", c, k, v, 0);
  }
};
}  // namespace
TEST_CASE("duas fontes no mesmo comodo; uma fora do ar nao trava a outra") {
  PainelFalso p; FonteTeste f;
  p.fontes = {&f}; p.reiniciar(); p.avancar(30000);
  auto ap = [&](const char* id) { auto* a = achar_aparelho(p.e().aparelhos, id); REQUIRE(a); return *a; };
  CHECK(p.e().aparelhos.size() == 9);
  CHECK(ligado(ap("teste:luz.um")) == true);
  auto manda = [&](const char* j) { Intencao i; REQUIRE(ler_intencao(j, i) == Erro::Nenhum); return p.n().executar(i); };
  CHECK(manda(R"({"v":1,"tipo":"organizar","aparelho_id":"teste:luz.um","comodo_id":"c2"})") == Erro::Nenhum);
  CHECK(p.e().comodos[1].ligados == 2);
  int antes = p.nuvem.cont.comando;
  CHECK(manda(R"({"v":1,"tipo":"definir","aparelho_id":"teste:luz.um","codigo":"switch","valor":false})") == Erro::Nenhum);
  p.avancar(500);
  CHECK(f.comandos == std::vector<std::string>{"luz.um/switch"});
  CHECK(ligado(ap("teste:luz.um")) == false);
  CHECK(p.nuvem.cont.comando == antes);
  // a Tuya relista e a outra fonte continua lá
  manda(R"({"v":1,"tipo":"atualizar_aparelhos"})"); p.avancar(20000);
  CHECK(p.e().aparelhos.size() == 9);
  CHECK(ap("teste:luz.um").comodo_id == "c2");
  // sem internet, a fonte local segue mandando
  p.cenario(R"({"tipo":"rede","internet":false})"); p.avancar(60000);
  CHECK(ap("tuya:falso-luz-1").desatualizado);
  CHECK_FALSE(ap("teste:luz.um").desatualizado);
  CHECK(manda(R"({"v":1,"tipo":"definir","aparelho_id":"teste:luz.um","codigo":"switch","valor":true})") == Erro::Nenhum); p.avancar(1000);
  CHECK(ligado(ap("teste:luz.um")) == true);
  f.no_ar = false;
  CHECK(manda(R"({"v":1,"tipo":"definir","aparelho_id":"teste:luz.um","codigo":"switch","valor":false})") == Erro::SemConexao);
  // apagar tudo com metade fora do ar: avisa que foi parcial
  f.no_ar = true;
  CHECK(manda(R"({"v":1,"tipo":"apagar_tudo","comodo_id":null})") == Erro::Nenhum); p.avancar(1000);
  bool parcial = false; for (auto& a : p.e().avisos) if (a.tipo == TipoAviso::GrupoParcial) { parcial = true; CHECK(a.ok == 1); CHECK(a.total > 1); }
  CHECK(parcial);
}
