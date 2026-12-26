#include "texto.h"
#include <cstdio>
#include <cstring>

namespace casa {
namespace {
// Lê um código Unicode; byte inválido devolve 0xFFFD e anda 1.
uint32_t ler_utf8(const std::string& s, size_t& i) {
  uint8_t c = s[i++];
  if (c < 0x80) return c;
  int n = (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : 0;
  if (!n || i + n > s.size()) return 0xFFFD;
  uint32_t u = c & (0x3F >> n);
  for (int k = 0; k < n; ++k) {
    uint8_t d = s[i + k];
    if ((d & 0xC0) != 0x80) return 0xFFFD;
    u = (u << 6) | (d & 0x3F);
  }
  i += n;
  return u;
}
void por_utf8(std::string& s, uint32_t u) {
  if (u < 0x80) s += (char)u;
  else if (u < 0x800) { s += (char)(0xC0 | (u >> 6)); s += (char)(0x80 | (u & 0x3F)); }
  else { s += (char)(0xE0 | (u >> 12)); s += (char)(0x80 | ((u >> 6) & 0x3F)); s += (char)(0x80 | (u & 0x3F)); }
}
uint32_t compor(uint32_t base, uint32_t marca) {
  static const struct { char b; uint16_t grave, agudo, circ, til, trema; } T[] = {
      {'a', 0xE0, 0xE1, 0xE2, 0xE3, 0xE4}, {'e', 0xE8, 0xE9, 0xEA, 0, 0xEB}, {'i', 0xEC, 0xED, 0xEE, 0, 0xEF},
      {'o', 0xF2, 0xF3, 0xF4, 0xF5, 0xF6}, {'u', 0xF9, 0xFA, 0xFB, 0, 0xFC}, {'n', 0, 0, 0, 0xF1, 0}};
  bool maiusc = base >= 'A' && base <= 'Z';
  uint32_t b = maiusc ? base + 32 : base;
  uint32_t r = 0;
  if (marca == 0x327 && b == 'c') r = 0xE7;
  for (auto& t : T)
    if ((uint32_t)t.b == b)
      r = marca == 0x300 ? t.grave : marca == 0x301 ? t.agudo : marca == 0x302 ? t.circ
        : marca == 0x303 ? t.til : marca == 0x308 ? t.trema : 0;
  return r ? (maiusc ? r - 32 : r) : 0;
}
bool na_fonte(uint32_t u) {
  return (u >= 0x20 && u <= 0x7E) || (u >= 0xA0 && u <= 0xFF && u != 0xAD) || u == 0x2013 || u == 0x2014 || u == 0x2026;
}
const char kAlfabeto[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
}  // namespace

std::string limpar_nome(const std::string& s, size_t max_letras) {
  std::vector<uint32_t> r;
  for (size_t i = 0; i < s.size();) {
    uint32_t u = ler_utf8(s, i);
    if (u >= 0x300 && u <= 0x36F) {
      if (!r.empty())
        if (uint32_t c = compor(r.back(), u)) r.back() = c;
      continue;
    }
    if (u == 0x2018 || u == 0x2019) u = '\'';
    if (u == 0x201C || u == 0x201D) u = '"';
    if (u == '\t' || u == '\n' || u == '\r' || u == 0xA0) u = ' ';
    if (!na_fonte(u)) continue;
    if (u == ' ' && (r.empty() || r.back() == ' ')) continue;
    r.push_back(u);
  }
  while (!r.empty() && r.back() == ' ') r.pop_back();
  if (r.size() > max_letras) { r.resize(max_letras - 1); r.push_back(0x2026); }
  std::string t;
  for (uint32_t u : r) por_utf8(t, u);
  return t;
}

std::string base64(const uint8_t* d, size_t n) {
  static const char k[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string s;
  s.reserve((n + 2) / 3 * 4);
  for (size_t i = 0; i < n; i += 3) {
    uint32_t v = d[i] << 16 | (i + 1 < n ? d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
    s += k[v >> 18];
    s += k[(v >> 12) & 63];
    s += i + 1 < n ? k[(v >> 6) & 63] : '=';
    s += i + 2 < n ? k[v & 63] : '=';
  }
  return s;
}

bool de_base64(const std::string& t, std::vector<uint8_t>& o) {
  o.clear();
  if (t.size() % 4) return false;
  o.reserve(t.size() / 4 * 3);
  uint32_t v = 0;
  int bits = 0;
  size_t fim = t.size();
  while (fim && t[fim - 1] == '=' && t.size() - fim < 2) --fim;
  for (size_t i = 0; i < fim; ++i) {
    char c = t[i];
    int x = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52
          : c == '+' ? 62 : c == '/' ? 63 : -1;
    if (x < 0) return false;
    v = v << 6 | x;
    bits += 6;
    if (bits >= 8) { bits -= 8; o.push_back((v >> bits) & 0xFF); }
  }
  return true;
}

std::string hex_aleatorio(IAleatorio& a, size_t n) {
  std::vector<uint8_t> b(n);
  a.preencher(b.data(), n);
  std::string s;
  char t[3];
  for (uint8_t x : b) { snprintf(t, 3, "%02x", x); s += t; }
  return s;
}

int minutos_do_dia(const std::string& h) {
  if (h.size() != 5 || h[2] != ':') return -1;
  for (int i : {0, 1, 3, 4}) if (h[i] < '0' || h[i] > '9') return -1;
  int H = (h[0] - '0') * 10 + h[1] - '0', M = (h[3] - '0') * 10 + h[4] - '0';
  return H < 24 && M < 60 ? H * 60 + M : -1;
}

std::string novo_codigo(IAleatorio& a) {
  uint8_t b[16];
  a.preencher(b, 16);
  std::string s;
  for (uint8_t x : b) s += kAlfabeto[x & 31];
  return s;
}

std::string normalizar_codigo(const std::string& c) {
  std::string s;
  for (char x : c) {
    if (x == ' ' || x == '-') continue;
    if (x >= 'a' && x <= 'z') x -= 32;
    if (x == 'O') x = '0';
    if (x == 'I' || x == 'L') x = '1';
    if (!x || !std::strchr(kAlfabeto, x)) return "";
    s += x;
  }
  return s.size() == 16 ? s : "";
}

uint32_t fnv1a(const std::string& s) {
  uint32_t h = 2166136261u;
  for (unsigned char c : s) { h ^= c; h *= 16777619u; }
  return h;
}
}  // namespace casa
