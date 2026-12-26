// Foto sob demanda pela captura IPC (doc 02 §6.5, doc 03 §3.7).
#pragma once
#include "nuvem.h"
#include "orcamento.h"
#include "tuya_protocolo.h"

namespace casa {
class FotoCapturaIpc : public IFonteFoto {
 public:
  // chamar: envia à API e devolve o envelope lido (com o prefixo de região certo).
  using Chamar = std::function<void(bool alocar, const std::string& id, const std::string& corpo,
                                    std::function<void(const tuya::Envelope&)>)>;
  FotoCapturaIpc(IRelogio& r, Chamar c) : r_(r), chamar_(std::move(c)) {}
  void pedir(const std::string& campainha_id, AoMudar) override;
  void cancelar() override { ++serie_; ativo_ = false; }
  void passo() override;
  bool ativo() const { return ativo_; }

 private:
  void fim(MotivoSemFoto);
  void resolver();
  IRelogio& r_;
  Chamar chamar_;
  AoMudar cb_;
  std::string id_;
  tuya::Alocacao aloc_;
  uint32_t serie_ = 0;
  bool ativo_ = false, voando_ = false;
  int tentativas_ = 0;
  Ms inicio_ = 0, prox_ = 0;
};

struct SemFoto : IFonteFoto {  // se o teste H7 falhar
  void pedir(const std::string&, AoMudar cb) override { cb({EstadoFoto::Nenhuma, MotivoSemFoto::Nenhum, ""}); }
  void cancelar() override {}
  void passo() override {}
};

struct InfoJpeg { bool valido = false, baseline = false; int largura = 0, altura = 0; };
InfoJpeg ler_info_jpeg(const uint8_t* d, size_t n);
// Maior tamanho que cabe em max_l × max_a, múltiplo de 8, sem ampliar além de 1:1
// e sem reduzir mais que 8 vezes. Falso se não der.
bool caber(int l, int a, int max_l, int max_a, int& sl, int& sa);
constexpr int kJpegMaxL = 1600, kJpegMaxA = 1200;
}  // namespace casa
