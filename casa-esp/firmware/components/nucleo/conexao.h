// Máquina de estados da conexão (doc 03, 3.5). Não fala com ninguém: recebe
// fatos e chama Acoes. O estado é calculado a partir dos fatos.
#pragma once
#include <functional>
#include "orcamento.h"
#include "tuya_protocolo.h"

namespace casa {
class Conexao {
 public:
  struct Acoes {
    std::function<void()> conectar_wifi;
    std::function<void()> pedir_lista;  // responder com ao_lista()
    std::function<void()> abrir_ws, fechar_ws;
    std::function<void()> reconectou;   // reler estados
    std::function<void(int64_t de, int64_t ate)> ficou_sem;
  };
  enum class Config { Falta, Ok, RegiaoRuim, SoWifi /* secundário: sem nuvem */ };

  Conexao(IRelogio& r, IAleatorio& a, Acoes acoes);
  void configurar(Config c);
  Config config() const { return cfg_; }
  void nuvem_nova();  // chave trocada: recomeçar a validação

  void ao_wifi(bool conectado);
  void ao_resposta(const tuya::Envelope&);  // TODA resposta da API passa aqui
  void ao_lista(bool ok);
  void ao_ws_abriu();
  void ao_ws_fechou(int codigo);
  void ao_ws_evento();
  void tentar_de_novo();
  void passo();

  EstadoConexao estado() const;
  bool wifi() const { return wifi_; }
  bool tempo_real() const { return comprovado_; }
  bool conectando_avisos() const;
  bool desatualizado() const;
  bool api_liberada() const;
  bool validado() const { return validado_; }
  // A próxima lista decide se há conexão ou se a chave vale: não pode parar no teto diário.
  bool lista_essencial() const { return !validado_ || sem_internet_ || chave_ruim_ || ws_fatal_ || suspeitas_ > 0; }
  Ms limitado_ate() const { return limitado_ate_; }
  Ms sem_tempo_real_ha() const;  // 0 se está ok
  std::optional<int> nova_tentativa_s() const;

 private:
  enum class Ws { Fechado, Abrindo, Aberto };
  bool nuvem() const { return cfg_ == Config::Ok; }
  void agendar_lista(Ms quando);
  void largar_ws();
  void provar();
  IRelogio& r_;
  Acoes x_;
  Config cfg_ = Config::Falta;
  bool wifi_ = false, wifi_falhou_ = false;
  Ms wifi_desde_ = 0, wifi_prox_ = 0, wifi_ok_em_ = 0;
  Recuo recuo_wifi_, recuo_rest_, recuo_ws_, recuo_lista_;
  bool validado_ = false, sem_internet_ = false, chave_ruim_ = false;
  int falhas_ = 0, suspeitas_ = 0, limites_ = 0 /* 429 seguidos */;
  Ms limitado_ate_ = 0;
  Ms lista_prox_ = -1;  // -1 = nada agendado
  bool lista_voando_ = false;
  Ms ultimo_ok_ = -1000000;
  Ms confere_de_ = 0, confere_passo_ = 0;  // conferência por REST quando os avisos caem sem nunca terem firmado
  Ws ws_ = Ws::Fechado;
  bool comprovado_ = false, ws_fatal_ = false, conferido_ = false;
  Ms ws_prox_ = 0, ws_desde_ = 0, ws_caiu_ = 0;
  bool ja_foi_ = false;  // já houve tempo real alguma vez
  int64_t caiu_epoch_ = 0, voltou_epoch_ = 0;
  Ms caiu_ms_ = 0;
};
}  // namespace casa
