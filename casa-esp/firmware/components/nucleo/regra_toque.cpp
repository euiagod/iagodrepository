#include "regra_toque.h"
#include <algorithm>

namespace casa {
using namespace tempos;

void FonteToqueRegra::evento(const EventoNuvem& e) {
  if (!regra_ || e.aparelho_id != regra_->aparelho_id || e.codigo != regra_->codigo) return;
  std::optional<Valor> antes = anterior_;
  anterior_ = e.valor;
  int64_t agora = r_.epoch_ms();
  if (e.quando_ms > 0 && agora > 0 && agora - e.quando_ms > kEventoVelho) return;
  if (e.quando_ms > 0 && std::find(contados_.begin(), contados_.end(), e.quando_ms) != contados_.end()) return;  // o mesmo aviso, entregue de novo
  bool conta = false;
  switch (regra_->comparacao) {
    case Comparacao::QualquerMudanca: conta = true; break;  // todo aviso do código, mesmo com valor repetido
    case Comparacao::Igual: conta = regra_->alvo && e.valor == *regra_->alvo; break;
    case Comparacao::Subiu: {
      auto* b = std::get_if<bool>(&e.valor);
      conta = b && *b && !(antes && *antes == Valor(true));
      break;
    }
  }
  if (conta) contados_[vez_++ % contados_.size()] = e.quando_ms;
  if (conta && f_) f_(e.quando_ms);
}

void Aprendizado::comecar(Ms agora) {
  ui_ = AprendizadoUi{};
  v_.clear();
  rajada_.clear();
  em_rajada_ = false;
  desde_ = agora;
}

bool Aprendizado::evento(Ms agora, const EventoNuvem& e) {
  if (!ui_ || ui_->fase == FaseAprendizado::Escolher || ui_->fase == FaseAprendizado::NadaChegou) return false;
  Cod c{e.aparelho_id, e.codigo};
  Visto& v = v_[c];
  auto* b = std::get_if<bool>(&e.valor);
  if (!b) v.so_subiu = false;
  if (b && !*b) { v.viu_falso = true; return false; }  // o espelho desligando sozinho não é ruído
  if (ui_->fase == FaseAprendizado::Silencio) {
    // Repetição do toque que acabou de acontecer não é ruído.
    if (!rajada_.count(c)) v.ruido = true;
    return false;
  }
  if (v.ruido) return false;
  if (ui_->passo > 1 && !v.passos.count(1)) return false;  // já não pode ser o toque
  if (!em_rajada_) { em_rajada_ = true; desde_ = agora; rajada_.clear(); }
  rajada_.insert(c);
  v.passos.insert(ui_->passo);
  candidatos(false);
  return true;
}

void Aprendizado::candidatos(bool final) {
  ui_->candidatos.clear();
  for (auto& [c, v] : v_) {
    if (v.ruido || v.passos.empty()) continue;
    if (final && (int)v.passos.size() < ui_->total) continue;
    Candidato k;
    k.aparelho_id = c.first;
    k.codigo = c.second;
    k.vezes = (int)v.passos.size();
    k.comparacao = v.so_subiu && v.viu_falso ? Comparacao::Subiu : Comparacao::QualquerMudanca;
    ui_->candidatos.push_back(std::move(k));
  }
}

bool Aprendizado::passo(Ms agora) {
  if (!ui_) return false;
  Ms d = agora - desde_;
  if (ui_->fase == FaseAprendizado::Silencio) {
    if (d < (ui_->passo == 1 ? kSilencio : kPausa)) return false;
    ui_->fase = FaseAprendizado::Aperte;
    desde_ = agora;
    return true;
  }
  if (ui_->fase != FaseAprendizado::Aperte) return false;
  if (em_rajada_) {
    if (d < kJanela) return false;
    em_rajada_ = false;
    desde_ = agora;
    if (ui_->passo < ui_->total) {
      ++ui_->passo;
      ui_->fase = FaseAprendizado::Silencio;
      return true;
    }
    candidatos(true);
    ui_->fase = ui_->candidatos.empty() ? FaseAprendizado::NadaChegou : FaseAprendizado::Escolher;
    return true;
  }
  if (d < kEspera) return false;
  ui_->fase = FaseAprendizado::NadaChegou;
  return true;
}
}  // namespace casa
