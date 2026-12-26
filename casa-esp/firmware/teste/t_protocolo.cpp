// Leitura e montagem conforme docs/02-verificacao.md §6.
#include "contrato_json.h"
#include "doctest.h"
#include "foto.h"
#include "orcamento.h"
#include "registro.h"
#include "texto.h"
#include "tuya_protocolo.h"
using namespace casa;
using tuya::Falha;

static RespostaHttp http(const std::string& s, int st = 200) {
  RespostaHttp r;
  r.status = st;
  r.corpo.assign(s.begin(), s.end());
  return r;
}

TEST_CASE("regiao pelo prefixo da chave, sem adivinhar") {
  tuya::Regiao r;
  CHECK(tuya::conferir_chave("sk-AZabcdefgh", &r) == tuya::FormatoChave::Ok);
  CHECK(std::string(r.rest) == "https://openapi.tuyaus.com");
  CHECK(std::string(r.ws) == "wss://wsmsgs.iot-wus.com");
  CHECK(tuya::conferir_chave("sk-UEabcdefgh", &r) == tuya::FormatoChave::Ok);
  CHECK(std::string(r.rest) == "https://openapi-ueaz.tuyaus.com");
  CHECK(tuya::conferir_chave("sk-ZZabcdefgh") == tuya::FormatoChave::RegiaoDesconhecida);
  CHECK(tuya::conferir_chave("sk-azabcdefgh") == tuya::FormatoChave::RegiaoDesconhecida);
  CHECK(tuya::conferir_chave("AZabcdefgh") == tuya::FormatoChave::Malformada);
  CHECK(tuya::conferir_chave("sk-AZ") == tuya::FormatoChave::Malformada);
  CHECK(tuya::conferir_chave("sk-AZabc\r\nX: y") == tuya::FormatoChave::Malformada);
  CHECK(tuya::aparar("  sk-AZabc \n") == "sk-AZabc");
}

TEST_CASE("envelope: success manda, code pode ser numero ou texto") {
  auto e = tuya::ler_envelope(http(R"({"code":1010,"msg":"token invalid","success":false})"));
  CHECK(e.falha == Falha::Chave);
  CHECK(e.codigo == "1010");
  e = tuya::ler_envelope(http(R"({"code":"DEVICE_NOT_EXIST_V2","success":false})"));
  CHECK(e.falha == Falha::Recusada);
  CHECK(e.codigo == "DEVICE_NOT_EXIST_V2");
  CHECK(tuya::ler_envelope(http(R"({"success":true,"result":{}})")).ok());
  CHECK(tuya::ler_envelope(http(R"({"success":true,"resu)")).falha == Falha::Invalida);
  CHECK(tuya::ler_envelope(http("<html>")).falha == Falha::Invalida);
  CHECK(tuya::ler_envelope(http("[]")).falha == Falha::Invalida);
  CHECK(tuya::ler_envelope(http("", 0)).falha == Falha::Rede);
  CHECK(tuya::ler_envelope(http("{}", 429)).falha == Falha::Limite);
  CHECK(tuya::ler_envelope(http("nada", 502)).falha == Falha::Servidor);
  CHECK(tuya::ler_envelope(http("", kStatusLimitado)).falha == Falha::NaoSaiu);
}

TEST_CASE("lista, detalhe e modelo") {
  std::vector<tuya::Resumo> v;
  auto e = tuya::ler_envelope(http(
      R"({"success":true,"result":{"devices":[{"category":"dj","category_name":"Light Source","device_id":"0620068884f3eb414579","name":"Luz 😀 da cozinha","online":true},{"device_id":"../../x","name":"malicioso"},{"device_id":"abc"}],"total":3}})"));
  REQUIRE(tuya::ler_lista(e, v));
  REQUIRE(v.size() == 2);
  CHECK(v[0].nome == "Luz da cozinha");
  CHECK(v[1].nome == "Aparelho sem nome");
  CHECK_FALSE(tuya::ler_lista(tuya::ler_envelope(http(R"({"success":true,"result":null})")), v));

  tuya::Detalhe d;
  e = tuya::ler_envelope(http(
      R"({"success":true,"t":1773473029779,"result":{"online":true,"properties":{"bright_value":100,"switch_led":true,"work_mode":"colour","x":{"a":1}}}})"));
  REQUIRE(tuya::ler_detalhe(e, d));
  CHECK(d.existe);
  CHECK(d.propriedades.size() == 3);
  CHECK(e.t == 1773473029779);
  REQUIRE(tuya::ler_detalhe(tuya::ler_envelope(http(R"({"success":true,"result":null})")), d));
  CHECK_FALSE(d.existe);

  JsonDocument m, env;
  deserializeJson(m, R"({"modelId":"1","services":[{"properties":[
    {"code":"switch_led","name":"Switch","accessMode":"rw","typeSpec":{"type":"bool"}},
    {"code":"bright_value","accessMode":"rw","typeSpec":{"type":"value","min":10,"max":1000,"step":1}},
    {"code":"mode","accessMode":"rw","typeSpec":{"type":"enum","range":["auto","cold"]}},
    {"code":"estado","accessMode":"ro","typeSpec":{"type":"bool"}},
    {"code":"dados","accessMode":"rw","typeSpec":{"type":"raw"}},
    {"code":"semfaixa","accessMode":"rw","typeSpec":{"type":"value"}}]}]})");
  std::string t;
  serializeJson(m, t);
  env["success"] = true;
  env["result"]["model"] = t;  // JSON dentro de texto, como na API
  std::string s;
  serializeJson(env, s);
  std::vector<Controle> c;
  REQUIRE(tuya::ler_modelo(tuya::ler_envelope(http(s)), c));
  REQUIRE(c.size() == 5);
  CHECK(c[0].tipo == TipoControle::Liga);
  CHECK(c[1].maximo == 1000);
  CHECK(c[2].opcoes.size() == 2);
  CHECK(c[3].tipo == TipoControle::SoLeitura);
  CHECK(c[4].tipo == TipoControle::SoLeitura);
  CHECK(tuya::escolher_principal(c) == "switch_led");
  CHECK_FALSE(tuya::ler_modelo(tuya::ler_envelope(http(R"({"success":true,"result":{"model":"{\"serv"}})")), c));
}

TEST_CASE("principal: switch_led, switch, contem switch; nunca um bool qualquer") {
  auto c = [](const char* n) { Controle x; x.codigo = n; x.tipo = TipoControle::Liga; return x; };
  CHECK(tuya::escolher_principal({c("do_not_disturb")}).empty());
  CHECK(tuya::escolher_principal({c("switch_1"), c("switch_2")}) == "switch_1");
  CHECK(tuya::escolher_principal({c("switch_1"), c("switch")}) == "switch");
}

TEST_CASE("corpos dos POST sao JSON dentro de texto") {
  CHECK(tuya::corpo_comando("switch_led", Valor(true)) == R"({"properties":"{\"switch_led\":true}"})");
  CHECK(tuya::corpo_comando("m", Valor(std::string("a\"b"))) == R"({"properties":"{\"m\":\"a\\\"b\"}"})");
  CHECK(tuya::corpo_alocar("abc") == R"({"capture_json":"{\"device_id\":\"abc\",\"capture_type\":\"PIC\",\"pic_count\":1}"})");
  CHECK(tuya::corpo_resolver("abc", {true, "b", "/o", "k"}).find("user_privacy_consent_accepted\\\":true") != std::string::npos);
  CHECK(tuya::url_comando("https://x", "id1") == "https://x/v1.0/end-user/devices/id1/shadow/properties/issue");
  CHECK(tuya::url_alocar("https://x", "id1") == "https://x/v1.0/end-user/ipc/id1/capture/allocate");
}

TEST_CASE("foto: ACCEPTED e READY servem; pronta so com url") {
  tuya::Resolucao r;
  auto le = [&](const char* s) { return tuya::ler_resolucao(tuya::ler_envelope(http(s)), r); };
  REQUIRE(le(R"({"success":true,"result":{"status":"ACCEPTED","decrypt_image_url":"https://a"}})"));
  CHECK(r.url == "https://a");
  REQUIRE(le(R"({"success":true,"result":{"status":"READY","decrypt_image_url":"https://a"}})"));
  CHECK(r.url == "https://a");
  REQUIRE(le(R"({"success":true,"result":{"status":"NOT_READY","decrypt_image_url":"https://a"}})"));
  CHECK(r.pendente);
  CHECK(r.url.empty());
  REQUIRE(le(R"({"success":true,"result":{"status":"READY"}})"));
  CHECK(r.url.empty());
  tuya::Alocacao a;
  REQUIRE(tuya::ler_alocacao(tuya::ler_envelope(http(R"({"success":true,"result":{"success":false,"status":"REJECTED"}})")), a));
  CHECK_FALSE(a.aceita);
}

TEST_CASE("WebSocket: data.status e lista num evento e texto no outro") {
  using T = tuya::MensagemWs::Tipo;
  auto m = tuya::ler_ws(R"({"data":{"devId":"a","status":[{"code":"led_switch","value":true,"time":1773668532000},{"code":"z","value":{"b":1}}]},"eventType":"devicePropertyChange"})");
  CHECK(m.tipo == T::Propriedades);
  REQUIRE(m.eventos.size() == 2);
  CHECK(m.eventos[0].quando_ms == 1773668532000);
  m = tuya::ler_ws(R"({"data":{"devId":"a","status":"offline","time":1},"eventType":"onlineStatusChange"})");
  CHECK(m.tipo == T::Online);
  CHECK_FALSE(m.online);
  CHECK(tuya::ler_ws(R"({"data":{"devId":"a","status":"online"},"eventType":"devicePropertyChange"})").tipo == T::Desconhecida);
  CHECK(tuya::ler_ws(R"({"errorCode":"X","errorMsg":"y"})").tipo == T::Erro);
  CHECK(tuya::ler_ws(R"({"success":false})").tipo == T::Erro);
  CHECK(tuya::ler_ws(R"({"data":{"devId":"a"},"eventType":"novidade"})").tipo == T::Desconhecida);
  CHECK(tuya::ler_ws("{\"data\":").tipo == T::Invalida);
  for (int c : {1002, 1003, 1008, 1011}) CHECK(tuya::fechamento_fatal(c));
  CHECK_FALSE(tuya::fechamento_fatal(1006));
}

TEST_CASE("redator apaga segredos") {
  std::string s = redigir(R"(GET https://x.com/a?tok=123&b=4 Authorization: Bearer sk-AZabc-9 {"encryption_key":"abc","senha":"qwe rty","n":1})");
  for (const char* p : {"tok=123", "AZabc", "abc\"", "qwe", "rty"}) CHECK_MESSAGE(s.find(p) == std::string::npos, s);
  CHECK(s.find("https://x.com/a") != std::string::npos);
  CHECK(s.find("\"n\":1") != std::string::npos);
  CHECK(redigir(R"({\"encryption_key\":\"abc123\",\"x\":1})").find("abc123") == std::string::npos);
  CHECK(id_curto("0620068884f3eb414579") == "0620…4579");
}

TEST_CASE("nomes: acentos ficam, emoji sai, acento solto junta") {
  CHECK(limpar_nome("Saída 😀 fim") == "Saída fim");
  CHECK(limpar_nome("Cafe\xCC\x81 a\xCC\x83o C\xCC\xA7") == "Café ão Ç");
  CHECK(limpar_nome("\xFF\xC3") == "");
  CHECK(limpar_nome("abcdef", 4) == "abc…");
}

TEST_CASE("base64, hora e codigo de pareamento") {
  std::vector<uint8_t> v;
  for (std::string s : {"", "a", "ab", "abc", "abcd"}) {
    REQUIRE(de_base64(base64((const uint8_t*)s.data(), s.size()), v));
    CHECK(std::string(v.begin(), v.end()) == s);
  }
  CHECK_FALSE(de_base64("a", v));
  CHECK_FALSE(de_base64("a*==", v));
  CHECK(minutos_do_dia("22:30") == 1350);
  CHECK(minutos_do_dia("24:00") == -1);
  CHECK(minutos_do_dia("2:00") == -1);
  CHECK(normalizar_codigo("abcd-efgh jkmn-pqrs") == "ABCDEFGHJKMNPQRS");
  CHECK(normalizar_codigo("oil0000000000000") == "0110000000000000");
  CHECK(normalizar_codigo("curto").empty());
}

TEST_CASE("intensidade em % vai e volta dentro da faixa") {
  Controle c;
  c.tipo = TipoControle::Faixa;
  c.minimo = 10; c.maximo = 1000;
  CHECK(para_pct(c, 10) == 1);
  CHECK(para_pct(c, 1000) == 100);
  CHECK(para_pct(c, 500) == 50);
  for (int p = 1; p <= 100; ++p) CHECK(para_pct(c, de_pct(c, p)) == p);
  c.passo = 7;
  for (int p = 0; p <= 100; ++p) {
    int64_t v = de_pct(c, p);
    CHECK(v >= 10);
    CHECK(v <= 1000);
    CHECK((v - 10) % 7 == 0);
  }
}

TEST_CASE("jpeg: cabecalho e caixa") {
  const uint8_t ruim[] = {0xFF, 0xD8, 0xFF, 0xC0, 0, 1};
  CHECK_FALSE(ler_info_jpeg(ruim, sizeof ruim).valido);
  int l, a;
  REQUIRE(caber(640, 480, 352, 264, l, a));
  CHECK(l == 352); CHECK(a == 264);
  REQUIRE(caber(1600, 1200, 352, 264, l, a));
  CHECK(l * 8 >= 1600);
  REQUIRE(caber(480, 640, 352, 264, l, a));
  CHECK(a == 264); CHECK(l == 192);
  CHECK_FALSE(caber(4, 4, 352, 264, l, a));
  CHECK_FALSE(caber(1600, 30, 352, 264, l, a));
}

TEST_CASE("contrato: toda intencao do doc 03 e aceita; as erradas, recusadas") {
  const char* boas = R"([
  { "v": 1, "tipo": "definir", "aparelho_id": "falso-luz-1", "codigo": "switch_led", "valor": false },
  { "v": 1, "tipo": "apagar_tudo", "comodo_id": null },
  { "v": 1, "tipo": "silenciar", "toque_id": "t-9f2c" },
  { "v": 1, "tipo": "fechar_toque", "toque_id": "t-9f2c" },
  { "v": 1, "tipo": "testar_campainha" },
  { "v": 1, "tipo": "escolher_campainha", "aparelho_id": "falso-campainha" },
  { "v": 1, "tipo": "aprender_campainha", "acao": "comecar" },
  { "v": 1, "tipo": "salvar_regra_toque", "aparelho_id": "falso-espelho", "codigo": "switch_1", "comparacao": "subiu", "alvo": null },
  { "v": 1, "tipo": "permitir_foto", "permitir": true },
  { "v": 1, "tipo": "criar_comodo", "nome": "Cozinha" },
  { "v": 1, "tipo": "renomear_comodo", "comodo_id": "c1", "nome": "Sala de estar" },
  { "v": 1, "tipo": "apagar_comodo", "comodo_id": "c3" },
  { "v": 1, "tipo": "organizar", "aparelho_id": "falso-luz-1", "comodo_id": "c1", "icone": "lampada", "oculto": false, "fora_do_apagar_tudo": false, "principal": "switch_led" },
  { "v": 1, "tipo": "configurar_painel", "nome": "Painel da sala", "comodo_id": "c1", "brilho": 80, "volume": 70, "repouso_s": 60, "pede_foto": true },
  { "v": 1, "tipo": "definir_silencio", "ativo": true, "de": "22:00", "ate": "07:00" },
  { "v": 1, "tipo": "atualizar_aparelhos" }, { "v": 1, "tipo": "tentar_de_novo" }, { "v": 1, "tipo": "mostrar_codigo_pareamento" },
  { "v": 1, "tipo": "definir_reserva", "painel_id": "p2", "reserva": true },
  { "v": 1, "tipo": "remover_painel", "painel_id": "p2" },
  { "v": 1, "tipo": "modo_diagnostico", "ativo": true }, { "v": 1, "tipo": "abrir_portal" }, { "v": 1, "tipo": "apagar_configuracao" }])";
  JsonDocument d;
  REQUIRE(!deserializeJson(d, boas));
  CHECK(d.size() == 23);
  for (JsonObjectConst o : d.as<JsonArrayConst>()) {
    Intencao i, j;
    std::string tipo = o["tipo"];
    CAPTURE(tipo);
    CHECK(ler_intencao(o, i) == Erro::Nenhum);
    CHECK(ler_intencao(intencao_para_json(i), j) == Erro::Nenhum);  // ida e volta
    CHECK(intencao_para_json(i) == intencao_para_json(j));
  }
  Intencao i;
  CHECK(ler_intencao("{", i) == Erro::JsonInvalido);
  CHECK(ler_intencao(R"({"v":2,"tipo":"definir"})", i) == Erro::Versao);
  CHECK(ler_intencao(R"({"v":1,"tipo":"explodir"})", i) == Erro::TipoDesconhecido);
  CHECK(ler_intencao(R"({"v":1,"tipo":"definir","aparelho_id":"a"})", i) == Erro::CampoInvalido);
  CHECK(ler_intencao(R"({"v":1,"tipo":"definir_silencio","ativo":true,"de":"25:00","ate":"07:00"})", i) == Erro::CampoInvalido);
  CHECK(resposta_json(Erro::AparelhoDesconhecido) == R"({"ok":false,"erro":"aparelho_desconhecido"})");
  CHECK(resposta_json(Erro::Nenhum) == R"({"ok":true})");
}
