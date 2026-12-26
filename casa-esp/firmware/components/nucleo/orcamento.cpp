#include "orcamento.h"
#include <algorithm>

namespace casa {
Ms Recuo::proximo() {
  Ms base = ini_;
  for (int i = 0; i < n_ && base < max_; ++i) base *= 2;
  base = std::min(base, max_);
  if (base < max_) ++n_;
  uint8_t r = 0;
  a_.preencher(&r, 1);
  return base * (800 + r * 400 / 255) / 1000;
}

IdPedido Cliente::pedir(PedidoHttp p, AoResponder cb, bool furar) {
  static IdPedido seq = 0;  // nunca repete, nem depois de apagar a configuração
  p.id = ++seq;
  virar_dia();
  int recusa = 0;
  if (p.com_chave) {
    if (bloqueado_ && !furar) recusa = kStatusBloqueado;
    else if (pausado()) recusa = kStatusLimitado;
    else if (p.prioridade == Prioridade::Sincronia && hoje_ >= teto_) recusa = kStatusTeto;
  }
  IdPedido id = p.id;
  if (recusa) recusados_.push_back({recusa, {std::move(p), std::move(cb), furar}});
  else fila_.push_back({std::move(p), std::move(cb), furar});
  return id;
}

bool Cliente::pausado() const { return relogio_.agora() < pausa_ate_; }
int Cliente::pausa_restante_s() const {
  Ms r = pausa_ate_ - relogio_.agora();
  return r > 0 ? (int)((r + 999) / 1000) : 0;
}

void Cliente::falhar_fila(int status, bool todos) {
  std::deque<Item> fica;
  for (auto& i : fila_) {
    if (i.p.com_chave && (todos || !i.furar)) recusados_.push_back({status, std::move(i)});
    else fica.push_back(std::move(i));
  }
  fila_.swap(fica);
}
void Cliente::pausar(Ms por) {
  pausa_ate_ = std::max(pausa_ate_, relogio_.agora() + por);
  falhar_fila(kStatusLimitado, true);
}
void Cliente::bloquear(bool b) {
  if (b && !bloqueado_) falhar_fila(kStatusBloqueado, false);
  bloqueado_ = b;
}

void Cliente::virar_dia() {
  int64_t e = relogio_.epoch_ms();
  int64_t dia = (e > 0 ? e : relogio_.agora()) / 86400000;
  if (dia_ < 0) dia_ = dia;
  // Sem hora → com hora é acerto do relógio, não um dia novo.
  if (dia != dia_) {
    if (dia_ > 10000 || dia < 10000) hoje_ = 0;
    dia_ = dia;
  }
}

void Cliente::ao_http(const RespostaHttp& r) {
  for (auto& v : voando_)
    if (v.id && v.id == r.id) {
      auto cb = std::move(v.cb);
      v = {};
      if (cb) cb(r);
      return;
    }
}

void Cliente::passo() {
  Ms agora = relogio_.agora();
  virar_dia();
  auto rec = std::move(recusados_);
  recusados_.clear();
  for (auto& [status, i] : rec) {
    RespostaHttp r;
    r.id = i.p.id;
    r.status = status;
    if (i.cb) i.cb(r);
  }
  for (auto& v : voando_)  // guarda: a porta devia ter respondido
    if (v.id && agora >= v.ate) {
      http_.cancelar(v.id);
      RespostaHttp r;
      r.id = v.id;
      ao_http(r);
    }
  for (int via = 0; via < 2; ++via) {
    if (voando_[via].id) continue;
    auto melhor = fila_.end();
    for (auto it = fila_.begin(); it != fila_.end(); ++it) {
      if ((it->p.com_chave ? 0 : 1) != via) continue;
      if (it->p.prioridade == Prioridade::Comando && agora - ultimo_comando_ < tempos::kEntreComandos) continue;
      if (melhor == fila_.end() || it->p.prioridade < melhor->p.prioridade) melhor = it;
    }
    if (melhor == fila_.end()) continue;
    Item i = std::move(*melhor);
    fila_.erase(melhor);
    if (via == 0) ++hoje_;
    if (i.p.prioridade == Prioridade::Comando) ultimo_comando_ = agora;
    voando_[via] = {i.p.id, agora + (Ms)i.p.limite_ms + 2000, std::move(i.cb)};
    http_.enviar(std::move(i.p));
  }
}
}  // namespace casa
