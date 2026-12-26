// Defeitos achados na validação (docs/05-validacao.md). Cada teste falhou antes do conserto.
#include <algorithm>
#include "contrato_json.h"
#include "doctest.h"
#include "foto_exemplo.h"
#include "lan_protocolo.h"
#include "mundo_falso.h"
#include "registro.h"
#include "tempos.h"
#include "texto.h"
using namespace casa;

namespace {
struct Casa : PainelFalso {
  explicit Casa(OpcoesPainel o = {}) : PainelFalso(o) {}
  template <class F> Ms ate(F f, Ms max) { Ms ini = t; while (t - ini <= max) { if (f()) return t - ini; passo(20); } return -1; }
  bool pronto() { return ate([&] { return e().conexao.estado == EstadoConexao::Pronto && nuvem.cont.detalhe >= (int)nuvem.aps.size() - 1; }, 90000) >= 0; }
  void mandar(const std::string& j) { Intencao i; REQUIRE(ler_intencao(j, i) == Erro::Nenhum); n().executar(i); }
  void zera() { nuvem.cont = {}; nuvem.diario.clear(); }
};
constexpr Ms kHora = 3600 * 1000;
}  // namespace

TEST_CASE("V1: a lista que responde 500 nao vira tempestade") {
  Casa c; c.nuvem.lista_erro = "500";
  SUBCASE("ao ligar") {}
  SUBCASE("com tudo funcionando antes") {
    c.nuvem.lista_erro.clear(); REQUIRE(c.pronto()); c.avancar(70000); c.nuvem.lista_erro = "500";
    c.mandar(R"({"v":1,"tipo":"atualizar_aparelhos"})");
  }
  c.zera(); c.avancar(kHora, 100);
  MESSAGE("listas em 1 h: " << c.nuvem.cont.lista);
  CHECK(c.nuvem.cont.lista >= 5);   // não desiste
  CHECK(c.nuvem.cont.lista <= 30);
  c.nuvem.lista_erro.clear();
  CHECK(c.ate([&] { return c.e().conexao.estado == EstadoConexao::Pronto; }, 400000) >= 0);
}
TEST_CASE("V2: 429 com Retry-After zero, um ou absurdo") {
  int s = 0;
  SUBCASE("zero") { s = 0; }
  SUBCASE("um") { s = 1; }
  SUBCASE("68 anos") { s = 2147483647; }
  Casa c; REQUIRE(c.pronto()); c.zera();
  c.nuvem.sempre_429 = s;
  c.mandar(R"({"v":1,"tipo":"atualizar_aparelhos"})");
  c.avancar(kHora, 50);
  MESSAGE("chamadas em 1 h: " << c.nuvem.cont.total());
  CHECK(c.nuvem.cont.total() <= 15);
  c.nuvem.sempre_429 = -1;
  c.avancar(25 * kHora, 1000);
  CHECK(c.e().conexao.estado == EstadoConexao::Pronto);
}
TEST_CASE("V3: avisos que abrem, mandam algo e caem nao gastam a cota") {
  Casa c; c.base_epoch = 1798243200000;  // 0 h UTC: o teto conta por dia UTC
  c.reiniciar(); REQUIRE(c.pronto()); c.zera();
  bool liga = false;
  for (Ms f = 24 * kHora; c.t < f;) {
    c.passo(200);
    if (!c.nuvem.ws_aberto()) continue;
    c.cenario(std::string(R"({"tipo":"mudou_fora","aparelho_id":"tuya:falso-luz-2","codigo":"switch_led","valor":)") + ((liga = !liga) ? "true}" : "false}"));
    c.avancar(200, 100);
    c.cenario(R"({"tipo":"ws","acao":"fechar","codigo":1006})");
  }
  MESSAGE("em 24 h: " << c.nuvem.cont.ws_abrir << " aberturas, " << c.nuvem.cont.total() << " pedidos");
  CHECK(c.nuvem.cont.ws_abrir < 2000);
  CHECK(c.nuvem.cont.total() <= tempos::kTetoDiario + 10);
}
TEST_CASE("V4: a resposta da chave antiga nao aprova nem condena a nova") {
  Casa c; REQUIRE(c.pronto());
  c.nuvem.aceita_chave = [](const std::string& k) { return k == kChaveFalsa; };
  c.cenario(R"({"tipo":"rede","latencia_ms":3000})");
  c.mandar(R"({"v":1,"tipo":"atualizar_aparelhos"})"); c.avancar(200);
  c.mandar(R"({"v":1,"tipo":"abrir_portal"})");
  c.n().ao_portal({"Casa falsa", kSenhaFalsa, "sk-AZoutrachaverecusada00", "", ""});
  Ms d = c.ate([&] { REQUIRE(c.e().portal->passo != PassoPortal::Pronto); return c.e().portal->passo == PassoPortal::ChaveRecusada; }, 60000);
  CHECK(d >= 0);
}
TEST_CASE("V5: a casa grande chega ao segundo painel em quadros que a rede aceita") {
  OpcoesPainel oa, ob; oa.papel = "principal"; ob.papel = "secundario"; ob.id = "p2"; ob.semente = 7;
  Casa a(oa), b(ob);
  a.cenario(R"({"tipo":"casa","nome":"grande"})");
  // Aparelhos de verdade declaram muito mais que os da nuvem falsa: 20 propriedades cada.
  std::string m = R"({"services":[{"properties":[)";
  for (int i = 0; i < 20; ++i)
    m += std::string(i ? "," : "") + R"({"code":"propriedade_)" + std::to_string(i) + R"(","name":"Propriedade )" + std::to_string(i) +
         R"(","accessMode":"rw","typeSpec":{"type":"value","min":0,"max":1000,"step":1,"scale":0,"unit":"%"}})";
  m += "]}]}";
  for (auto& x : a.nuvem.aps) {
    x.modelo = m;
    x.props.clear();
    for (int i = 0; i < 20; ++i) x.props.push_back({"propriedade_" + std::to_string(i), (int64_t)i});
  }
  auto anda = [&](Ms q) { for (Ms i = 0; i < q; i += 20) { a.passo(20); b.passo(20); PainelFalso::trocar({&a, &b}); } };
  anda(120000);
  b.reiniciar();  // volta da tomada: agora o retrato vem completo
  anda(20000);
  size_t maior = 0;
  for (auto& q : a.lan_historico) maior = std::max(maior, q.size());
  MESSAGE("aparelhos " << a.e().aparelhos.size() << ", maior quadro " << maior << ", recusados " << a.lan_grandes);
  CHECK(a.lan_grandes == 0);
  CHECK(maior < PainelFalso::kLanMax);
  REQUIRE(b.e().aparelhos.size() == a.e().aparelhos.size());
  for (size_t i = 0; i < a.e().aparelhos.size(); ++i) {
    CHECK(a.e().aparelhos[i].id == b.e().aparelhos[i].id);
    CHECK(a.e().aparelhos[i].controles.size() == b.e().aparelhos[i].controles.size());
  }
}
TEST_CASE("V6: o mesmo aviso entregue de novo nao toca outra vez") {
  Casa c; REQUIRE(c.pronto());
  auto toque = [&](int64_t q) { return R"({"eventType":"devicePropertyChange","data":{"devId":"falso-campainha","status":[{"code":"toque_falso","value":"x","time":)" + std::to_string(q) + "}]}}"; };
  int64_t q = c.base_epoch + c.t;
  c.n().ao_ws_texto(toque(q)); c.avancar(200);
  REQUIRE(c.e().campainha.toque.has_value());
  c.mandar(R"({"v":1,"tipo":"fechar_toque","toque_id":")" + c.e().campainha.toque->id + "\"}");
  c.avancar(25000);
  int sons = c.sons;
  c.n().ao_ws_texto(toque(q)); c.avancar(200);
  CHECK_FALSE(c.e().campainha.toque.has_value());
  CHECK(c.sons == sons);
  c.n().ao_ws_texto(toque(c.base_epoch + c.t)); c.avancar(200);  // um toque novo ainda toca
  CHECK(c.e().campainha.toque.has_value());
}
TEST_CASE("V7: aparelho que saiu da conta nao deixa o modelo ocupando o cofre") {
  Casa c; REQUIRE(c.pronto());
  auto modelos = [&] { return std::count_if(c.cofre.begin(), c.cofre.end(), [](auto& x) { return x.first.size() == 9 && x.first[0] == 'm' && !x.second.empty(); }); };
  auto antes = modelos();
  c.nuvem.aps.erase(c.nuvem.aps.begin());
  c.avancar(70000);
  c.mandar(R"({"v":1,"tipo":"atualizar_aparelhos"})"); c.avancar(3000);
  CHECK(modelos() == antes - 1);
}

// ---- Caminhos que nenhum teste cobria: a mutação correspondente sobrevivia.
TEST_CASE("V8: a chave some do registro mesmo solta no meio da frase") {
  std::string s = redigir("erro com sk-AZabcDEF_123-x.y fim, e SK-WEoutra");
  CHECK(s.find("abcDEF") == std::string::npos);
  CHECK(s.find("123-x") == std::string::npos);
  CHECK(s.find("WEoutra") == std::string::npos);
  CHECK(s.find(" fim") != std::string::npos);
}
TEST_CASE("V9: foto por http, gigante no cabecalho, gigante em bytes ou lenta demais") {
  Casa c; REQUIRE(c.pronto()); c.zera();
  MotivoSemFoto espera = MotivoSemFoto::ErroBaixar;
  int baixa = 1;
  SUBCASE("http sem s") { c.nuvem.foto_url = "http://foto.falsa.invalid/1.jpg"; baixa = 0; }
  SUBCASE("20000 x 20000") {
    c.nuvem.foto_corpo = {0xFF, 0xD8, 0xFF, 0xC0, 0, 17, 8, 0x4E, 0x20, 0x4E, 0x20, 3, 1, 0x22, 0, 2, 0x11, 1, 3, 0x11, 1, 0xFF, 0xD9};
    espera = MotivoSemFoto::FormatoNaoSuportado;
  }
  SUBCASE("boa, mas com 600 KB") { c.nuvem.foto_corpo.assign(kFotoBaseline, kFotoBaseline + kFotoBaseline_n); c.nuvem.foto_corpo.resize(600 * 1024); }
  SUBCASE("cada consulta demora 7 s") {
    c.nuvem.resolver_demora = 7000; c.cenario(R"({"tipo":"foto","comportamento":"nunca"})");
    espera = MotivoSemFoto::TempoEsgotado; baixa = 0;
  }
  c.cenario(R"({"tipo":"tocar","via":"direto"})");
  Ms d = c.ate([&] { auto t = c.e().campainha.toque; return t && t->foto.estado == EstadoFoto::Indisponivel; }, 59000);
  CHECK(d >= 0);
  CHECK(d <= 46000);
  REQUIRE(c.e().campainha.toque);
  CHECK(c.e().campainha.toque->foto.motivo == espera);
  CHECK(c.nuvem.cont.foto == baixa);
}
TEST_CASE("V10: aviso valido, mas com mais de 64 KB, e descartado") {
  Casa c; REQUIRE(c.pronto());
  auto msg = [&](size_t n) {  // muitos pedaços pequenos: um texto único a ArduinoJson já recusaria sozinha
    std::string e;
    for (size_t i = 0; i < n / 101; ++i) e += "\"" + std::string(98, 'a') + "\",";
    return R"({"eventType":"devicePropertyChange","data":{"devId":"falso-campainha","enchimento":[)" + e + R"(0],"status":[{"code":"toque_falso","value":"x"}]}})";
  };
  c.n().ao_ws_texto(msg(70000)); c.avancar(200);
  CHECK_FALSE(c.e().campainha.toque.has_value());
  c.n().ao_ws_texto(msg(1000)); c.avancar(200);
  CHECK(c.e().campainha.toque.has_value());
}
TEST_CASE("V11: painel pareado mas adulterado nao manda no que e so do principal") {
  OpcoesPainel o; o.papel = "principal"; Casa a(o); REQUIRE(a.pronto());
  std::vector<uint8_t> k; REQUIRE(de_base64("AAECAwQFBgcICQoLDA0ODxAREhMUFRYXGBkaGxwdHh8=", k));
  const std::string n = "AAECAwQFBgcICQoLDA0ODw==";
  a.lan_saida.clear();
  a.n().ao_lan("#5", lan::escrever({false, false, "p2", n}));
  REQUIRE_FALSE(a.lan_saida.empty());
  lan::Ola r; REQUIRE(lan::ler(a.lan_saida.back().texto, r));
  lan::Sessao s; REQUIRE(s.abrir(std::string(k.begin(), k.end()), "p2", "p1", n, r.sorteio, true));
  a.n().ao_lan("#5", s.cifrar(R"({"t":"pronto","nome":"x"})")); a.avancar(200);
  auto pede = [&](const std::string& i) { a.n().ao_lan("#5", s.cifrar(R"({"t":"intencao","i":)" + i + "}")); a.avancar(200); };
  pede(R"({"v":1,"tipo":"criar_comodo","nome":"Porão"})");
  CHECK(a.e().comodos.size() == 4);  // a sessão vale: o que é da casa passa
  pede(R"({"v":1,"tipo":"mostrar_codigo_pareamento"})"); CHECK_FALSE(a.e().codigo_pareamento.has_value());
  pede(R"({"v":1,"tipo":"abrir_portal"})"); CHECK_FALSE(a.portal_aberto);
  pede(R"({"v":1,"tipo":"modo_diagnostico","ligado":true})"); CHECK_FALSE(a.e().diagnostico.ativo);
  pede(R"({"v":1,"tipo":"apagar_configuracao"})"); a.avancar(200); CHECK(a.cofre["chave"] == kChaveFalsa);
}
TEST_CASE("V12: o codigo de pareamento vence em 10 min") {
  Casa c; REQUIRE(c.pronto());
  c.mandar(R"({"v":1,"tipo":"mostrar_codigo_pareamento"})"); c.avancar(9 * 60000, 100);
  CHECK(c.e().codigo_pareamento.has_value());
  c.avancar(2 * 60000, 100);
  CHECK_FALSE(c.e().codigo_pareamento.has_value());
}
TEST_CASE("V13: painel com chave que vira secundario apaga a chave") {
  OpcoesPainel ob; ob.id = "p2"; ob.semente = 9;
  Casa a, b(ob);
  auto anda = [&](Ms q) { for (Ms i = 0; i < q; i += 20) { a.passo(20); b.passo(20); PainelFalso::trocar({&a, &b}); } };
  anda(60000);
  REQUIRE(b.cofre["chave"] == kChaveFalsa);
  a.mandar(R"({"v":1,"tipo":"mostrar_codigo_pareamento"})"); anda(100);
  REQUIRE(a.e().codigo_pareamento);
  b.mandar(R"({"v":1,"tipo":"abrir_portal"})");
  b.n().ao_portal({"Casa falsa", kSenhaFalsa, "", *a.e().codigo_pareamento, "", ""}); anda(20000);
  CHECK(b.e().conexao.estado == EstadoConexao::Pronto);
  CHECK(b.cofre["chave"].empty());
  CHECK(a.cofre["chave"] == kChaveFalsa);
}
TEST_CASE("V14: toque que chega antes da lista de aparelhos, logo ao ligar") {
  Casa c; REQUIRE(c.pronto());
  c.reiniciar(); c.passo(20);
  c.n().ao_ws_texto(R"({"eventType":"devicePropertyChange","data":{"devId":"falso-campainha","status":[{"code":"toque_falso","value":"x","time":)" + std::to_string(c.base_epoch + c.t) + "}]}}");
  c.passo(20);
  CHECK(c.e().campainha.toque.has_value());
  CHECK(c.sons == 1);
}
TEST_CASE("V15: o espelho desligou durante uma queda: o proximo toque ainda conta") {
  Casa c; REQUIRE(c.pronto()); c.avancar(70000);
  c.mandar(R"({"v":1,"tipo":"salvar_regra_toque","aparelho_id":"tuya:falso-espelho","codigo":"switch_1","comparacao":"subiu","alvo":null})");
  auto espelho = [&](bool v) { c.n().ao_ws_texto(R"({"eventType":"devicePropertyChange","data":{"devId":"falso-espelho","status":[{"code":"switch_1","value":)" + std::string(v ? "true" : "false") + R"(,"time":)" + std::to_string(c.base_epoch + c.t) + "}]}}"); };
  espelho(true); c.avancar(200);
  REQUIRE(c.e().campainha.toque.has_value());
  c.mandar(R"({"v":1,"tipo":"fechar_toque","toque_id":")" + c.e().campainha.toque->id + "\"}");
  c.cenario(R"({"tipo":"ws","acao":"fechar","codigo":1006})");  // aqui ele desligou e ninguém ficou sabendo
  REQUIRE(c.ate([&] { return c.nuvem.ws_aberto(); }, 5000) >= 0);
  c.avancar(15000);
  espelho(true); c.avancar(200);
  CHECK(c.e().campainha.toque.has_value());
}
TEST_CASE("V16: sem hora certa nada vai para a Tuya nos primeiros 30 s") {
  Casa c; c.hora_conhecida = false; c.reiniciar(); c.zera();
  c.avancar(25000);
  CHECK(c.nuvem.cont.total() == 0);  // o certificado não teria como ser conferido
  CHECK(c.e().conexao.estado == EstadoConexao::AcertandoHora);
  c.hora_conhecida = true; c.avancar(3000);
  CHECK(c.nuvem.cont.lista >= 1);
}

namespace {
bool ha_aviso(Casa& c, TipoAviso a) { return std::any_of(c.e().avisos.begin(), c.e().avisos.end(), [&](auto& x) { return x.tipo == a; }); }
void reenviar(Casa& c, const char* ssid = "Outra rede") { c.n().ao_portal({ssid, "senhanova1", "sk-AZoutrachave00", "", "", ""}); }
}  // namespace
TEST_CASE("V17: Wi-Fi ou chave que nao coube na memoria: vale o anterior e a tela diz") {
  std::string falha;
  SUBCASE("rede") { falha = "wifi_ssid"; }
  SUBCASE("senha") { falha = "wifi_senha"; }
  SUBCASE("chave") { falha = "chave"; }
  SUBCASE("tudo") { falha = "*"; }
  Casa c; REQUIRE(c.pronto());
  c.mandar(R"({"v":1,"tipo":"abrir_portal"})");
  int nao = 1;  // a memória recusa só o valor novo; devolver o antigo não precisa de espaço
  c.cofre_recusa = [&](const std::string& k) { return falha == "*" || (k == falha && nao-- > 0); };
  reenviar(c); c.avancar(500);
  REQUIRE(c.e().portal);
  CHECK(c.e().portal->passo == PassoPortal::NaoSalvou);
  auto intacto = [&] { CHECK(c.cofre["wifi_ssid"] == "Casa falsa"); CHECK(c.cofre["wifi_senha"] == kSenhaFalsa); CHECK(c.cofre["chave"] == kChaveFalsa); };
  intacto();
  CHECK(c.e().conexao.estado == EstadoConexao::Pronto);  // continuou no ar com o que valia
  c.mandar(R"({"v":1,"tipo":"fechar_portal"})"); c.avancar(1000); intacto();
  c.reiniciar(); CHECK(c.pronto());
}
TEST_CASE("V18: configuracao que nao coube: avisa, tenta de novo e o valor antigo fica") {
  Casa c; REQUIRE(c.pronto());
  std::string chave_cofre, intencao;
  SUBCASE("painel") { chave_cofre = "painel"; intencao = R"({"v":1,"tipo":"configurar_painel","brilho":33})"; }
  SUBCASE("comodos") { chave_cofre = "casa"; intencao = R"({"v":1,"tipo":"criar_comodo","nome":"Varanda"})"; }
  SUBCASE("campainha") { chave_cofre = "campainha"; intencao = R"({"v":1,"tipo":"permitir_foto","permitir":false})"; }
  std::string antes = c.cofre[chave_cofre];
  c.cofre_recusa = [&](const std::string& k) { return k == chave_cofre; };
  c.mandar(intencao); c.avancar(300);
  CHECK(c.cofre[chave_cofre] == antes);
  CHECK(ha_aviso(c, TipoAviso::NaoSalvou));
  c.avancar(120000); CHECK(ha_aviso(c, TipoAviso::NaoSalvou));
  c.cofre_recusa = nullptr;
  CHECK(c.ate([&] { return !ha_aviso(c, TipoAviso::NaoSalvou); }, 61000) >= 0);  // sozinho
  CHECK(c.cofre[chave_cofre] != antes);
}
TEST_CASE("V19: chave que nao saiu da memoria ao virar secundario sai depois") {
  OpcoesPainel ob; ob.id = "p2"; ob.semente = 9;
  Casa a, b(ob);
  auto anda = [&](Ms q) { for (Ms i = 0; i < q; i += 20) { a.passo(20); b.passo(20); PainelFalso::trocar({&a, &b}); } };
  anda(60000);
  a.mandar(R"({"v":1,"tipo":"mostrar_codigo_pareamento"})"); anda(100);
  b.mandar(R"({"v":1,"tipo":"abrir_portal"})");
  b.cofre_recusa = [](const std::string& k) { return k == "chave"; };
  b.n().ao_portal({"Casa falsa", kSenhaFalsa, "", *a.e().codigo_pareamento, "", ""}); anda(20000);
  CHECK(ha_aviso(b, TipoAviso::NaoSalvou));
  b.cofre_recusa = nullptr; anda(61000);
  CHECK(b.cofre["chave"].empty());
  CHECK_FALSE(ha_aviso(b, TipoAviso::NaoSalvou));
}
TEST_CASE("V20: faltou luz com o portal testando: volta a configuracao que funcionava") {
  Casa c; REQUIRE(c.pronto());
  c.mandar(R"({"v":1,"tipo":"abrir_portal"})");
  SUBCASE("dados novos errados") {
    c.senha_wifi_errada = true; reenviar(c); c.avancar(2000);
    c.senha_wifi_errada = false; c.reiniciar();
    CHECK(c.cofre["wifi_ssid"] == "Casa falsa"); CHECK(c.cofre["chave"] == kChaveFalsa);
    CHECK(c.pronto());
  }
  SUBCASE("dados novos certos ficam") {
    c.n().ao_portal({"Rede nova", kSenhaFalsa, kChaveFalsa, "", "", ""});
    REQUIRE(c.ate([&] { return c.e().portal && c.e().portal->passo == PassoPortal::Pronto; }, 60000) >= 0);
    c.reiniciar(); CHECK(c.cofre["wifi_ssid"] == "Rede nova");
    for (auto& [k, v] : c.cofre) if (k == "volta") CHECK(v.empty());  // sem cópia da chave sobrando
  }
}
TEST_CASE("V21: segundo painel que tenta uma chave ruim e desiste continua pareado") {
  OpcoesPainel ob; ob.id = "p2"; ob.papel = "secundario"; ob.semente = 9;
  OpcoesPainel oa; oa.papel = "principal";
  Casa a(oa), b(ob);
  auto anda = [&](Ms q) { for (Ms i = 0; i < q; i += 20) { a.passo(20); b.passo(20); PainelFalso::trocar({&a, &b}); } };
  anda(60000);
  REQUIRE(b.e().conexao.estado == EstadoConexao::Pronto);
  b.nuvem.aceita_chave = [](const std::string&) { return false; };
  b.mandar(R"({"v":1,"tipo":"abrir_portal"})");
  reenviar(b, "Casa falsa"); b.senha_wifi_errada = false; anda(20000);
  SUBCASE("cancela") { b.mandar(R"({"v":1,"tipo":"fechar_portal"})"); }
  SUBCASE("falta luz") { b.reiniciar(); }
  anda(60000);
  CHECK(b.e().papel == Papel::Secundario);
  CHECK(b.cofre["chave"].empty());
  CHECK(b.e().conexao.estado == EstadoConexao::Pronto);
}
