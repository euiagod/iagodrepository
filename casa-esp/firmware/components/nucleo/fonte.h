// De onde vêm os aparelhos. Hoje só existe a Tuya (fonte_tuya). Outra fonte
// (Home Assistant, por exemplo) é outra classe IFonteAparelhos, entregue a
// Nucleo::acrescentar_fonte(). NENHUMA outra fonte está implementada.
//
// Todo id de aparelho que circula no núcleo, no cofre e na tela é "fonte:id",
// como "tuya:abc". A fonte só enxerga o próprio id, sem o prefixo ("cru").
#pragma once
#include <functional>
#include "estado_ui.h"
#include "portas.h"

namespace casa {
constexpr char kTuya[] = "tuya";
std::string com_fonte(const std::string& prefixo, const std::string& cru);
std::string fonte_de(const std::string& id);  // "" se não houver prefixo
std::string cru_de(const std::string& id);    // tudo depois do primeiro ':'

enum class Envio { Aceito, Erro, Recusado /* nem saiu: limite, bloqueio */ };

struct ResumoAparelho { std::string id /* cru */, nome, categoria, categoria_nome; bool online = false; };

// O que uma fonte conta por conta própria. ids crus.
struct IDestinoFonte {
  virtual ~IDestinoFonte() = default;
  virtual void lista(const std::string& prefixo, const std::vector<ResumoAparelho>&) = 0;
  virtual void valor(const std::string& prefixo, const std::string& cru, const std::string& codigo, const Valor&, int64_t quando_ms) = 0;
  virtual void online(const std::string& prefixo, const std::string& cru, bool) = 0;
};

struct IFonteAparelhos {
  virtual ~IFonteAparelhos() = default;
  struct Modelo {
    enum Situacao { Veio, NaoTem /* não insistir */, Depois } situacao = Depois;
    std::vector<Controle> controles;
  };
  struct Detalhe {
    bool veio = false, existe = false;
    std::optional<bool> online;
    std::vector<std::pair<std::string, Valor>> valores;
    int64_t quando_ms = 0;
  };
  virtual std::string prefixo() const = 0;      // sem ':'
  virtual void iniciar(IDestinoFonte&) {}
  virtual void passo() {}
  virtual Erro situacao() const = 0;            // Nenhum = aceita comandos; SemConexao; Limitado
  virtual void modelo(const std::string& cru, std::function<void(Modelo)>) = 0;
  virtual void detalhe(const std::string& cru, Prioridade, std::function<void(Detalhe)>) = 0;
  virtual void comandar(const std::string& cru, const std::string& codigo, const Valor&, std::function<void(Envio)>) = 0;
};
}  // namespace casa
