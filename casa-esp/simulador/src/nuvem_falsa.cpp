#include "nuvem_falsa.h"
#include <algorithm>
#include <cstring>
#include "fonte.h"
#include "foto_exemplo.h"
using namespace casa;

namespace {
std::string texto(const JsonDocument& d) { std::string s; serializeJson(d, s); return s; }
void por(JsonVariant v, const Valor& x) { std::visit([&](auto& y) { v.set(y); }, x); }
Valor ler(JsonVariantConst v) {
  if (v.is<bool>()) return v.as<bool>();
  if (v.is<int64_t>()) return v.as<int64_t>();
  return std::string(v | "");
}
struct Prop { const char *cod, *nome, *tipo, *modo; int min = 0, max = 0; std::vector<const char*> range = {}; int escala = 0; const char* unidade = ""; };
std::string modelo(const std::vector<Prop>& ps) {
  JsonDocument d;
  d["modelId"] = "000004falso";
  JsonObject s = d["services"].add<JsonObject>();
  s["code"] = ""; s["name"] = ""; s["description"] = "";
  int n = 20;
  for (auto& p : ps) {
    JsonObject o = s["properties"].add<JsonObject>();
    o["abilityId"] = n++;
    o["code"] = p.cod; o["name"] = p.nome; o["description"] = p.nome; o["accessMode"] = p.modo;
    JsonObject t = o["typeSpec"].to<JsonObject>();
    t["type"] = p.tipo;
    if (!strcmp(p.tipo, "value")) { t["min"] = p.min; t["max"] = p.max; t["step"] = 1; t["unit"] = p.unidade; t["scale"] = p.escala; }
    for (auto* r : p.range) t["range"].add(r);
  }
  return texto(d);
}
using Ap = NuvemFalsa::Ap;
Ap luz(std::string id, std::string nome, std::string comodo, bool lig, int64_t brilho = 500) {
  Ap a{id, nome, "dj", "Light Source", comodo};
  a.props = {{"switch_led", lig}, {"bright_value", brilho}, {"work_mode", std::string("white")}, {"do_not_disturb", false}};
  a.modelo = modelo({{"switch_led", "Switch", "bool", "rw"}, {"bright_value", "Brightness", "value", "rw", 10, 1000},
                     {"work_mode", "Mode", "enum", "rw", 0, 0, {"white", "colour", "scene"}},
                     {"do_not_disturb", "Do not disturb", "bool", "ro"}, {"control_data", "Control", "raw", "wr"}});
  return a;
}
Ap teclas(std::string id, std::string nome, std::string comodo, std::vector<bool> v, std::string cat = "kg") {
  Ap a{id, nome, cat, cat == "cz" ? "Socket" : "Switch", comodo};
  std::vector<std::string> nomes;
  std::vector<Prop> ps;
  nomes.reserve(8);
  for (size_t i = 0; i < v.size(); ++i) {
    nomes.push_back("switch_" + std::to_string(i + 1));
    a.props.push_back({nomes.back(), (bool)v[i]});
    ps.push_back({nomes.back().c_str(), "Switch", "bool", "rw"});
  }
  a.modelo = modelo(ps);
  return a;
}
Ap sensor(std::string id, std::string nome, std::string comodo) {
  Ap a{id, nome, "wsdcg", "Temperature and Humidity Sensor", comodo};
  a.props = {{"va_temperature", (int64_t)215}, {"va_humidity", (int64_t)58}, {"battery_percentage", (int64_t)76}};
  a.modelo = modelo({{"va_temperature", "Temperature", "value", "ro", -200, 600, {}, 1, "\xE2\x84\x83"}, {"va_humidity", "Humidity", "value", "ro", 0, 100, {}, 0, "%"},
                     {"battery_percentage", "Battery", "value", "ro", 0, 100, {}, 0, "%"}});
  return a;
}
Ap fita(std::string id, std::string nome, std::string comodo) {
  Ap a{id, nome, "dd", "Strip Lights", comodo};
  a.props = {{"switch_led", true}, {"work_mode", std::string("colour")}, {"bright_value", (int64_t)700}, {"temp_value", (int64_t)300}, {"colour_data", std::string("00d203e80320")}};
  a.modelo = modelo({{"switch_led", "Switch", "bool", "rw"}, {"work_mode", "Mode", "enum", "rw", 0, 0, {"white", "colour", "scene", "music"}},
                     {"bright_value", "Brightness", "value", "rw", 10, 1000}, {"temp_value", "Color temp", "value", "rw", 0, 1000}, {"colour_data", "Color", "string", "rw"}});
  return a;
}
Ap luz_simples(std::string id, std::string nome, std::string comodo) {
  Ap a{id, nome, "dj", "Light Source", comodo};
  a.props = {{"switch_led", false}};
  a.modelo = modelo({{"switch_led", "Switch", "bool", "rw"}});
  return a;
}
Ap campainha() {
  Ap a{"falso-campainha", "Campainha da frente", "sp", "Smart Camera", ""};
  a.props = {{"bateria_falsa", (int64_t)80}};
  a.modelo = modelo({{"bateria_falsa", "Battery", "value", "ro", 0, 100}, {"toque_falso", "Ring", "string", "ro"}});
  return a;
}
}  // namespace

bool NuvemFalsa::montar_casa(const std::string& n, JsonVariantConst nomes) {
  aps.clear();
  comodos.clear();
  if (n == "padrao" || n == "estranha" || n == "sensores") {
    comodos = {"Sala", "Cozinha", "Escritório"};
    aps = {luz("falso-luz-1", "Luz da sala", "Sala", true),
           luz("falso-luz-2", "Abajur", "Sala", false, 200),
           teclas("falso-tomada-1", "Tomada da TV", "Sala", {true}, "cz"),
           teclas("falso-duplo", "Interruptor da cozinha", "Cozinha", {true, false}),
           teclas("falso-tomada-2", "Cafeteira", "Cozinha", {false}, "cz"),
           luz("falso-luz-3", "Luz do escritório", "Escritório", true, 800),
           campainha(),
           teclas("falso-espelho", "Espelho da campainha", "", {false})};
  } else if (n == "grande") {
    comodos = {"Sala de estar", "Cozinha e copa", "Escritório", "Suíte do casal", "Quarto das crianças", "Área de serviço"};
    static const char* const base[] = {"Iluminação principal", "Pendente da bancada", "Tomada do ventilador", "Luminária de leitura", "Coração de néon àãâéêíóõôúüç"};
    for (int i = 0; i < 28; ++i) {
      std::string id = "falso-g" + std::to_string(i + 1), nome = std::string(base[i % 5]) + " " + std::to_string(i + 1);
      if (i == 7) nome = "Aparelho com um nome realmente muito comprido que não cabe em cartão nenhum 😀 fim";
      if (i % 5 == 2) aps.push_back(teclas(id, nome, comodos[i % 6], {i % 2 == 0}, "cz"));
      else aps.push_back(luz(id, nome, comodos[i % 6], i % 3 == 0, 100 + i * 30));
      aps.back().online = i % 11 != 10;
    }
    aps.push_back(campainha());
    aps.push_back(teclas("falso-espelho", "Espelho da campainha", "", {false}));
  } else if (n != "vazia") {
    return false;
  }
  if (n == "sensores") {  // a casa padrão mais um sensor, uma fita RGB e uma luz que só liga e desliga
    aps.push_back(sensor("falso-termometro", "Sensor da sala", "Sala"));
    aps.push_back(fita("falso-fita", "Fita de LED", "Sala"));
    aps.push_back(luz_simples("falso-simples", "Luz da despensa", "Cozinha"));
  }
  if (n == "estranha") {
    Ap a{"falso-sensor", "Sensor de porta", "mcs", "Contact Sensor", "Sala"};
    a.props = {{"doorcontact_state", false}};
    a.modelo = modelo({{"doorcontact_state", "State", "bool", "ro"}});
    aps.push_back(a);
    Ap b{"falso-fantasma", "Fantasma", "dj", "Light Source", "Sala"};
    b.sumido = true;
    aps.push_back(b);
    Ap c = teclas("falso-codigo", "Código em texto", "Cozinha", {true});
    c.modelo = "{\"erro\":";  // model cortado no meio
    aps.push_back(c);
    Ap e{"falso-dps", "Só raw 🤖", "xx", "Unknown", "Cozinha"};
    e.modelo = modelo({{"raw_data", "Raw", "raw", "rw"}, {"falhas", "Fault", "bitmap", "ro"}});
    e.props = {{"raw_data", std::string("AAEC")}};
    aps.push_back(e);
  }
  for (JsonPairConst kv : nomes.as<JsonObjectConst>()) {
    if (Ap* a = achar(kv.key().c_str())) a->nome = kv.value() | "";
    for (auto& c : comodos) if (c == kv.key().c_str()) { for (auto& a : aps) if (a.comodo == c) a.comodo = kv.value() | ""; c = kv.value() | ""; }
  }
  return true;
}

NuvemFalsa::Ap* NuvemFalsa::achar(const std::string& id) {
  for (auto& a : aps) if (a.id == id) return &a;
  return nullptr;
}

void NuvemFalsa::responder(IdPedido id, const std::string& corpo, Ms extra, int status, std::function<void()> antes) {
  RespostaHttp r;
  r.id = id;
  r.status = status;
  r.corpo.assign(corpo.begin(), corpo.end());
  saindo_.push_back({l_.agora() + lat_ + extra, std::move(r), std::move(antes)});
}

void NuvemFalsa::enviar(PedidoHttp p) {
  Ms t = l_.agora();
  if (!p.com_chave && p.url.find(".open-meteo.com/") != std::string::npos) {  // formato conferido na API real em 26/12/2026
    ++cont.clima;
    diario.push_back({t, "clima"});
    JsonDocument d;
    d["generationtime_ms"] = 0.05;
    if (p.url.find("/v1/search?") != std::string::npos) {
      if (p.url.find("name=Nada") == std::string::npos) {  // sem resultado, "results" não vem
        struct { const char *n, *uf, *pais; double la, lo; } cs[] = {{"Cidade Falsa", "Estado Falso", "Brasil", -10.5, -40.25}, {"Cidade Falsa", "Outro Estado", "Brasil", -20, -45.5}, {"Cidade Falsa do Sul", "", "Portugal", 40, -8}};
        for (auto& c : cs) {
          JsonObject o = d["results"].add<JsonObject>();
          o["id"] = 1; o["name"] = c.n; o["latitude"] = c.la; o["longitude"] = c.lo; o["country"] = c.pais;
          if (*c.uf) o["admin1"] = c.uf;
        }
      }
    } else {
      JsonObject c = d["current"].to<JsonObject>();
      c["time"] = l_.epoch() / 1000 / 900 * 900; c["interval"] = 900; c["temperature_2m"] = graus_; c["weather_code"] = ceu_; c["is_day"] = 1;
      d["utc_offset_seconds"] = -10800;
      if (clima_ != "sem_previsao") {
        int64_t dia = (l_.epoch() / 1000 - 10800) / 86400;
        static const int ks[] = {2, 0, 61, 3, 95}, mx[] = {28, 30, 26, 27, 25}, mn[] = {19, 20, 18, 18, 17};
        JsonObject p = d["daily"].to<JsonObject>();
        for (int i = 0; i < 5; ++i) { p["time"].add((dia + i) * 86400 + 10800); p["weather_code"].add(ks[i]); p["temperature_2m_max"].add(mx[i] + 0.4); p["temperature_2m_min"].add(mn[i] - 0.3); }
      }
    }
    bool rede = wifi_ && internet_ && clima_ != "falha";
    if (clima_ == "invalido") { d.clear(); d["error"] = true; d["reason"] = "falso"; }
    return responder(p.id, rede ? texto(d) : "", 0, !rede ? 0 : clima_ == "invalido" ? 400 : 200);
  }
  if (!p.com_chave) {  // a foto, em outro domínio
    ++cont.foto;
    diario.push_back({t, "foto"});
    RespostaHttp r;
    r.id = p.id;
    bool prog = foto_ == "progressivo";
    r.status = !wifi_ || !internet_ ? 0 : foto_ == "erro_baixar" ? 403 : 200;
    if (r.status == 200) r.corpo.assign(prog ? kFotoProgressiva : kFotoBaseline, prog ? kFotoProgressiva + kFotoProgressiva_n : kFotoBaseline + kFotoBaseline_n);
    if (r.status == 200 && !foto_corpo.empty()) r.corpo = foto_corpo;
    saindo_.push_back({t + lat_ * 2, std::move(r), nullptr});
    return;
  }
  size_t h = p.url.find("/v1.0/end-user/");
  std::string rota = h == std::string::npos ? "?" : p.url.substr(h + 15);
  auto termina = [&](const char* s) { size_t n = strlen(s); return rota.size() >= n && !rota.compare(rota.size() - n, n, s); };
  std::string id;
  if (size_t a = rota.find('/'); a != std::string::npos) { size_t b = rota.find('/', a + 1); id = rota.substr(a + 1, b == std::string::npos ? b : b - a - 1); }
  const char* tipo = rota == "devices/all" ? "lista" : termina("/detail") ? "detalhe" : termina("/model") ? "modelo"
                   : termina("/shadow/properties/issue") ? "comando" : termina("/capture/allocate") ? "alocar"
                   : termina("/capture/resolve") ? "resolver" : "?";
  std::string T = tipo;
  diario.push_back({t, T});
  if (T == "lista") ++cont.lista;
  if (T == "detalhe") ++cont.detalhe;
  if (T == "modelo") ++cont.modelo;
  if (T == "comando") ++cont.comando;
  if (T == "alocar") ++cont.alocar;
  if (T == "resolver") ++cont.resolver;
  if (p.post) ultimo_corpo = p.corpo;

  if (!wifi_ || !internet_) {
    RespostaHttp r;
    r.id = p.id;
    saindo_.push_back({t + std::min<Ms>(p.limite_ms, 3000), std::move(r), nullptr});
    return;
  }
  JsonDocument d;
  d["t"] = l_.epoch();
  auto erro = [&](JsonVariantConst code, const char* msg) { d["success"] = false; d["code"] = code; d["msg"] = msg; };
  JsonDocument cod;
  if (t < limite_ate_ || sempre_429 >= 0) {
    cod.set(429); erro(cod, "too many requests");
    RespostaHttp r;
    r.id = p.id; r.status = 429; r.retry_after_s = sempre_429 >= 0 ? sempre_429 : (int)((limite_ate_ - t + 999) / 1000);
    std::string s = texto(d);
    r.corpo.assign(s.begin(), s.end());
    saindo_.push_back({t + lat_, std::move(r), nullptr});
    return;
  }
  if (chave_ruim_ || l_.chave().empty() || (aceita_chave && !aceita_chave(l_.chave()))) {  // HTTP 200 com success:false, como na sondagem
    cod.set(1010); erro(cod, "token invalid");
    return responder(p.id, texto(d));
  }
  d["success"] = true;
  if (T == "lista" && !lista_erro.empty()) {
    d.remove("result"); cod.set(lista_erro); erro(cod, "falso");
    return responder(p.id, texto(d));
  }
  if (T == "lista") {
    JsonArray v = d["result"]["devices"].to<JsonArray>();
    for (auto& a : aps) {
      JsonObject o = v.add<JsonObject>();
      o["category"] = a.cat; o["category_name"] = a.cat_nome; o["device_id"] = a.id; o["name"] = a.nome; o["online"] = a.online; o["product_id"] = "falso";
    }
    d["result"]["total"] = aps.size();
    return responder(p.id, texto(d));
  }
  Ap* a = achar(id);
  if (T == "detalhe") {
    if (!a || a->sumido) { d["result"] = nullptr; return responder(p.id, texto(d)); }
    JsonObject r = d["result"].to<JsonObject>();
    r["device_id"] = a->id; r["name"] = a->nome; r["category"] = a->cat; r["category_name"] = a->cat_nome; r["product_name"] = "Falso";
    r["online"] = a->online; r["firmware_version"] = "1.0.0"; r["firmware_update_available"] = false;
    JsonObject q = r["properties"].to<JsonObject>();
    for (auto& [c, v] : a->props) por(q[c].to<JsonVariant>(), v);
    return responder(p.id, texto(d));
  }
  if (T == "modelo") {
    if (!a || a->modelo.empty()) { cod.set("DEVICE_NOT_EXIST_V2"); erro(cod, "device not exist"); d.remove("result"); return responder(p.id, texto(d)); }
    d["result"]["model"] = a->modelo;
    return responder(p.id, texto(d));
  }
  JsonDocument c, q;
  deserializeJson(c, p.corpo);
  if (T == "comando") {
    deserializeJson(q, c["properties"] | "");
    std::string modo = comando_ap_.empty() || comando_ap_ == id ? comando_ : "normal";
    if (!a || !a->online || q.as<JsonObject>().size() != 1) { cod.set(10001); erro(cod, "param invalid"); return responder(p.id, texto(d)); }
    std::string k = q.as<JsonObject>().begin()->key().c_str();
    Valor v = ler(q.as<JsonObject>().begin()->value());
    if (modo == "erro") { cod.set(500); erro(cod, "server error"); return responder(p.id, texto(d)); }
    if (modo == "executa_sem_responder") {  // executa, mas nem resposta nem aviso chegam
      for (auto& x : a->props) if (x.first == k) x.second = v;
      return;
    }
    if (modo == "sem_resposta") return;
    d["result"].to<JsonObject>();
    std::string alvo = id;
    responder(p.id, texto(d));
    if (modo == "normal") depois_.push_back({t + lat_ * 2 + 100, [this, alvo, k, v] { if (Ap* x = achar(alvo)) mudar(*x, k, v); }});
    return;
  }
  if (T == "alocar") {
    deserializeJson(q, c["capture_json"] | "");
    JsonObject r = d["result"].to<JsonObject>();
    bool ok = foto_ != "recusada" && q["capture_type"] == "PIC";
    r["success"] = ok; r["status"] = ok ? "ACCEPTED" : "REJECTED"; r["device_id"] = id; r["capture_type"] = "PIC";
    if (ok) {
      alocado_em_ = t;
      r["bucket"] = "falso-storage"; r["image_object_key"] = "/falso/1_0.jpg"; r["encryption_key"] = "cifra-falsa";
      r["pic_count_requested"] = 1; r["pic_count_effective"] = 1;
      JsonObject s = r["pic_slots"].add<JsonObject>();
      s["success"] = true; s["image_object_key"] = "/falso/1_0.jpg"; s["encryption_key"] = "cifra-falsa";
    }
    return responder(p.id, texto(d));
  }
  if (T == "resolver") {
    deserializeJson(q, c["resolve_json"] | "");
    JsonObject r = d["result"].to<JsonObject>();
    bool certo = q["encryption_key"] == "cifra-falsa" && q["user_privacy_consent_accepted"] == true;
    if (certo && foto_ != "nunca" && t - alocado_em_ >= foto_ms_) {
      r["status"] = status_;
      r["decrypt_image_url"] = !foto_url.empty() ? foto_url.c_str() : foto_ == "url_vazia" ? "" : "https://foto.falsa.invalid/1.jpg?assinatura=segredo-da-url";
      r["message_for_user"] = "ok";
    } else {
      r["status"] = "NOT_READY"; r["error_code"] = "OBJECT_NOT_READY";
      r["message_for_user"] = "object not uploaded yet or empty (check contentLength)";
    }
    return responder(p.id, texto(d), resolver_demora);
  }
  d.remove("result");
  cod.set(1108); erro(cod, "uri path invalid");
  responder(p.id, texto(d));
}
void NuvemFalsa::cancelar(IdPedido id) {
  saindo_.erase(std::remove_if(saindo_.begin(), saindo_.end(), [&](auto& s) { return s.r.id == id; }), saindo_.end());
}

// ------------------------------------------------------------------ WebSocket
void NuvemFalsa::abrir(const std::string&) {
  ++cont.ws_abrir;
  ws_ = 1;
  ws_em_ = l_.agora();
  ++ws_serie_;
}
void NuvemFalsa::fechar() { ws_ = 0; ++ws_serie_; }
void NuvemFalsa::evento(const std::string& j) {
  uint32_t s = ws_serie_;
  if (ws_ == 2) depois_.push_back({l_.agora() + 20, [this, j, s] { if (ws_ == 2 && s == ws_serie_) l_.texto(j); }});
}
void NuvemFalsa::mudar(Ap& a, const std::string& cod, const Valor& v, bool aos_outros) {
  bool achou = false;
  for (auto& x : a.props) if (x.first == cod) { x.second = v; achou = true; }
  if (!achou) a.props.push_back({cod, v});
  JsonDocument d;
  d["eventType"] = "devicePropertyChange";
  d["data"]["devId"] = a.id;
  JsonObject s = d["data"]["status"].add<JsonObject>();
  s["code"] = cod;
  por(s["value"].to<JsonVariant>(), v);
  int64_t e = l_.epoch();
  s["time"] = e;
  if (!e) s.remove("time");
  evento(texto(d));
  if (aos_outros) {
    JsonDocument o;
    o["ap"] = a.id; o["cod"] = cod;
    por(o["v"].to<JsonVariant>(), v);
    saida.push_back(texto(o));
  }
}
void NuvemFalsa::entrar(const std::string& j) {
  JsonDocument o;
  if (deserializeJson(o, j)) return;
  Ap* a = achar(o["ap"] | "");
  if (!a) return;
  if (o["cod"].is<const char*>()) mudar(*a, o["cod"], ler(o["v"]), false);
  else if (o["online"].is<bool>()) {
    a->online = o["online"];
    JsonDocument d;
    d["eventType"] = "onlineStatusChange";
    d["data"]["devId"] = a->id;
    d["data"]["status"] = a->online ? "online" : "offline";
    d["data"]["time"] = l_.epoch();
    evento(texto(d));
  }
}
void NuvemFalsa::tocar(const std::string& via, bool) {
  ++toques_;
  Ap* c = achar("falso-campainha");
  Ap* e = achar("falso-espelho");
  if (via == "direto" && c) mudar(*c, "toque_falso", std::string("toque-") + std::to_string(toques_));
  if (via == "espelho" && e) {
    mudar(*e, "switch_1", true);
    depois_.push_back({l_.agora() + 5000, [this] { if (Ap* x = achar("falso-espelho")) mudar(*x, "switch_1", false); }});
  }
}

void NuvemFalsa::wifi(bool w) {
  if (wifi_ && !w) caiu_em_ = l_.agora();
  wifi_ = w;
}
void NuvemFalsa::desligar() { ws_ = 0; ++ws_serie_; saindo_.clear(); }

bool NuvemFalsa::cenario(JsonObjectConst c) {
  std::string t = c["tipo"] | "";
  if (t == "rede") {
    if (c["latencia_ms"].is<int>()) lat_ = std::max(1, c["latencia_ms"].as<int>());
    if (c["internet"].is<bool>()) {
      bool i = c["internet"];
      if (internet_ && !i) caiu_em_ = l_.agora();
      internet_ = i;
    }
    return true;
  }
  if (t == "ws") {
    std::string a = c["acao"] | "";
    if (a == "recusar_1008") { recusar_1008_ = true; if (ws_ == 2) { ws_ = 0; l_.ws(SituacaoWs::Fechou, 1008); } }
    else if (a == "abrir") recusar_1008_ = false;
    else if (a == "fechar" && ws_ == 2) { ws_ = 0; ++ws_serie_; l_.ws(SituacaoWs::Fechou, c["codigo"] | 1006); }
    return true;
  }
  if (t == "limite") {
    retry_ = c["retry_after_s"] | 60;
    limite_ate_ = l_.agora() + retry_ * 1000LL;
    return true;
  }
  if (t == "aparelho") {
    if (Ap* a = achar(cru_de(c["aparelho_id"] | "")); a && c["online"].is<bool>()) {
      JsonDocument o;
      o["ap"] = a->id; o["online"] = c["online"];
      saida.push_back(texto(o));
      entrar(texto(o));
    }
    return true;
  }
  if (t == "mudou_fora") {
    if (Ap* a = achar(cru_de(c["aparelho_id"] | ""))) mudar(*a, c["codigo"] | "", ler(c["valor"]));
    return true;
  }
  if (t == "comando") { comando_ = c["comportamento"] | "normal"; comando_ap_ = cru_de(c["aparelho_id"] | ""); return true; }
  if (t == "clima") {
    clima_ = c["comportamento"] | clima_;
    graus_ = c["graus"] | graus_;
    ceu_ = c["codigo"] | ceu_;
    return true;
  }
  if (t == "tocar") { tocar(c["via"] | "direto", true); return true; }
  if (t == "foto") { foto_ = c["comportamento"] | "pronta_apos_ms"; foto_ms_ = c["ms"] | 4000; status_ = c["status"] | "ACCEPTED"; return true; }
  if (t == "chave") {
    std::string s = c["situacao"] | "";
    chave_ruim_ = s == "invalida";
    // Chave cancelada com a conexão aberta: o servidor derruba os avisos.
    if (chave_ruim_ && ws_ == 2) { ws_ = 0; ++ws_serie_; l_.ws(SituacaoWs::Fechou, 1008); }
    return s == "valida" || s == "invalida";
  }
  return false;
}

void NuvemFalsa::passo() {
  Ms t = l_.agora();
  for (size_t i = 0; i < depois_.size();) {
    if (depois_[i].em > t) { ++i; continue; }
    auto f = std::move(depois_[i].f);
    depois_.erase(depois_.begin() + i);
    f();
  }
  for (size_t i = 0; i < saindo_.size();) {
    if (saindo_[i].em > t) { ++i; continue; }
    auto r = std::move(saindo_[i].r);
    saindo_.erase(saindo_.begin() + i);
    l_.http(std::move(r));
  }
  if (ws_ == 0) return;
  bool rede = wifi_ && internet_;
  if (ws_ == 1) {
    if (!rede) { if (t - ws_em_ >= 2000) { ws_ = 0; l_.ws(SituacaoWs::Fechou, 0); } }
    else if (t - ws_em_ >= lat_) { ws_ = 2; ws_em_ = t; l_.ws(SituacaoWs::Abriu, 0); }
  } else if (!rede && t - caiu_em_ >= 10000) {
    ws_ = 0; ++ws_serie_;
    l_.ws(SituacaoWs::Fechou, 1006);
  } else if (rede && (chave_ruim_ || recusar_1008_) && t - ws_em_ >= 30000) {
    ws_ = 0; ++ws_serie_;
    l_.ws(SituacaoWs::Fechou, 1008);
  }
}
