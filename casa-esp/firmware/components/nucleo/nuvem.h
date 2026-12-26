// Quem fornece aparelhos, toques e fotos. Trocar de provedor é trocar a classe.
#pragma once
#include <functional>
#include "portas.h"

namespace casa {
struct EventoNuvem {
  std::string aparelho_id, codigo;
  Valor valor;
  int64_t quando_ms = 0;  // horário da Tuya; 0 = não veio
};

struct IFonteToque {  // quem avisa que tocaram
  virtual ~IFonteToque() = default;
  using AoTocar = std::function<void(int64_t quando_ms)>;
  virtual void ao_tocar(AoTocar) = 0;
  virtual void evento(const EventoNuvem&) = 0;
};

struct IFonteFoto {  // quem busca a imagem
  virtual ~IFonteFoto() = default;
  struct Resultado {
    EstadoFoto estado = EstadoFoto::Indisponivel;  // Pedindo, Aguardando, Baixando (com url) ou Indisponivel
    MotivoSemFoto motivo = MotivoSemFoto::Nenhum;
    std::string url;
  };
  using AoMudar = std::function<void(const Resultado&)>;
  virtual void pedir(const std::string& campainha_id, AoMudar) = 0;
  virtual void cancelar() = 0;
  virtual void passo() = 0;
};
}  // namespace casa
