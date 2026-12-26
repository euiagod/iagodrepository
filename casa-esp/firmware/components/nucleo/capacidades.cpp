#include "capacidades.h"
#include <ArduinoJson.h>
#include <algorithm>
#include <cstdlib>
#include "estado_ui.h"

namespace casa {
namespace {
bool tem(const std::string& s, const char* p) { return s.find(p) != std::string::npos; }
bool eh_tom(const std::string& c) { return tem(c, "temp_value") || tem(c, "colour_temp") || tem(c, "color_temp"); }
std::optional<TipoLeitura> tipo_leitura(const Controle& c) {
  if (c.tipo != TipoControle::SoLeitura) return std::nullopt;
  if (tem(c.codigo, "batter")) return TipoLeitura::Bateria;
  if (!c.numerico || eh_tom(c.codigo)) return std::nullopt;
  if (tem(c.codigo, "temp")) return TipoLeitura::Temperatura;
  if (tem(c.codigo, "humid")) return TipoLeitura::Umidade;
  return std::nullopt;
}
int hex4(const std::string& s, size_t i) { return (int)strtol(s.substr(i, 4).c_str(), nullptr, 16); }
enum class Formato { Nenhum, Hex, Json1000, Json255 };
Formato formato(const Controle& c, const Valor& v, int o[3]) {
  auto* s = std::get_if<std::string>(&v);
  if (!s || c.tipo != TipoControle::Cor) return Formato::Nenhum;
  if (s->size() == 12 && s->find_first_not_of("0123456789abcdefABCDEF") == std::string::npos) {
    for (int k = 0; k < 3; ++k) o[k] = hex4(*s, k * 4);
    return o[0] <= 360 && o[1] <= 1000 && o[2] <= 1000 ? Formato::Hex : Formato::Nenhum;
  }
  JsonDocument d;
  if (s->empty() || (*s)[0] != '{' || deserializeJson(d, *s)) return Formato::Nenhum;
  const char* ks[] = {"h", "s", "v"};
  for (int k = 0; k < 3; ++k) {
    if (!d[ks[k]].is<int>()) return Formato::Nenhum;
    o[k] = d[ks[k]];
    if (o[k] < 0 || o[k] > (k ? 1000 : 360)) return Formato::Nenhum;
  }
  bool mil = tem(c.codigo, "_v2") || o[1] > 255 || o[2] > 255;
  return mil ? Formato::Json1000 : Formato::Json255;
}
}  // namespace

std::string com_escala(int64_t v, int e) {
  std::string s = std::to_string(v < 0 ? -v : v);
  if (e > 0) {
    if (s.size() <= (size_t)e) s.insert(0, (size_t)e + 1 - s.size(), '0');
    s.insert(s.size() - e, ",");
  }
  return (v < 0 ? "-" : "") + s;
}
std::string valor_com_unidade(const Controle& c, int64_t v) {
  std::string n = com_escala(v, c.escala);
  return c.unidade.empty() ? n : c.unidade == "%" ? n + "%" : n + " " + c.unidade;
}
std::vector<Leitura> leituras(const Aparelho& a) {
  std::vector<Leitura> v;
  for (auto& c : a.controles) {
    auto t = tipo_leitura(c);
    if (!t || !c.confirmado) continue;
    Leitura l;
    l.tipo = *t;
    l.codigo = c.codigo;
    if (auto* n = std::get_if<int64_t>(&*c.confirmado); n && c.numerico) {
      l.texto = valor_com_unidade(c, *n);
    } else if (auto* s = std::get_if<std::string>(&*c.confirmado); s && *t == TipoLeitura::Bateria) {
      l.texto = *s == "low" ? "baixa" : *s == "middle" ? "média" : *s == "high" ? "alta" : *s;
    } else {
      continue;
    }
    l.atualizado_ms = c.atualizado_ms;
    l.velha = c.velho || a.desatualizado || !a.online;
    v.push_back(std::move(l));
  }
  std::stable_sort(v.begin(), v.end(), [](auto& x, auto& y) { return x.tipo < y.tipo; });
  return v;
}
bool eh_sensor(const Aparelho& a) {
  return std::any_of(a.controles.begin(), a.controles.end(), [](auto& c) { auto t = tipo_leitura(c); return t && *t != TipoLeitura::Bateria; });
}
const Leitura* achar_leitura(const std::vector<Leitura>& v, TipoLeitura t) {
  for (auto& l : v) if (l.tipo == t) return &l;
  return nullptr;
}

Luz luz(const Aparelho& a) {
  Luz l;
  l.liga = a.principal.empty() ? nullptr : achar_controle(a, a.principal);
  l.brilho = intensidade(a);
  for (auto& c : a.controles) {
    if (!l.branco && c.tipo == TipoControle::Faixa && eh_tom(c.codigo)) l.branco = &c;
    if (!l.cor && c.tipo == TipoControle::Cor && cor_atual(c)) l.cor = &c;
  }
  return l;
}
std::optional<Cor> ler_cor(const Controle& c, const Valor& v) {
  int o[3];
  Formato f = formato(c, v, o);
  if (f == Formato::Nenhum) return std::nullopt;
  int m = f == Formato::Json255 ? 255 : 1000;
  return Cor{o[0], (o[1] * 100 + m / 2) / m, (o[2] * 100 + m / 2) / m};
}
std::optional<Cor> cor_atual(const Controle& c) { return c.confirmado ? ler_cor(c, *c.confirmado) : std::nullopt; }
std::optional<std::string> escrever_cor(const Controle& c, Cor x) {
  int o[3];
  Formato f = c.confirmado ? formato(c, *c.confirmado, o) : Formato::Nenhum;
  if (f == Formato::Nenhum) return std::nullopt;
  int m = f == Formato::Json255 ? 255 : 1000;
  char b[48];
  snprintf(b, sizeof b, f == Formato::Hex ? "%04x%04x%04x" : "{\"h\":%d,\"s\":%d,\"v\":%d}", x.h, x.s * m / 100, x.v * m / 100);
  return b;
}
std::optional<Cor> cor_pedida(const Valor& v) {
  auto* s = std::get_if<std::string>(&v);
  Cor c;
  int n = 0;
  if (!s || sscanf(s->c_str(), "%d,%d,%d%n", &c.h, &c.s, &c.v, &n) != 3 || (size_t)n != s->size()) return std::nullopt;
  if (c.h < 0 || c.h > 360 || c.s < 0 || c.s > 100 || c.v < 1 || c.v > 100) return std::nullopt;
  return c;
}
bool mesmo_valor(const Controle* c, const Valor& a, const Valor& b) {
  if (a == b) return true;
  if (!c) return false;
  auto x = ler_cor(*c, a), y = ler_cor(*c, b);
  return x && y && std::abs(x->h - y->h) <= 1 && std::abs(x->s - y->s) <= 1 && std::abs(x->v - y->v) <= 1;
}
}  // namespace casa
