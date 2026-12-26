#include "registro.h"
#include <cctype>
#include <cstdarg>
#include <cstdio>

namespace casa {
namespace {
SaidaRegistro g_saida;

bool igual_sem_caixa(const std::string& t, size_t i, const char* p) {
  for (; *p; ++p, ++i)
    if (i >= t.size() || std::tolower((unsigned char)t[i]) != *p) return false;
  return true;
}
bool de_chave(char c) { return std::isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.'; }
bool fim_valor(char c) { return c == '"' || c == ',' || c == '}' || c == '&' || c == '\r' || c == '\n' || c == '\\'; }
}  // namespace

std::string redigir(const std::string& t) {
  static const char* const kCampos[] = {"authorization", "encryption_key", "senha", "password", "api-key", "api_key"};
  std::string s;
  s.reserve(t.size());
  bool em_url = false;
  for (size_t i = 0; i < t.size();) {
    if (igual_sem_caixa(t, i, "sk-")) {
      s += "sk-***";
      for (i += 3; i < t.size() && de_chave(t[i]);) ++i;
      continue;
    }
    bool achou = false;
    for (const char* campo : kCampos) {
      if (!igual_sem_caixa(t, i, campo)) continue;
      size_t n = std::string(campo).size();
      s.append(t, i, n);
      i += n;
      while (i < t.size() && (t[i] == '"' || t[i] == '\\' || t[i] == ' ' || t[i] == ':' || t[i] == '=')) s += t[i++];
      if (i < t.size() && !fim_valor(t[i])) {
        s += "***";
        while (i < t.size() && !fim_valor(t[i])) ++i;
      }
      achou = true;
      break;
    }
    if (achou) continue;
    char c = t[i];
    if (igual_sem_caixa(t, i, "://")) em_url = true;
    if (std::isspace((unsigned char)c) || c == '"') em_url = false;
    if (em_url && c == '?') {
      s += "?***";
      while (i < t.size() && !std::isspace((unsigned char)t[i]) && t[i] != '"') ++i;
      em_url = false;
      continue;
    }
    s += c;
    ++i;
  }
  return s;
}

std::string id_curto(const std::string& inteiro) {
  size_t p = inteiro.find(':');  // o nome da fonte não é segredo e ajuda a ler
  if (p != std::string::npos) return inteiro.substr(0, p + 1) + id_curto(inteiro.substr(p + 1));
  const std::string& id = inteiro;
  if (id.size() <= 10) return id;
  return id.substr(0, 4) + "…" + id.substr(id.size() - 4);
}

void definir_registro(SaidaRegistro saida) { g_saida = std::move(saida); }

void registrar(const char* formato, ...) {
  if (!g_saida) return;
  char b[512];
  va_list a;
  va_start(a, formato);
  vsnprintf(b, sizeof b, formato, a);
  va_end(a);
  g_saida(redigir(b));
}
}  // namespace casa
