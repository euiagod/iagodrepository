#include "decks.h"
#include <algorithm>
#include "contrato_json.h"
#include "fonte.h"
#include "texto.h"

namespace casa {
namespace {
const char* const kTipoDeck[] = {"comodos", "grade"};
const char* const kTipoBloco[] = {"relogio", "aparelho", "apagar_tudo", "ultima_visita", "conexao", "clima"};
template <class E, size_t N>
bool achar(const char* const (&t)[N], const char* s, E& e) {
  for (size_t i = 0; s && i < N; ++i) if (!strcmp(t[i], s)) { e = (E)i; return true; }
  return false;
}
Deck casa_por_comodos() { Deck d; d.id = "casa"; d.nome = "Casa"; d.tipo = TipoDeck::Comodos; return d; }
}  // namespace
const char* nome(TipoDeck t) { return kTipoDeck[(int)t]; }
const char* nome(TipoBloco t) { return kTipoBloco[(int)t]; }

std::vector<Deck> decks_padrao() {
  Deck g;
  g.id = "painel";
  g.nome = "Painel";
  g.tipo = TipoDeck::Grade;
  g.colunas = 4;
  g.linhas = 3;
  auto por = [&](TipoBloco t, int c, int l, int w) { Bloco b; b.tipo = t; b.coluna = c; b.linha = l; b.largura = w; g.blocos.push_back(b); };
  por(TipoBloco::Relogio, 0, 0, 2);
  por(TipoBloco::Clima, 2, 0, 1);  // sem cidade escolhida, o relógio ocupa o lugar
  por(TipoBloco::Conexao, 3, 0, 1);
  for (int i = 0; i < 4; ++i) por(TipoBloco::Aparelho, i, 1, 1);  // vazios: a pessoa escolhe
  por(TipoBloco::UltimaVisita, 0, 2, 2);
  por(TipoBloco::ApagarTudo, 2, 2, 2);
  return {casa_por_comodos(), g};
}

bool deck_valido(const Deck& d) {
  if (d.id.empty() || d.id.size() > 16 || d.nome.empty()) return false;
  if (d.tipo == TipoDeck::Comodos) return d.blocos.empty();
  if (d.colunas < 1 || d.colunas > kColunasMax || d.linhas < 1 || d.linhas > kLinhasMax) return false;
  bool usado[kLinhasMax][kColunasMax] = {};
  for (auto& b : d.blocos) {
    if (b.coluna < 0 || b.linha < 0 || b.largura < 1 || b.altura < 1 || b.largura > d.colunas - b.coluna || b.altura > d.linhas - b.linha) return false;
    for (int l = b.linha; l < b.linha + b.altura; ++l)
      for (int c = b.coluna; c < b.coluna + b.largura; ++c) {
        if (usado[l][c]) return false;
        usado[l][c] = true;
      }
    if (b.tipo == TipoBloco::Aparelho && !b.aparelho_id.empty() && (fonte_de(b.aparelho_id).empty() || cru_de(b.aparelho_id).empty())) return false;
  }
  return true;
}

void por(JsonObject o, const Deck& d) {
  o["id"] = d.id;
  o["nome"] = d.nome;
  o["tipo"] = nome(d.tipo);
  if (d.tipo != TipoDeck::Grade) return;
  o["colunas"] = d.colunas;
  o["linhas"] = d.linhas;
  JsonArray bs = o["blocos"].to<JsonArray>();
  for (auto& b : d.blocos) {
    JsonObject j = bs.add<JsonObject>();
    j["tipo"] = nome(b.tipo);
    j["coluna"] = b.coluna;
    j["linha"] = b.linha;
    j["largura"] = b.largura;
    j["altura"] = b.altura;
    if (b.tipo == TipoBloco::Aparelho) { j["aparelho_id"] = b.aparelho_id; j["codigo"] = b.codigo; }
    if (b.tipo == TipoBloco::ApagarTudo) { if (b.comodo_id.empty()) j["comodo_id"] = nullptr; else j["comodo_id"] = b.comodo_id; }
  }
}
bool ler(JsonObjectConst o, Deck& d) {
  d = {};
  d.id = o["id"] | "";
  d.nome = limpar_nome(o["nome"] | "", 24);
  if (!achar(kTipoDeck, o["tipo"], d.tipo)) return false;
  d.colunas = o["colunas"] | 4;
  d.linhas = o["linhas"] | 3;
  JsonArrayConst bs = o["blocos"];
  if (bs.size() > (size_t)kColunasMax * kLinhasMax) return false;
  for (JsonObjectConst j : bs) {
    Bloco b;
    if (!achar(kTipoBloco, j["tipo"], b.tipo)) return false;
    b.coluna = j["coluna"] | -1;
    b.linha = j["linha"] | -1;
    b.largura = j["largura"] | 1;
    b.altura = j["altura"] | 1;
    if (b.tipo == TipoBloco::Aparelho) { b.aparelho_id = j["aparelho_id"] | ""; b.codigo = j["codigo"] | ""; }
    if (b.tipo == TipoBloco::ApagarTudo) b.comodo_id = j["comodo_id"] | "";
    d.blocos.push_back(std::move(b));
  }
  return deck_valido(d);
}
std::vector<Deck> ler_decks(JsonArrayConst a) {
  if (a.isNull()) return decks_padrao();
  std::vector<Deck> v{casa_por_comodos()};
  for (JsonObjectConst o : a) {
    Deck d;
    if (v.size() >= (size_t)kDecksMax || !ler(o, d) || d.tipo != TipoDeck::Grade) continue;
    if (std::any_of(v.begin(), v.end(), [&](auto& x) { return x.id == d.id; })) continue;
    v.push_back(std::move(d));
  }
  return v;
}
}  // namespace casa
