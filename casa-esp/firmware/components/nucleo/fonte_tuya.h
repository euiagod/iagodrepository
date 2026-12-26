// A nuvem da Tuya como fonte de aparelhos.
#pragma once
#include "fonte.h"
#include "tuya_protocolo.h"

namespace casa {
class FonteTuya : public IFonteAparelhos {
 public:
  using Chamar = std::function<void(PedidoHttp, std::function<void(const tuya::Envelope&)>)>;
  FonteTuya(const tuya::Regiao& r, Chamar c, std::function<Erro()> s) : reg_(r), chamar_(std::move(c)), sit_(std::move(s)) {}
  std::string prefixo() const override { return kTuya; }
  Erro situacao() const override { return sit_(); }
  void modelo(const std::string&, std::function<void(Modelo)>) override;
  void detalhe(const std::string&, Prioridade, std::function<void(Detalhe)>) override;
  void comandar(const std::string&, const std::string&, const Valor&, std::function<void(Envio)>) override;

 private:
  const tuya::Regiao& reg_;
  Chamar chamar_;
  std::function<Erro()> sit_;
};
}  // namespace casa
