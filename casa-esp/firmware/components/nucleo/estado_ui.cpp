#include "estado_ui.h"
#include <algorithm>
#include "capacidades.h"

namespace casa {
const Controle* achar_controle(const Aparelho& a, const std::string& c) {
  for (auto& x : a.controles) if (x.codigo == c) return &x;
  return nullptr;
}
const Aparelho* achar_aparelho(const std::vector<Aparelho>& v, const std::string& id) {
  for (auto& x : v) if (x.id == id) return &x;
  return nullptr;
}
bool eh_interruptor(const Aparelho& a, const Controle& c) {
  if (c.tipo != TipoControle::Liga) return false;
  return c.codigo == a.principal || c.codigo.find("switch") != std::string::npos;
}
std::vector<const Controle*> interruptores(const Aparelho& a) {
  std::vector<const Controle*> v;
  for (auto& c : a.controles) if (eh_interruptor(a, c)) v.push_back(&c);
  return v;
}
std::optional<bool> ligado(const Aparelho& a) {
  bool algum = false, conhecido = false, desconhecido = false;
  for (auto* c : interruptores(a)) {
    if (!c->confirmado) { desconhecido = true; continue; }
    conhecido = true;
    if (auto* b = std::get_if<bool>(&*c->confirmado); b && *b) algum = true;
  }
  if (algum) return true;
  if (!conhecido || desconhecido) return std::nullopt;
  return false;
}
std::vector<std::string> apagaveis(const std::vector<Aparelho>& v, const std::optional<std::string>& comodo) {
  std::vector<std::string> r;
  for (auto& a : v) {
    if (a.oculto || a.fora_do_apagar_tudo || !a.online) continue;
    if (comodo && a.comodo_id != *comodo) continue;
    if (ligado(a) == true) r.push_back(a.id);
  }
  return r;
}
std::vector<PassoCena> plano_cena(const Aparelho& a, Cena cena) {
  // brilho %, tom do branco % (0 = quente) e, para quem só tem cor, h s v
  static constexpr struct { int brilho, tom, h, s, v; } kAjuste[] = {{100, 60, 40, 10, 100}, {15, 0, 30, 70, 15}, {5, 0, 25, 90, 5}};
  const auto& k = kAjuste[(int)cena];
  std::vector<PassoCena> v;
  Luz l = luz(a);
  bool regula = l.brilho || l.cor;
  bool acende = cena == Cena::Claro || regula;
  if (!acende && a.fora_do_apagar_tudo) return v;
  if (l.liga) v.push_back({l.liga, Valor(acende)});
  if (!acende) return v;
  auto modo = [&](const char* m) {
    auto* c = achar_controle(a, "work_mode");
    if (c && c->tipo == TipoControle::Opcao && std::find(c->opcoes.begin(), c->opcoes.end(), m) != c->opcoes.end()) v.push_back({c, Valor(std::string(m))});
  };
  if (l.brilho) {
    modo("white");
    v.push_back({l.brilho, Valor(de_pct(*l.brilho, k.brilho))});
    if (l.branco) v.push_back({l.branco, Valor(de_pct(*l.branco, k.tom))});
  } else if (l.cor) {
    if (auto t = escrever_cor(*l.cor, {k.h, k.s, k.v})) { modo("colour"); v.push_back({l.cor, Valor(*t)}); }
  }
  return v;
}
std::vector<const Aparelho*> luzes_da_cena(const std::vector<Aparelho>& v, const std::string& comodo) {
  std::vector<const Aparelho*> r;
  for (auto& a : v) if (!a.oculto && a.comodo_id == comodo && a.icone == "lampada" && !a.controles.empty()) r.push_back(&a);
  return r;
}
SituacaoCena situacao_cena(const std::vector<Aparelho>& v, const std::string& comodo, Cena cena) {
  bool indo = false, alguma = false;
  for (auto* a : luzes_da_cena(v, comodo)) {
    if (!a->online) continue;
    for (auto& p : plano_cena(*a, cena)) {
      const auto& tem = p.controle->desejado ? p.controle->desejado : p.controle->confirmado;
      if (!tem || !mesmo_valor(p.controle, *tem, p.valor)) return SituacaoCena::Nao;
      indo |= p.controle->desejado.has_value();
      alguma = true;
    }
  }
  return !alguma ? SituacaoCena::Nao : indo ? SituacaoCena::Indo : SituacaoCena::Sim;
}
bool de_noite(const PainelCfg& c, int64_t ms) {
  if (!c.noite || ms <= 0) return false;
  int64_t h = ((ms / 60000 + c.fuso_min) / 60) % 24;
  return h >= 20 || h < 6;
}
int para_pct(const Controle& c, int64_t v) {
  if (c.maximo <= c.minimo) return 0;
  v = std::clamp(v, c.minimo, c.maximo);
  int base = c.minimo > 0 ? 1 : 0;
  int64_t faixa = c.maximo - c.minimo, k = 100 - base;
  return base + (int)(((v - c.minimo) * k + faixa / 2) / faixa);
}
int64_t de_pct(const Controle& c, int pct) {
  if (c.maximo <= c.minimo) return c.minimo;
  int base = c.minimo > 0 ? 1 : 0;
  pct = std::clamp(pct, base, 100);
  int64_t faixa = c.maximo - c.minimo, k = 100 - base, passo = std::max<int64_t>(1, c.passo);
  int64_t d = ((pct - base) * faixa + k / 2) / k;
  d = (d + passo / 2) / passo * passo;
  while (d > faixa) d -= passo;
  return c.minimo + d;
}
const Controle* intensidade(const Aparelho& a) {
  for (auto& c : a.controles)
    if (c.tipo == TipoControle::Faixa && c.codigo.find("bright") != std::string::npos) return &c;
  return nullptr;
}
std::optional<int> brilho_pct(const Aparelho& a) {
  auto* c = intensidade(a);
  auto* v = c && c->confirmado ? std::get_if<int64_t>(&*c->confirmado) : nullptr;
  if (!v) return std::nullopt;
  return para_pct(*c, *v);
}
Ciclo ciclo(const Controle& c) {
  switch (c.fase) {
    case FaseComando::Enviando:
    case FaseComando::Aguardando: return Ciclo::Pendente;
    case FaseComando::Falhou:
    case FaseComando::SemConfirmacao: return Ciclo::Falhou;
    default: return c.recem ? Ciclo::Confirmado : Ciclo::Parado;
  }
}
std::vector<Bloco> blocos_visiveis(const Deck& d, const ClimaUi& clima) {
  std::vector<Bloco> v = d.blocos;
  if (clima.valido) return v;
  for (size_t i = 0; i < v.size();) {
    if (v[i].tipo != TipoBloco::Clima) { ++i; continue; }
    Bloco k = v[i];
    bool ha_relogio = std::any_of(v.begin(), v.end(), [](auto& b) { return b.tipo == TipoBloco::Relogio; });
    if (k.altura > 1 && !ha_relogio) { v[i++].tipo = TipoBloco::Relogio; continue; }  // um buraco grande: mostra as horas
    v.erase(v.begin() + i);
    for (auto& b : v)
      if (b.linha == k.linha && b.altura == k.altura && b.coluna + b.largura == k.coluna) { b.largura += k.largura; break; }
  }
  return v;
}
}  // namespace casa
