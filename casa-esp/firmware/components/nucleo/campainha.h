// Máquina de estados do aviso da campainha e histórico (doc 03, 3.7).
#pragma once
#include <functional>
#include <list>
#include <memory>
#include "estado_ui.h"
#include "tempos.h"

namespace casa {
class Campainha {
 public:
  struct Registro {
    Toque t;
    int repeticoes = 1;
    bool teste = false;
    Ms em = 0;             // último toque contado
    Ms foto_pedida_em = -1000000, foto_chegou_em = -1;
    std::shared_ptr<Imagem> imagem;
    int64_t ha_ms(Ms agora) const { return agora - em; }
  };
  struct Ganchos {
    std::function<void(const std::string& toque_id)> pedir_foto;
    std::function<void()> tocar_som, parar_som;
    std::function<void(const Registro&)> tocou;    // para os outros painéis
    std::function<void(const Registro&)> repetiu;  // ignorado aqui; em outro painel o aviso pode já estar fechado
  };
  explicit Campainha(Ganchos g) : g_(std::move(g)) {}

  // Com o aviso aberto, outro toque em até kMesmoToque é o mesmo. Depois de fechado
  // por alguém, todo toque avisa: antes avisar duas vezes do que perder uma visita.
  // ja_contado: veio do principal, que já separou as repetições.
  // novo_id: de um aviso novo; se for de um já fechado, ele volta. Falso = repetição ignorada.
  bool tocar(Ms agora, int64_t epoch_ms, bool teste, const std::string& novo_id, bool ja_contado = false);
  bool silenciar(const std::string& id);
  bool fechar(const std::string& id);  // pela pessoa; o fim do tempo não passa por aqui
  void ver(const std::string& id);     // vazio = todos os que já fecharam
  void passo(Ms agora);
  void foto(Ms agora, const std::string& id, EstadoFoto, MotivoSemFoto, std::shared_ptr<Imagem> = nullptr);

  const Registro* aberto() const;
  const Registro* achar(const std::string& id) const;
  bool som() const { return som_; }
  // Do mais novo para o mais velho; sem o aberto e sem testes.
  std::vector<const Registro*> historico() const;
  uint32_t rev() const { return rev_; }

 private:
  void encerrar();
  void aparar();
  Ganchos g_;
  std::list<Registro> r_;  // mais novo na frente
  std::string aberto_;
  bool som_ = false;
  Ms fecha_em_ = 0, som_prox_ = 0, som_ate_ = 0;
  Ms ultimo_ = -1000000, ultimo_teste_ = -1000000;
  uint32_t rev_ = 0;
};
}  // namespace casa
