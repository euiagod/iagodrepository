// Máquina de estados do comando (doc 03, 3.6): enviar, confirmar, desfazer.
#pragma once
#include <functional>
#include <map>
#include "fonte.h"
#include "tempos.h"

namespace casa {
class Comandos {
 public:
  using Envio = casa::Envio;
  struct Ganchos {
    std::function<void(const std::string& ap, const std::string& cod, const Valor&, std::function<void(Envio)>)> enviar;
    // Lê o "detail". Antes de responder true, já terá chamado ao_valor().
    std::function<void(const std::string& ap, std::function<void(bool)>)> reler;
    std::function<Controle*(const std::string& ap, const std::string& cod)> achar;
    std::function<void(const std::string& ap)> desatualizado;
    std::function<void(const std::string& ap, const std::string& cod, bool certo)> terminou;
    std::function<void()> mudou;  // o aviso de falha saiu da tela
  };
  explicit Comandos(Ganchos g) : g_(std::move(g)) {}

  void pedir(Ms agora, const std::string& ap, const std::string& cod, const Valor&);
  // Um valor confirmado acabou de ser gravado no controle.
  void ao_valor(Ms agora, const std::string& ap, const std::string& cod, const Valor&);
  void passo(Ms agora);
  bool ocupado(const std::string& ap, const std::string& cod) const;
  bool algum() const { return !p_.empty(); }
  void esquecer(const std::string& prefixo = "");  // descarta sem avisar; vazio = tudo

 private:
  using Chave = std::pair<std::string, std::string>;
  struct Item {
    uint32_t serie = 0;
    Valor desejado;
    std::optional<Valor> proximo;
    FaseComando fase = FaseComando::Enviando;
    bool deu_erro = false, lendo = false;
    int leituras = 0;
    Ms aceito_em = 0, limpar_em = 0;
  };
  void iniciar(Ms, const Chave&, const Valor&);
  void reler(Ms, const Chave&);
  void concluir(Ms, const Chave&, FaseComando fim);
  void pintar(const Chave&, const Item&);
  Ganchos g_;
  std::map<Chave, Item> p_;
  std::map<Chave, Ms> recentes_;  // confirmados há pouco
  uint32_t serie_ = 0;
  Ms agora_ = 0;
};
}  // namespace casa
