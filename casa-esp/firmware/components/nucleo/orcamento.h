// Cota própria, prioridade, pausa por limite e espera crescente (doc 03, 3.8).
#pragma once
#include <deque>
#include <functional>
#include "portas.h"
#include "tempos.h"

namespace casa {
class Recuo {  // 1, 2, 4… até o máximo, com ±20% ao acaso
 public:
  Recuo(IAleatorio& a, Ms inicial = 1000, Ms maximo = tempos::kRecuoMax) : a_(a), ini_(inicial), max_(maximo) {}
  Ms proximo();
  void zerar() { n_ = 0; }

 private:
  IAleatorio& a_;
  Ms ini_, max_;
  int n_ = 0;
};

// Status que nunca vieram da rede: o pedido nem saiu.
constexpr int kStatusLimitado = -429;
constexpr int kStatusBloqueado = -1;
constexpr int kStatusTeto = -2;

class Cliente {
 public:
  using AoResponder = std::function<void(const RespostaHttp&)>;
  Cliente(IHttp& http, IRelogio& relogio) : http_(http), relogio_(relogio) {}

  // A resposta (ou a recusa) chega sempre depois, em passo() ou ao_http().
  // furar: sai mesmo bloqueado (só a conferência da chave usa).
  IdPedido pedir(PedidoHttp, AoResponder, bool furar = false);
  void ao_http(const RespostaHttp&);
  void passo();

  void pausar(Ms por);        // 429: ninguém sai e quem espera falha agora
  void retomar() { pausa_ate_ = 0; }
  bool pausado() const;
  int pausa_restante_s() const;
  void bloquear(bool b);      // chave inválida, região desconhecida, secundário…
  void teto_diario(int n) { teto_ = n; }
  int pedidos_hoje() const { return hoje_; }
  bool ocioso() const { return fila_.empty() && !voando_[0].id && !voando_[1].id; }

 private:
  struct Item { PedidoHttp p; AoResponder cb; bool furar = false; };
  struct Voo { IdPedido id = 0; Ms ate = 0; AoResponder cb; };
  void falhar_fila(int status, bool todos);
  void virar_dia();
  IHttp& http_;
  IRelogio& relogio_;
  std::deque<Item> fila_;
  std::vector<std::pair<int, Item>> recusados_;
  Voo voando_[2];  // [0] API da Tuya, [1] foto (outro domínio)
  Ms pausa_ate_ = 0, ultimo_comando_ = -1000000;
  bool bloqueado_ = false;
  int hoje_ = 0, teto_ = tempos::kTetoDiario;
  int64_t dia_ = -1;
};
}  // namespace casa
