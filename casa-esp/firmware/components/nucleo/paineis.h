// Vários painéis: parear, manter sessão, principal/secundário/reserva (doc 03, 6.7).
// Cuida de QUEM fala com quem; o conteúdo (estado, intenção, foto) é do Nucleo.
#pragma once
#include <functional>
#include <map>
#include "ArduinoJson.h"
#include "estado_ui.h"
#include "lan_protocolo.h"
#include "tempos.h"

namespace casa {
class Paineis {
 public:
  struct Par {
    std::string id, nome, chave;  // chave: 32 bytes
    bool reserva = false;
  };
  struct Ganchos {
    std::function<void()> salvar;                                  // pares mudaram
    std::function<void(const std::string& de, JsonObjectConst)> mensagem;
    std::function<void(const std::string& id)> cliente_chegou;     // principal: sessão nova
    std::function<void()> servidor_mudou;                          // secundário: ganhou/perdeu/trocou
    std::function<void(bool certo)> pareou;                        // secundário: fim do pareamento
    std::function<void(bool assumir)> assumir;                     // reserva: assumir ou recolher
    std::function<void()> removido;                                // o principal me tirou
    std::function<void(JsonObject)> por_reserva;                   // principal: segredo e regras para a reserva
    std::function<void(JsonObjectConst)> ler_reserva;              // reserva: guardar (ou apagar, se ativa=false)
    std::function<bool()> validado;                                // a nuvem respondeu?
    std::function<std::string()> meu_nome;
  };
  Paineis(ILan&, IRelogio&, IAleatorio&, Ganchos);

  void iniciar(const std::string& meu_id, Papel papel);
  void carregar(JsonObjectConst);
  void guardar(JsonObject) const;
  Papel papel() const { return papel_; }
  void papel(Papel p);
  void voltar(JsonObjectConst pares, Papel p) { papel(p); carregar(pares); ajustar_transporte(); }  // desfaz uma troca de papel
  void ao_rede(bool conectada);
  void ao_lan(const std::string& endereco, const std::string& quadro);
  void passo();

  // --- principal ---
  std::string mostrar_codigo();
  std::optional<std::string> codigo() const { return codigo_.empty() ? std::nullopt : std::optional<std::string>(codigo_); }
  bool definir_reserva(const std::string& id, bool);
  bool remover(const std::string& id);
  void reenviar_reserva();  // regras ou chave mudaram
  void a_todos(const JsonDocument&);
  bool enviar_a(const std::string& id, const JsonDocument&);
  std::vector<PainelRemotoUi> lista() const;
  size_t clientes_ligados() const;
  std::vector<std::string> ids_ligados() const;

  // --- secundário ---
  void parear(const std::string& codigo);
  bool tem_servidor() const { return !servidores_.empty(); }
  bool com_servidor() const { return !atual_.empty(); }
  Ms sem_servidor_ha() const;
  bool ao_servidor(const JsonDocument&);
  bool sou_reserva() const { return sou_reserva_; }
  bool assumiu() const { return assumiu_; }
  std::string nome_principal() const { return servidores_.empty() ? "" : servidores_[0].nome; }
  uint32_t recusadas() const { return recusadas_; }

 private:
  struct Ligacao {  // servidor → cliente
    std::string endereco, nova_endereco;
    lan::Sessao sessao, nova;
    bool nova_pareando = false, pareando = false;
    Ms visto = -1000000;
  };
  struct Subida {  // cliente → servidor
    lan::Sessao sessao;
    std::string sorteio;
    Ms ola_em = -1000000, visto = -1000000;
    bool validado = false;
  };
  bool serve() const { return papel_ == Papel::Principal || assumiu_; }
  void ao_ola(const std::string& end, const lan::Ola&);
  void ao_ola_ok(const lan::Ola&);
  void do_cliente(const std::string& id, Ligacao&, const std::string& texto);
  void do_servidor(const std::string& id, const std::string& texto);
  void mandar_ola(const std::string& id, Subida&, bool pareando);
  void escolher_servidor();
  void ajustar_transporte();
  void por_papel_do_cliente(const std::string& id);
  Par* cliente(const std::string& id);
  std::string sortear();
  ILan& l_;
  IRelogio& r_;
  IAleatorio& a_;
  Ganchos g_;
  std::string id_;
  Papel papel_ = Papel::Sozinho;
  bool rede_ = false, sou_reserva_ = false, assumiu_ = false;
  std::vector<Par> clientes_, servidores_;  // servidores_[0] = principal, [1] = reserva
  std::map<std::string, Ligacao> lig_;
  std::map<std::string, Subida> sub_;
  std::string codigo_, codigo_digitado_, atual_, par_id_;
  Ms codigo_ate_ = 0, parear_ate_ = 0, pulso_em_ = 0, perdeu_em_ = 0, rede_desde_ = 0;
  uint32_t recusadas_ = 0;
};
}  // namespace casa
