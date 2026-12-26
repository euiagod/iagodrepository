#include "campainha.h"
#include <algorithm>

namespace casa {
using namespace tempos;

const Campainha::Registro* Campainha::achar(const std::string& id) const {
  for (auto& x : r_) if (x.t.id == id) return &x;
  return nullptr;
}
const Campainha::Registro* Campainha::aberto() const { return aberto_.empty() ? nullptr : achar(aberto_); }

bool Campainha::tocar(Ms agora, int64_t epoch, bool teste, const std::string& novo, bool ja_contado) {
  Ms& ultimo = teste ? ultimo_teste_ : ultimo_;  // um teste nunca esconde um toque real
  Registro* a = const_cast<Registro*>(aberto());
  if (!ja_contado && agora - ultimo < kMesmoToque) {
    if (a && !teste && !a->teste && g_.repetiu) g_.repetiu(*a);
    return false;
  }
  if (teste && a && !a->teste) return false;
  // Toque de verdade não soma em teste; e o que o principal separou continua separado.
  if (a && !teste && (a->teste || (ja_contado && a->t.id != novo))) { encerrar(); a = nullptr; }
  ultimo = agora;
  if (!a) {
    auto it = std::find_if(r_.begin(), r_.end(), [&](auto& x) { return x.t.id == novo; });
    if (it != r_.end()) {  // fechado aqui, mas ainda aberto no principal: é o mesmo aviso, de volta
      r_.splice(r_.begin(), r_, it);
      a = &r_.front();
      aberto_ = novo;
    }
  }
  if (a) {
    a->t.visto = false;
    ++a->repeticoes;
    a->em = agora;
    a->t.quando_epoch_ms = epoch;
  } else {
    Registro x;
    x.t.id = novo;
    x.t.quando_epoch_ms = epoch;
    x.teste = teste;
    x.em = agora;
    r_.push_front(std::move(x));
    a = &r_.front();
    aberto_ = novo;
    aparar();
  }
  som_ = true;
  som_prox_ = agora + kSomRepete;
  som_ate_ = agora + kSomTotal;
  fecha_em_ = agora + kAvisoAberto;
  ++rev_;
  g_.tocar_som();
  g_.tocou(*a);
  bool terminou = a->t.foto == EstadoFoto::Nenhuma || a->t.foto == EstadoFoto::Pronta || a->t.foto == EstadoFoto::Indisponivel;
  if (terminou && agora - a->foto_pedida_em >= kOutraFoto) {
    a->foto_pedida_em = agora;
    g_.pedir_foto(a->t.id);
  }
  return true;
}

bool Campainha::silenciar(const std::string& id) {
  if (id != aberto_ || aberto_.empty()) return false;
  if (!som_) return true;
  som_ = false;
  const_cast<Registro*>(aberto())->t.visto = true;
  g_.parar_som();
  ++rev_;
  return true;
}
bool Campainha::fechar(const std::string& id) {
  if (id != aberto_ || aberto_.empty()) return false;
  auto* a = const_cast<Registro*>(aberto());
  a->t.visto = true;
  (a->teste ? ultimo_teste_ : ultimo_) = -1000000;  // o próximo aperto é outro toque
  encerrar();
  return true;
}
void Campainha::encerrar() {
  if (som_) { som_ = false; g_.parar_som(); }
  aberto_.clear();
  aparar();
  ++rev_;
}
void Campainha::ver(const std::string& id) {
  for (auto& x : r_)
    if (id.empty() ? x.t.id != aberto_ : x.t.id == id) x.t.visto = true;
  ++rev_;
}

void Campainha::foto(Ms agora, const std::string& id, EstadoFoto e, MotivoSemFoto m, std::shared_ptr<Imagem> img) {
  Registro* x = const_cast<Registro*>(achar(id));
  if (!x) return;
  x->t.foto = e;
  x->t.motivo = m;
  if (img) x->imagem = std::move(img);
  if (e == EstadoFoto::Pronta) {
    x->foto_chegou_em = agora;
    if (id == aberto_) fecha_em_ = std::max(fecha_em_, agora + kAvisoAposFoto);
  }
  ++rev_;
}

void Campainha::passo(Ms agora) {
  if (aberto_.empty()) return;
  if (agora >= fecha_em_) { encerrar(); return; }
  if (som_ && agora < som_ate_ && agora >= som_prox_) {
    som_prox_ = agora + kSomRepete;
    g_.tocar_som();
  }
}

void Campainha::aparar() {
  size_t n = 0;
  for (auto it = r_.begin(); it != r_.end();) {
    if (it->t.id == aberto_) { ++it; continue; }
    if (it->teste || ++n > kHistorico) it = r_.erase(it);
    else ++it;
  }
}
std::vector<const Campainha::Registro*> Campainha::historico() const {
  std::vector<const Registro*> v;
  for (auto& x : r_) if (x.t.id != aberto_ && !x.teste) v.push_back(&x);
  return v;
}
}  // namespace casa
