// Clima opcional, ciclo dos comandos e ajustes de movimento.
#include "clima.h"
#include "contrato_json.h"
#include "doctest.h"
#include "mundo_falso.h"
using namespace casa;
namespace {
RespostaHttp resp(const std::string& s, int st = 200) { RespostaHttp r; r.status = st; r.corpo.assign(s.begin(), s.end()); return r; }
Erro mandar(PainelFalso& p, const char* j) { Intencao i; Erro e = ler_intencao(j, i); return e == Erro::Nenhum ? p.n().executar(i) : e; }
}
TEST_CASE("open-meteo: enderecos e respostas reais, vazias e com erro") {
  CHECK(openmeteo::url_busca("São José&x=1") == "https://geocoding-api.open-meteo.com/v1/search?count=6&language=pt&format=json&name=S%C3%A3o%20Jos%C3%A9%26x%3D1");
  CHECK(openmeteo::url_agora(-23.96083, 1).find("latitude=-23.96&longitude=1.00&current=temperature_2m,weather_code,is_day&daily=weather_code,temperature_2m_max,temperature_2m_min&timezone=auto&forecast_days=5&timeformat=unixtime") != std::string::npos);
  openmeteo::Agora a;
  CHECK(openmeteo::ler_agora(resp(R"({"latitude":38.746044,"longitude":-9.175565,"timezone":"GMT","current_units":{"temperature_2m":"°C"},"current":{"time":1798262100,"interval":900,"temperature_2m":7.7,"weather_code":0,"is_day":0}})"), a));
  CHECK(a.graus == doctest::Approx(7.7)); CHECK_FALSE(a.dia); CHECK(a.quando_s == 1798262100);
  CHECK_FALSE(openmeteo::ler_agora(resp(R"({"error":true,"reason":"x"})", 400), a));
  CHECK_FALSE(openmeteo::ler_agora(resp(R"({"current":{"temperature_2m":null,"weather_code":1}})"), a));
  CHECK_FALSE(openmeteo::ler_agora(resp("<html>"), a));
  std::vector<Cidade> v;
  CHECK(openmeteo::ler_cidades(resp(R"({"generationtime_ms":0.09425})"), v)); CHECK(v.empty());
  CHECK(openmeteo::ler_cidades(resp(R"({"results":[{"name":"A","latitude":-23.9,"longitude":-46.3,"admin1":"São Paulo","country":"Brasil"},{"name":"B"},{"name":"C","latitude":999,"longitude":0}]})"), v));
  REQUIRE(v.size() == 1); CHECK(v[0].regiao == "São Paulo, Brasil");
  CHECK_FALSE(openmeteo::ler_cidades(resp("[]"), v));
  CHECK(ceu_de(95) == TempoCeu::Tempestade); CHECK(ceu_de(42) == TempoCeu::Desconhecido);
}
TEST_CASE("clima: sem cidade nao pede nada; a pessoa escolhe; envelhece e some") {
  PainelFalso p; p.avancar(120000);
  CHECK(p.nuvem.cont.clima == 0);
  CHECK_FALSE(p.e().clima.configurado); CHECK_FALSE(p.e().clima.valido);
  CHECK(mandar(p, R"({"v":1,"tipo":"buscar_cidade","nome":"Nada"})") == Erro::Nenhum); p.avancar(1000);
  CHECK(p.e().clima.busca == BuscaCidade::NadaEncontrado);
  CHECK(mandar(p, R"({"v":1,"tipo":"buscar_cidade","nome":"Cidade Falsa"})") == Erro::Nenhum); p.avancar(1000);
  REQUIRE(p.e().clima.cidades.size() == 3);
  CHECK(p.nuvem.cont.clima == 2);  // só as buscas: homônimas não se adivinham
  CHECK(mandar(p, R"({"v":1,"tipo":"escolher_cidade","indice":9})") == Erro::CampoInvalido);
  CHECK(mandar(p, R"({"v":1,"tipo":"escolher_cidade","indice":1})") == Erro::Nenhum); p.avancar(1000);
  CHECK(p.e().clima.valido); CHECK(p.e().clima.graus == 23); CHECK(p.e().clima.ceu == TempoCeu::Parcial);
  int n = p.nuvem.cont.clima; p.avancar(3600000, 100); CHECK(p.nuvem.cont.clima - n == 2);
  p.cenario(R"({"tipo":"clima","comportamento":"falha"})"); p.avancar(7100000, 100);
  CHECK(p.e().clima.valido); n = p.nuvem.cont.clima;
  p.avancar(1900000, 100); CHECK_FALSE(p.e().clima.valido); CHECK(p.e().clima.configurado);
  CHECK(p.nuvem.cont.clima - n <= 3);
  CHECK_FALSE(p.nuvem.foto_com_chave);
  p.reiniciar(); p.cenario(R"({"tipo":"clima","comportamento":"normal","graus":-0.4})"); p.avancar(20000);
  CHECK(p.e().clima.valido); CHECK(p.e().clima.graus == 0); CHECK(p.e().clima.cidade == "Cidade Falsa");
  mandar(p, R"({"v":1,"tipo":"escolher_cidade","indice":-1})"); p.avancar(100); CHECK_FALSE(p.e().clima.configurado);
}
TEST_CASE("clima: cidade digitada no portal vira lista para escolher; sem hora nao sai") {
  OpcoesPainel o; o.configurado = false; PainelFalso p(o); p.avancar(100);
  p.cenario(R"({"tipo":"portal_enviar","resultado":"ok","cidade":"Cidade Falsa"})"); p.avancar(20000);
  CHECK(p.e().clima.busca == BuscaCidade::Escolher);
  PainelFalso q; q.hora_conhecida = false; q.reiniciar(); q.avancar(60000);
  mandar(q, R"({"v":1,"tipo":"buscar_cidade","nome":"Cidade Falsa"})"); q.avancar(5000);
  CHECK(q.nuvem.cont.clima == 0);
}
TEST_CASE("clima: o secundario recebe do principal e nao pede sozinho") {
  OpcoesPainel a, b; a.papel = "principal"; b.id = "p2"; b.papel = "secundario"; b.semente = 7;
  PainelFalso p(a), s(b);
  auto anda = [&](Ms m) { for (Ms i = 0; i < m; i += 20) { p.passo(20); s.passo(20); PainelFalso::trocar({&p, &s}); } };
  anda(30000);
  CHECK(mandar(s, R"({"v":1,"tipo":"buscar_cidade","nome":"Cidade Falsa"})") == Erro::Nenhum); anda(1500);
  REQUIRE(s.e().clima.cidades.size() == 3);
  CHECK(mandar(s, R"({"v":1,"tipo":"escolher_cidade","indice":0})") == Erro::Nenhum); anda(1500);
  CHECK(s.e().clima.valido); CHECK(s.e().clima.graus == 23); CHECK(s.e().clima.dias.size() == 5); CHECK(s.nuvem.cont.clima == 0);
}
TEST_CASE("ciclo do comando: parado, pendente, confirmado, parado; e falhou") {
  PainelFalso p; p.avancar(30000);
  auto c = [&] { return ciclo(*achar_controle(*achar_aparelho(p.e().aparelhos, "tuya:falso-luz-2"), "switch_led")); };
  auto liga = [&] { REQUIRE(mandar(p, R"({"v":1,"tipo":"definir","aparelho_id":"tuya:falso-luz-2","codigo":"switch_led","valor":true})") == Erro::Nenhum); };
  std::vector<Ciclo> v{c()};
  liga();
  for (int i = 0; i < 300; ++i) { if (c() != v.back()) v.push_back(c()); p.passo(20); }
  CHECK(v == std::vector<Ciclo>{Ciclo::Parado, Ciclo::Pendente, Ciclo::Confirmado, Ciclo::Parado});
  p.cenario(R"({"tipo":"mudou_fora","aparelho_id":"falso-luz-2","codigo":"switch_led","valor":false})"); p.avancar(40);
  CHECK(c() == Ciclo::Parado);  // mudou por fora: não é comando daqui
  p.cenario(R"({"tipo":"comando","comportamento":"erro"})"); v = {c()}; liga();
  for (int i = 0; i < 600; ++i) { if (c() != v.back()) v.push_back(c()); p.passo(20); }
  CHECK(v == std::vector<Ciclo>{Ciclo::Parado, Ciclo::Pendente, Ciclo::Falhou, Ciclo::Parado});
}
TEST_CASE("brilho so quando o aparelho informa; ajustes de movimento guardados") {
  PainelFalso p;
  std::vector<Aparelho> sem(1); CHECK_FALSE(brilho_pct(sem[0]).has_value());
  p.avancar(30000);
  CHECK(brilho_pct(*achar_aparelho(p.e().aparelhos, "tuya:falso-luz-1")) == 50);
  CHECK_FALSE(brilho_pct(*achar_aparelho(p.e().aparelhos, "tuya:falso-duplo")).has_value());
  CHECK_FALSE(p.e().painel_cfg.reduzir_animacoes);
  CHECK(mandar(p, R"({"v":1,"tipo":"configurar_painel","reduzir_animacoes":true,"transicoes_simples":true})") == Erro::Nenhum);
  p.reiniciar();
  CHECK(p.e().painel_cfg.reduzir_animacoes); CHECK(p.e().painel_cfg.transicoes_simples);
  std::string j = estado_para_json(p.e());
  CHECK(j.find("\"reduzir_animacoes\":true") != std::string::npos);
  CHECK(j.find("\"brilho_pct\"") != std::string::npos);
}
TEST_CASE("aparencia noturna: das 20h as 6h, guardada, e so com hora certa") {
  PainelCfg c;  // Brasília
  const int64_t h = 3600000;
  CHECK(de_noite(c, 23 * h)); CHECK_FALSE(de_noite(c, 23 * h - 60000)); CHECK(de_noite(c, 9 * h - 60000)); CHECK_FALSE(de_noite(c, 9 * h));
  CHECK_FALSE(de_noite(c, 0)); c.noite = false; CHECK_FALSE(de_noite(c, 23 * h));
  PainelFalso p; p.avancar(1000); CHECK(p.e().painel_cfg.noite);
  CHECK(mandar(p, R"({"v":1,"tipo":"configurar_painel","noite":false})") == Erro::Nenhum);
  p.reiniciar(); CHECK_FALSE(p.e().painel_cfg.noite);
  CHECK(estado_para_json(p.e()).find("\"noite\":false") != std::string::npos);
  Intencao i, volta; i.tipo = Intencao::Tipo::ConfigurarPainel; i.noite = true;
  CHECK(ler_intencao(intencao_para_json(i), volta) == Erro::Nenhum); CHECK(volta.noite == true);
}
TEST_CASE("previsao: dias no fuso da cidade; sem ela o clima de agora continua") {
  openmeteo::Agora a;
  // 26/12/2026 (sábado) à meia-noite de Brasília = 1798254000
  CHECK(openmeteo::ler_agora(resp(R"({"utc_offset_seconds":-10800,"current":{"time":1798262100,"temperature_2m":24,"weather_code":2,"is_day":1},"daily":{"time":[1798254000,1798340400,1798426800],"weather_code":[2,null,61],"temperature_2m_max":[28.4,30,26],"temperature_2m_min":[18.6,20,18]}})"), a));
  REQUIRE(a.dias.size() == 2); CHECK((a.dias[0].dia + 4) % 7 == 6); CHECK((a.dias[1].dia + 4) % 7 == 1);
  CHECK(openmeteo::ler_agora(resp(R"({"utc_offset_seconds":32400,"current":{"time":1798262100,"temperature_2m":4,"weather_code":2},"daily":{"time":[1798210800],"weather_code":[2],"temperature_2m_max":[8],"temperature_2m_min":[1]}})"), a));
  REQUIRE(a.dias.size() == 1); CHECK((a.dias[0].dia + 4) % 7 == 6);  // a leste, meia-noite cai no dia anterior em UTC
  CHECK(openmeteo::ler_agora(resp(R"({"current":{"time":1,"temperature_2m":4,"weather_code":2},"daily":{"time":"x"}})"), a)); CHECK(a.dias.empty());
  PainelFalso p; p.avancar(30000);
  mandar(p, R"({"v":1,"tipo":"buscar_cidade","nome":"Cidade Falsa"})"); p.avancar(1000);
  mandar(p, R"({"v":1,"tipo":"escolher_cidade","indice":0})"); p.avancar(1000);
  REQUIRE(p.e().clima.dias.size() == 5); CHECK(p.e().clima.dias[0].maxima == 28); CHECK(p.e().clima.dias[0].minima == 19);
  for (size_t k = 1; k < 5; ++k) CHECK(p.e().clima.dias[k].semana == (p.e().clima.dias[k - 1].semana + 1) % 7);
  CHECK(estado_para_json(p.e()).find("\"dias\":[{\"semana\"") != std::string::npos);
  p.cenario(R"({"tipo":"clima","comportamento":"sem_previsao"})"); p.avancar(1900000, 100);
  CHECK(p.e().clima.valido); CHECK(p.e().clima.dias.empty());
}
