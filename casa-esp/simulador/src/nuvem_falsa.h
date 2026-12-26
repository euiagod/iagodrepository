// A "nuvem da Tuya" de mentira: responde textos no formato do doc 02 §6.
// Não abre conexão nenhuma. Aparelhos e códigos aqui são inventados para teste.
#pragma once
#include <ArduinoJson.h>
#include <deque>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "portas.h"

class NuvemFalsa : public casa::IHttp, public casa::IWs {
 public:
  struct Ligacoes {
    std::function<casa::Ms()> agora;
    std::function<int64_t()> epoch;
    std::function<std::string()> chave;  // a chave que a porta de verdade leria do cofre
    std::function<void(casa::RespostaHttp)> http;
    std::function<void(casa::SituacaoWs, int)> ws;
    std::function<void(const std::string&)> texto;
  };
  explicit NuvemFalsa(Ligacoes l) : l_(std::move(l)) {}

  // IHttp / IWs
  void enviar(casa::PedidoHttp) override;
  void cancelar(casa::IdPedido) override;
  void abrir(const std::string& url) override;
  void fechar() override;

  bool montar_casa(const std::string& nome, JsonVariantConst nomes);  // padrao, vazia, grande, estranha
  bool cenario(JsonObjectConst);                                      // seção 5.3; falso = não é com a nuvem
  void passo();
  void desligar();  // o painel desligou: solta conexão e pedidos, a nuvem segue
  void wifi(bool);

  struct Ap {
    std::string id, nome, cat, cat_nome, comodo;
    bool online = true, sumido = false /* detail → result:null */, no_all = true;
    std::vector<std::pair<std::string, casa::Valor>> props;
    std::string modelo;  // texto JSON do "model"; vazio = result:null
  };
  std::vector<Ap> aps;
  std::vector<std::string> comodos;

  // Nuvem compartilhada entre dois simuladores: o que muda aqui sai por aqui.
  std::deque<std::string> saida;
  void entrar(const std::string& json);

  struct Contagem { int clima = 0, lista = 0, detalhe = 0, modelo = 0, comando = 0, alocar = 0, resolver = 0, foto = 0, ws_abrir = 0;
                    int total() const { return lista + detalhe + modelo + comando + alocar + resolver; } } cont;
  std::vector<std::pair<casa::Ms, std::string>> diario;  // quando e que rota (sem ids nem chave)
  bool ws_aberto() const { return ws_ == 2; }
  std::string ultimo_corpo;  // último POST, para os testes
  bool foto_com_chave = false;
  // Defeitos que o servidor de verdade pode ter e os cenários da tela não oferecem.
  std::string lista_erro;       // code devolvido por devices/all; vazio = funciona
  std::string foto_url;                // no lugar da URL normal, quando preenchida
  std::vector<uint8_t> foto_corpo;     // no lugar da foto de exemplo
  casa::Ms resolver_demora = 0;        // capture/resolve lento
  int sempre_429 = -1;          // >= 0: toda chamada recebe 429 com este Retry-After
  std::function<bool(const std::string& chave)> aceita_chave;  // nulo = qualquer uma

 private:
  struct Saindo { casa::Ms em; casa::RespostaHttp r; std::function<void()> antes; };
  struct Agendado { casa::Ms em; std::function<void()> f; };
  Ap* achar(const std::string&);
  void mudar(Ap&, const std::string& cod, const casa::Valor&, bool contar_aos_outros = true);
  void evento(const std::string& json);
  void responder(casa::IdPedido, const std::string& corpo, casa::Ms extra = 0, int status = 200, std::function<void()> antes = nullptr);
  void tocar(const std::string& via, bool contar_aos_outros);
  Ligacoes l_;
  std::vector<Saindo> saindo_;
  std::vector<Agendado> depois_;
  bool wifi_ = true, internet_ = true;
  casa::Ms lat_ = 200, caiu_em_ = 0, limite_ate_ = 0;
  int retry_ = 0;
  bool chave_ruim_ = false, recusar_1008_ = false;
  std::string comando_ = "normal", comando_ap_, foto_ = "pronta_apos_ms", status_ = "ACCEPTED";
  casa::Ms foto_ms_ = 4000, alocado_em_ = 0;
  int ws_ = 0;  // 0 fechado, 1 abrindo, 2 aberto
  casa::Ms ws_em_ = 0;
  uint32_t ws_serie_ = 0;
  int toques_ = 0;
  std::string clima_ = "normal";  // normal, falha, invalido
  double graus_ = 23.4;
  int ceu_ = 2;
};
