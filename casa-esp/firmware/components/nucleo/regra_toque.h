// O que conta como toque da campainha, e como o painel aprende isso (doc 03, 3.4).
#pragma once
#include <array>
#include <functional>
#include <map>
#include <set>
#include "estado_ui.h"
#include "nuvem.h"
#include "tempos.h"

namespace casa {
// Fontes A (campainha) e B (espelho) são esta mesma classe, com aparelhos diferentes.
class FonteToqueRegra : public IFonteToque {
 public:
  explicit FonteToqueRegra(IRelogio& r) : r_(r) {}
  void regra(std::optional<RegraToque> g) { regra_ = std::move(g); anterior_.reset(); contados_ = {}; }
  const std::optional<RegraToque>& regra() const { return regra_; }
  // Depois de uma queda não dá para confiar no valor anterior.
  void esquecer_anterior() { anterior_.reset(); }
  void ao_tocar(AoTocar f) override { f_ = std::move(f); }
  void evento(const EventoNuvem&) override;

 private:
  IRelogio& r_;
  std::optional<RegraToque> regra_;
  std::optional<Valor> anterior_;
  std::array<int64_t, 4> contados_{};  // "time" dos últimos que contaram: a nuvem pode entregar de novo, fora de ordem
  size_t vez_ = 0;
  AoTocar f_;
};

// Toque três vezes: sobram os códigos que mudaram nas três e nunca no silêncio.
class Aprendizado {
 public:
  static constexpr Ms kSilencio = 5000, kJanela = 4000, kPausa = 10000, kEspera = 45000;
  void comecar(Ms agora);
  void cancelar() { ui_.reset(); }
  bool ativo() const { return ui_.has_value(); }
  const std::optional<AprendizadoUi>& ui() const { return ui_; }
  // Falso se nada mudou para a tela.
  bool evento(Ms agora, const EventoNuvem&);
  bool passo(Ms agora);

 private:
  using Cod = std::pair<std::string, std::string>;
  struct Visto { std::set<int> passos; bool so_subiu = true, viu_falso = false, ruido = false; };
  void candidatos(bool final);
  std::optional<AprendizadoUi> ui_;
  std::map<Cod, Visto> v_;
  std::set<Cod> rajada_;
  Ms desde_ = 0;
  bool em_rajada_ = false;
};
}  // namespace casa
