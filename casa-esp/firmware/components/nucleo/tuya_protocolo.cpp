#include "tuya_protocolo.h"
#include <cstring>
#include "texto.h"

namespace casa::tuya {
namespace {
const Regiao kRegioes[] = {
    {"AY", "https://openapi.tuyacn.com", "wss://wsmsgs.tuyacn.com"},
    {"AZ", "https://openapi.tuyaus.com", "wss://wsmsgs.iot-wus.com"},
    {"EU", "https://openapi.tuyaeu.com", "wss://wsmsgs.iot-eu.com"},
    {"IN", "https://openapi.tuyain.com", "wss://wsmsgs.iot-ap.com"},
    {"UE", "https://openapi-ueaz.tuyaus.com", "wss://wsmsgs.iot-eus.com"},
    {"WE", "https://openapi-weaz.tuyaeu.com", "wss://wsmsgs.iot-weu.com"},
    {"SG", "https://openapi-sg.iotbing.com", "wss://wsmsgs.iot-sea.com"},
};
constexpr size_t kMaxTextoValor = 256;
constexpr size_t kMaxControles = 32;

std::string aparelho(const std::string& rest, const std::string& id) { return rest + "/v1.0/end-user/devices/" + id; }
std::string ipc(const std::string& rest, const std::string& id) { return rest + "/v1.0/end-user/ipc/" + id; }
std::string texto(const JsonDocument& d) {
  std::string s;
  serializeJson(d, s);
  return s;
}
std::string embrulhar(const char* campo, const JsonDocument& dentro) {
  JsonDocument d;
  d[campo] = texto(dentro);
  return texto(d);
}
std::string como_texto(JsonVariantConst v) {
  if (v.is<const char*>()) return v.as<const char*>();
  if (v.is<int64_t>()) return std::to_string(v.as<int64_t>());
  return "";
}
bool ler_escalar(JsonVariantConst v, Valor& o) {
  if (v.is<bool>()) { o = v.as<bool>(); return true; }
  if (v.is<int64_t>()) { o = v.as<int64_t>(); return true; }
  if (v.is<const char*>()) { o = std::string(v.as<const char*>()).substr(0, kMaxTextoValor); return true; }
  return false;
}
// Nome em português para códigos conhecidos; os demais usam o nome do "model".
std::string nome_controle(const std::string& c, const char* do_modelo) {
  static const struct { const char* c; const char* n; } T[] = {
      {"switch_led", "Luz"}, {"switch", "Liga/desliga"}, {"bright_value", "Intensidade"},
      {"bright_value_v2", "Intensidade"}, {"temp_value", "Tom do branco"}, {"temp_value_v2", "Tom do branco"},
      {"colour_data", "Cor"}, {"colour_data_v2", "Cor"}, {"va_temperature", "Temperatura"}, {"temp_current", "Temperatura"},
      {"va_humidity", "Umidade"}, {"humidity_value", "Umidade"}, {"humidity_current", "Umidade"},
      {"battery_percentage", "Bateria"}, {"battery_state", "Bateria"}, {"battery_value", "Bateria"},
      {"work_mode", "Modo"}, {"countdown", "Desligar em"}, {"temp_set", "Temperatura"}, {"mode", "Modo"}};
  for (auto& t : T) if (c == t.c) return t.n;
  if (c.rfind("switch_", 0) == 0 && c.size() <= 9 && c.find_first_not_of("0123456789", 7) == std::string::npos && c.size() > 7)
    return "Tecla " + c.substr(7);
  std::string n = limpar_nome(do_modelo ? do_modelo : "", 30);
  return n.empty() ? c : n;
}
std::string unidade(const std::string& u) {
  if (u == "\xE2\x84\x83" || u == "C" || u == "\xC2\xB0""C") return "\xC2\xB0""C";  // ℃
  if (u == "\xE2\x84\x89" || u == "F" || u == "\xC2\xB0""F") return "\xC2\xB0""F";  // ℉
  return limpar_nome(u, 8);
}
}  // namespace

std::string aparar(const std::string& c) {
  std::string s;
  for (char x : c) if ((unsigned char)x > 0x20 && (unsigned char)x < 0x7F) s += x;
  return s;
}

FormatoChave conferir_chave(const std::string& c, Regiao* r) {
  if (c.size() < 8 || c.size() > 256 || c.compare(0, 3, "sk-")) return FormatoChave::Malformada;
  for (char x : c) if (!isalnum((unsigned char)x) && !strchr("-_.=", x)) return FormatoChave::Malformada;
  for (auto& k : kRegioes)
    if (!c.compare(3, 2, k.prefixo)) { if (r) *r = k; return FormatoChave::Ok; }
  return FormatoChave::RegiaoDesconhecida;
}

bool id_valido(const std::string& id) {
  if (id.empty() || id.size() > 64) return false;
  for (char x : id) if (!isalnum((unsigned char)x) && x != '-' && x != '_') return false;
  return true;
}

std::string url_lista(const std::string& r) { return r + "/v1.0/end-user/devices/all"; }
std::string url_detalhe(const std::string& r, const std::string& id) { return aparelho(r, id) + "/detail"; }
std::string url_modelo(const std::string& r, const std::string& id) { return aparelho(r, id) + "/model"; }
std::string url_comando(const std::string& r, const std::string& id) { return aparelho(r, id) + "/shadow/properties/issue"; }
std::string url_alocar(const std::string& r, const std::string& id) { return ipc(r, id) + "/capture/allocate"; }
std::string url_resolver(const std::string& r, const std::string& id) { return ipc(r, id) + "/capture/resolve"; }

std::string corpo_comando(const std::string& codigo, const Valor& v) {
  JsonDocument p;
  std::visit([&](auto& x) { p[codigo] = x; }, v);
  return embrulhar("properties", p);
}
std::string corpo_alocar(const std::string& id) {
  JsonDocument p;
  p["device_id"] = id;
  p["capture_type"] = "PIC";
  p["pic_count"] = 1;
  return embrulhar("capture_json", p);
}
std::string corpo_resolver(const std::string& id, const Alocacao& a) {
  JsonDocument p;
  p["device_id"] = id;
  p["capture_type"] = "PIC";
  p["bucket"] = a.bucket;
  p["image_object_key"] = a.objeto;
  p["encryption_key"] = a.cifra;
  p["user_privacy_consent_accepted"] = true;  // só se chega aqui com consentimento
  return embrulhar("resolve_json", p);
}

Envelope ler_envelope(const RespostaHttp& r) {
  Envelope e;
  e.status = r.status;
  e.retry_after_s = r.retry_after_s;
  if (r.status < 0) { e.falha = Falha::NaoSaiu; return e; }
  if (r.status == 0) { e.falha = Falha::Rede; return e; }
  bool lido = !r.corpo.empty() &&
              !deserializeJson(e.doc, (const char*)r.corpo.data(), r.corpo.size(), DeserializationOption::NestingLimit(16)) &&
              e.doc.is<JsonObject>();
  if (lido) {
    e.codigo = como_texto(e.doc["code"]);
    e.msg = std::string(e.doc["msg"] | "").substr(0, 120);
    e.t = e.doc["t"] | (int64_t)0;
  }
  if (r.status == 429 || e.codigo == "429") e.falha = Falha::Limite;
  else if (e.codigo == "1010" || (r.status == 401 && !lido)) e.falha = Falha::Chave;
  else if (r.status >= 500 || e.codigo == "500") e.falha = Falha::Servidor;
  else if (!lido) e.falha = Falha::Invalida;
  else if (e.doc["success"].is<bool>()) e.falha = e.doc["success"].as<bool>() && r.status < 300 ? Falha::Nenhuma : Falha::Recusada;
  else e.falha = Falha::Invalida;
  return e;
}

bool ler_lista(const Envelope& e, std::vector<Resumo>& o) {
  o.clear();
  if (!e.ok() || !e.result()["devices"].is<JsonArrayConst>()) return false;
  for (JsonObjectConst d : e.result()["devices"].as<JsonArrayConst>()) {
    Resumo r;
    r.id = d["device_id"] | "";
    if (!id_valido(r.id)) continue;
    r.nome = limpar_nome(d["name"] | "");
    if (r.nome.empty()) r.nome = "Aparelho sem nome";
    r.categoria = std::string(d["category"] | "").substr(0, 24);
    r.categoria_nome = limpar_nome(d["category_name"] | "", 40);
    r.online = d["online"] | false;
    o.push_back(std::move(r));
  }
  return true;
}

bool ler_detalhe(const Envelope& e, Detalhe& o) {
  o = {};
  if (!e.ok()) return false;
  if (e.result().isNull()) return true;
  if (!e.result().is<JsonObjectConst>()) return false;
  o.existe = true;
  if (e.result()["online"].is<bool>()) o.online = e.result()["online"].as<bool>();
  JsonDocument extra;
  JsonVariantConst p = e.result()["properties"];
  if (p.is<const char*>()) {  // tolerância: objeto dentro de texto
    if (deserializeJson(extra, p.as<const char*>())) return true;
    p = extra.as<JsonVariantConst>();
  }
  for (JsonPairConst kv : p.as<JsonObjectConst>()) {
    Valor v;
    if (ler_escalar(kv.value(), v)) o.propriedades.emplace_back(kv.key().c_str(), std::move(v));
  }
  return true;
}

bool ler_modelo(const Envelope& e, std::vector<Controle>& o) {
  o.clear();
  if (!e.ok()) return false;
  if (e.result().isNull()) return true;
  JsonDocument m;
  JsonVariantConst raiz = e.result()["model"];
  if (raiz.is<const char*>()) {
    if (deserializeJson(m, raiz.as<const char*>(), DeserializationOption::NestingLimit(16))) return false;
    raiz = m.as<JsonVariantConst>();
  }
  if (!raiz["services"].is<JsonArrayConst>()) return false;
  for (JsonObjectConst s : raiz["services"].as<JsonArrayConst>())
    for (JsonObjectConst p : s["properties"].as<JsonArrayConst>()) {
      Controle c;
      c.codigo = p["code"] | "";
      if (c.codigo.empty() || c.codigo.size() > 64 || o.size() >= kMaxControles) continue;
      JsonObjectConst ts = p["typeSpec"];
      std::string tipo = ts["type"] | "", modo = p["accessMode"] | "";
      bool escreve = modo == "rw" || modo == "wr";
      if (tipo == "bool") {
        c.tipo = TipoControle::Liga;
      } else if (tipo == "value") {
        c.minimo = ts["min"] | (int64_t)0;
        c.maximo = ts["max"] | (int64_t)0;
        c.passo = ts["step"] | (int64_t)1;
        if (c.passo < 1) c.passo = 1;
        c.numerico = true;
        c.escala = ts["scale"] | 0;
        if (c.escala < 0 || c.escala > 6) c.escala = 0;
        c.unidade = unidade(ts["unit"] | "");
        c.tipo = c.maximo > c.minimo ? TipoControle::Faixa : TipoControle::SoLeitura;
      } else if (tipo == "enum") {
        // "range": references/device-control.md do repositório oficial (não copiado na seção 6).
        for (JsonVariantConst x : ts["range"].as<JsonArrayConst>())
          if (x.is<const char*>() && c.opcoes.size() < 16) c.opcoes.push_back(x.as<const char*>());
        c.tipo = c.opcoes.empty() ? TipoControle::SoLeitura : TipoControle::Opcao;
      } else if (tipo != "string") {
        continue;  // raw, bitmap, struct, array: não aceitos (02 §6.4)
      }
      if (tipo == "string" && c.codigo.find("colour_data") != std::string::npos) c.tipo = TipoControle::Cor;
      if (!escreve) c.tipo = TipoControle::SoLeitura;
      c.nome = nome_controle(c.codigo, p["name"]);
      o.push_back(std::move(c));
    }
  return true;
}

std::string escolher_principal(const std::vector<Controle>& v) {
  for (const char* p : {"switch_led", "switch"})
    for (auto& c : v) if (c.tipo == TipoControle::Liga && c.codigo == p) return p;
  for (auto& c : v)
    if (c.tipo == TipoControle::Liga && c.codigo.find("switch") != std::string::npos) return c.codigo;
  return "";
}

bool ler_alocacao(const Envelope& e, Alocacao& a) {
  a = {};
  if (!e.ok()) return false;
  JsonVariantConst r = e.result();
  a.bucket = r["bucket"] | "";
  a.objeto = r["image_object_key"] | "";
  a.cifra = r["encryption_key"] | "";
  if (a.objeto.empty() && r["pic_slots"][0].is<JsonObjectConst>()) {
    a.objeto = r["pic_slots"][0]["image_object_key"] | "";
    a.cifra = r["pic_slots"][0]["encryption_key"] | "";
  }
  a.aceita = !strcmp(r["status"] | "", "ACCEPTED") && (r["success"] | true) && !a.bucket.empty() && !a.objeto.empty();
  return true;
}

bool ler_resolucao(const Envelope& e, Resolucao& o) {
  o = {};
  if (!e.ok() || !e.result().is<JsonObjectConst>()) return false;
  o.pendente = !strcmp(e.result()["status"] | "", "NOT_READY");
  if (!o.pendente) o.url = e.result()["decrypt_image_url"] | "";
  return true;
}

MensagemWs ler_ws(const std::string& t) {
  MensagemWs m;
  JsonDocument d;
  if (deserializeJson(d, t, DeserializationOption::NestingLimit(16)) || !d.is<JsonObject>()) return m;
  using T = MensagemWs::Tipo;
  m.tipo = T::Desconhecida;
  std::string ec = como_texto(d["errorCode"]);
  if (!d["error"].isNull() || !d["errorMsg"].isNull() || (!ec.empty() && ec != "SUCCESS") ||
      (d["success"].is<bool>() && !d["success"].as<bool>())) {
    m.tipo = T::Erro;
    return m;
  }
  m.tipo_evento = std::string(d["eventType"] | "").substr(0, 48);
  JsonVariantConst dados = d["data"];
  m.aparelho_id = dados["devId"] | "";
  if (m.aparelho_id.empty()) return m;
  if (m.tipo_evento == "devicePropertyChange" && dados["status"].is<JsonArrayConst>()) {
    m.tipo = T::Propriedades;
    for (JsonObjectConst s : dados["status"].as<JsonArrayConst>()) {
      Evento ev;
      ev.codigo = std::string(s["code"] | "").substr(0, 64);
      if (ev.codigo.empty()) continue;
      // Valor composto não vira controle, mas conta como "algo mudou".
      if (!ler_escalar(s["value"], ev.valor)) ev.valor = std::string("?");
      ev.quando_ms = s["time"] | (int64_t)0;
      m.eventos.push_back(std::move(ev));
    }
  } else if (m.tipo_evento == "onlineStatusChange" && dados["status"].is<const char*>()) {
    std::string s = dados["status"].as<const char*>();
    if (s == "online" || s == "offline") {
      m.tipo = T::Online;
      m.online = s == "online";
      m.quando_ms = dados["time"] | (int64_t)0;
    }
  }
  return m;
}

bool fechamento_fatal(int c) { return c == 1002 || c == 1003 || c == 1008 || c == 1011; }
}  // namespace casa::tuya
