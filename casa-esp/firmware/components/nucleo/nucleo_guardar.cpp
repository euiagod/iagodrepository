// O que sobrevive a desligar. Nenhuma foto, nenhum valor de aparelho.
#include <algorithm>
#include "interno.h"
#include "tempos.h"

namespace casa {
using namespace tempos;
namespace {
std::string texto(const JsonDocument& d) {
  std::string s;
  serializeJson(d, s);
  return s;
}
std::string nome_modelo(const std::string& id) {
  char b[32];
  snprintf(b, sizeof b, "m%08lx", (unsigned long)fnv1a(id));
  return b;
}
}  // namespace

bool Nucleo::Interno::guardar(const char* k, const std::string& v) {
  bool certo = p.cofre.gravar(k, v);
  if (certo) {
    if (a_gravar.erase(k)) sujo = true;
  } else {
    if (a_gravar.empty()) regravar_em = agora() + kRegravar;
    a_gravar[k] = v;
    erro(std::string("Nao consegui gravar ") + k);
  }
  return certo;
}
void Nucleo::Interno::passo_guardar() {
  if (a_gravar.empty() || agora() < regravar_em) return;
  regravar_em = agora() + kRegravar;
  for (auto& [k, v] : std::map(a_gravar)) guardar(k.c_str(), v);
}
void Nucleo::Interno::desfazer_teste() {
  JsonDocument d;
  if (deserializeJson(d, cofre("volta")) || !d["ssid"].is<const char*>()) return;
  bool a = guardar("wifi_ssid", d["ssid"] | ""), b = guardar("wifi_senha", d["senha"] | ""), c = guardar("chave", d["chave"] | "");
  if (a && b && c) guardar("volta", "");
}

void Nucleo::Interno::carregar() {
  desfazer_teste();
  JsonDocument d;
  deserializeJson(d, cofre("painel"));
  id = d["id"] | "";
  if (id.empty()) id = "p" + hex_aleatorio(p.aleatorio, 4);
  nome = d["nome"] | "Painel";
  comodo_id = d["comodo"] | "";
  cfg.brilho = std::clamp(d["brilho"] | 80, 5, 100);
  cfg.volume = std::clamp(d["volume"] | 70, 0, 100);
  cfg.repouso_s = std::clamp(d["repouso"] | 60, 15, 3600);
  cfg.pede_foto = d["pede_foto"] | true;
  cfg.fuso_min = std::clamp(d["fuso"] | -180, -720, 840);
  cfg.reduzir_animacoes = d["calmo"] | false;
  cfg.transicoes_simples = d["simples"] | false;
  cfg.destaque = (Destaque)std::clamp(d["cor"] | 0, 0, 1);
  cfg.silencio.ativo = d["sil"] | false;
  cfg.silencio.de = d["sil_de"] | "22:00";
  cfg.silencio.ate = d["sil_ate"] | "07:00";
  Papel papel = (Papel)std::clamp(d["papel"] | 0, 0, 2);
  JsonDocument q;
  deserializeJson(q, cofre("pares"));
  pn.carregar(q.as<JsonObjectConst>());
  pn.iniciar(id, papel);
  if ((d["id"] | "")[0] == 0) salvar_painel();
  JsonDocument g;
  deserializeJson(g, cofre("decks"));
  decks = ler_decks(g.as<JsonArrayConst>());
  JsonDocument c;
  deserializeJson(c, cofre("campainha"));
  ler_campainha(c.as<JsonObjectConst>());
  JsonDocument k;
  deserializeJson(k, cofre("casa"));
  ler_casa(k.as<JsonObjectConst>());
}

void Nucleo::Interno::salvar_painel() {
  JsonDocument d;
  d["id"] = id;
  d["nome"] = nome;
  d["comodo"] = comodo_id;
  d["brilho"] = cfg.brilho;
  d["volume"] = cfg.volume;
  d["repouso"] = cfg.repouso_s;
  d["pede_foto"] = cfg.pede_foto;
  d["fuso"] = cfg.fuso_min;
  d["calmo"] = cfg.reduzir_animacoes;
  d["simples"] = cfg.transicoes_simples;
  d["cor"] = (int)cfg.destaque;
  d["sil"] = cfg.silencio.ativo;
  d["sil_de"] = cfg.silencio.de;
  d["sil_ate"] = cfg.silencio.ate;
  d["papel"] = (int)pn.papel();
  guardar("painel", texto(d));
}
void Nucleo::Interno::salvar_decks() {
  JsonDocument d;
  JsonArray a = d.to<JsonArray>();
  for (auto& x : decks) if (x.tipo == TipoDeck::Grade) por(a.add<JsonObject>(), x);
  guardar("decks", texto(d));
}
void Nucleo::Interno::salvar_pares() {
  JsonDocument d;
  pn.guardar(d.to<JsonObject>());
  guardar("pares", texto(d));
  salvar_painel();  // o papel anda junto
}

void Nucleo::Interno::por_campainha(JsonObject d) const {
  d["id"] = campainha_id;
  if (foto_permitida) { d["foto"] = *foto_permitida; d["foto_em"] = consentimento_ms; }
  if (auto& r = regra.regra()) {
    JsonObject g = d["regra"].to<JsonObject>();
    g["ap"] = r->aparelho_id;
    g["cod"] = r->codigo;
    g["cmp"] = (int)r->comparacao;
    if (r->alvo) por_valor(g["alvo"].to<JsonVariant>(), r->alvo);
  }
}
void Nucleo::Interno::ler_campainha(JsonObjectConst d) {
  campainha_id = d["id"] | "";
  foto_permitida.reset();
  if (d["foto"].is<bool>()) foto_permitida = d["foto"].as<bool>();
  consentimento_ms = d["foto_em"] | (int64_t)0;
  std::optional<RegraToque> r;
  if (JsonObjectConst g = d["regra"]; g) {
    r = RegraToque{};
    r->aparelho_id = g["ap"] | "";
    r->codigo = g["cod"] | "";
    r->comparacao = (Comparacao)std::clamp(g["cmp"] | 0, 0, 2);
    r->alvo = ler_valor(g["alvo"]);
  }
  regra.regra(std::move(r));
}
void Nucleo::Interno::salvar_campainha() {
  JsonDocument d;
  por_campainha(d.to<JsonObject>());
  guardar("campainha", texto(d));
}

void Nucleo::Interno::por_casa(JsonObject d) const {
  JsonArray cs = d["comodos"].to<JsonArray>();
  for (auto& c : comodos) {
    JsonObject o = cs.add<JsonObject>();
    o["id"] = c.id;
    o["n"] = c.nome;
    if (!c.sensor_id.empty()) o["s"] = c.sensor_id;
  }
  if (auto& c = clima.cidade()) { JsonObject o = d["clima"].to<JsonObject>(); o["n"] = c->nome; o["r"] = c->regiao; o["lat"] = c->lat; o["lon"] = c->lon; }
  JsonArray as = d["aps"].to<JsonArray>();
  for (auto& a : aparelhos) {
    JsonObject o = as.add<JsonObject>();
    o["id"] = a.id;
    o["n"] = a.nome;
    o["cat"] = a.categoria;
  }
  JsonObject g = d["org"].to<JsonObject>();
  for (auto& [k, x] : org) {
    if (x.comodo.empty() && x.icone.empty() && x.principal.empty() && !x.oculto && !x.fora) continue;
    JsonObject o = g[k].to<JsonObject>();
    if (!x.comodo.empty()) o["c"] = x.comodo;
    if (!x.icone.empty()) o["i"] = x.icone;
    if (!x.principal.empty()) o["p"] = x.principal;
    if (x.oculto) o["o"] = true;
    if (x.fora) o["f"] = true;
  }
}
void Nucleo::Interno::ler_casa(JsonObjectConst d) {
  comodos.clear();
  org.clear();
  aparelhos.clear();
  for (JsonObjectConst o : d["comodos"].as<JsonArrayConst>())
    comodos.push_back({o["id"] | "", limpar_nome(o["n"] | "", 24), (int)comodos.size(), o["s"] | ""});
  if (JsonObjectConst o = d["clima"]; o) clima.cidade(Cidade{o["n"] | "", o["r"] | "", o["lat"] | 0.0, o["lon"] | 0.0});
  else clima.cidade(std::nullopt);
  for (JsonPairConst kv : d["org"].as<JsonObjectConst>()) {
    Org x;
    JsonObjectConst o = kv.value();
    x.comodo = o["c"] | "";
    x.icone = o["i"] | "";
    x.principal = o["p"] | "";
    x.oculto = o["o"] | false;
    x.fora = o["f"] | false;
    org[kv.key().c_str()] = std::move(x);
  }
  for (JsonObjectConst o : d["aps"].as<JsonArrayConst>()) {
    Aparelho a;
    a.id = o["id"] | "";
    a.nome = o["n"] | "";
    a.categoria = o["cat"] | "";
    a.online = true;  // ainda não se sabe; os valores começam vazios ("—")
    a.carregando = true;
    if (a.id.empty()) continue;
    modelo_guardado(a);
    vestir(a);
    aparelhos.push_back(std::move(a));
  }
}
void Nucleo::Interno::salvar_casa() {
  JsonDocument d;
  por_casa(d.to<JsonObject>());
  guardar("casa", texto(d));
}

void Nucleo::Interno::vestir(Aparelho& a) {
  auto it = org.find(a.id);
  static const Org vazio;
  const Org& o = it == org.end() ? vazio : it->second;
  bool existe = std::any_of(comodos.begin(), comodos.end(), [&](auto& c) { return c.id == o.comodo; });
  a.comodo_id = existe ? o.comodo : "";
  a.icone = !o.icone.empty() ? o.icone : a.id == campainha_id && !campainha_id.empty() ? "campainha" : a.categoria == "dj" || luz(a).brilho ? "lampada" : eh_sensor(a) && tuya::escolher_principal(a.controles).empty() ? "sensor" : "outro";
  a.oculto = o.oculto;
  a.fora_do_apagar_tudo = o.fora;
  auto* c = o.principal.empty() ? nullptr : achar_controle(a, o.principal);
  a.principal = c && c->tipo == TipoControle::Liga ? o.principal : tuya::escolher_principal(a.controles);
}

void Nucleo::Interno::guardar_modelo(const Aparelho& a) {
  JsonDocument d;
  d["id"] = a.id;
  d["em"] = modelo_em[a.id];
  JsonArray cs = d["c"].to<JsonArray>();
  for (auto& c : a.controles) {
    JsonObject o = cs.add<JsonObject>();
    o["c"] = c.codigo;
    o["n"] = c.nome;
    o["t"] = (int)c.tipo;
    if (c.tipo == TipoControle::Faixa) { o["a"] = c.minimo; o["b"] = c.maximo; o["p"] = c.passo; }
    if (c.numerico) { o["e"] = c.escala; if (!c.unidade.empty()) o["u"] = c.unidade; }
    for (auto& s : c.opcoes) o["o"].add(s);
  }
  // Só poupa pedidos à Tuya: se não couber, será lido de novo. Não é aviso para a casa.
  if (!p.cofre.gravar(nome_modelo(a.id).c_str(), texto(d))) erro("Nao consegui gravar um modelo");
}
void Nucleo::Interno::esquecer_modelo(const std::string& x) {
  modelo_em.erase(x);
  p.cofre.gravar(nome_modelo(x).c_str(), "");  // vazio = apagar
}
bool Nucleo::Interno::modelo_guardado(Aparelho& a) {
  JsonDocument d;
  if (deserializeJson(d, cofre(nome_modelo(a.id).c_str())) || a.id != (d["id"] | "")) return false;
  a.controles.clear();
  for (JsonObjectConst o : d["c"].as<JsonArrayConst>()) {
    Controle c;
    c.codigo = o["c"] | "";
    c.nome = o["n"] | "";
    c.tipo = (TipoControle)std::clamp(o["t"] | 3, 0, 4);
    c.minimo = o["a"] | (int64_t)0;
    c.maximo = o["b"] | (int64_t)0;
    c.numerico = o["e"].is<int>();
    c.escala = o["e"] | 0;
    c.unidade = o["u"] | "";
    c.passo = std::max<int64_t>(1, o["p"] | (int64_t)1);
    for (JsonVariantConst s : o["o"].as<JsonArrayConst>()) c.opcoes.push_back(s | "");
    a.controles.push_back(std::move(c));
  }
  a.carregando = false;
  modelo_em[a.id] = d["em"] | (int64_t)0;
  return true;
}
}  // namespace casa
