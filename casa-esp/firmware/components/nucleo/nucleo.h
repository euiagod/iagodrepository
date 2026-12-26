// O sistema inteiro, sem tela e sem hardware. Uma única tarefa o usa.
#pragma once
#include <memory>
#include "estado_ui.h"
#include "fonte.h"
#include "portas.h"

namespace casa {
enum class ResultadoWifi { Conectou, Caiu, SenhaErrada };

struct DadosPortal {  // o que a página do portal enviou
  std::string ssid, senha, chave;
  std::string codigo;  // pareamento: usado no lugar da chave
  std::string nome;    // nome deste painel (opcional)
  std::string cidade;  // texto a procurar para o clima (opcional)
};

class Nucleo {
 public:
  explicit Nucleo(Portas portas);
  ~Nucleo();
  // Antes de iniciar(). A Tuya já vem embutida.
  void acrescentar_fonte(IFonteAparelhos&);
  void iniciar();
  void passo();  // chamar a cada volta, sem bloquear

  // Fatos vindos das portas
  void ao_wifi(ResultadoWifi);
  void ao_http(RespostaHttp);
  void ao_ws(SituacaoWs, int codigo_fechamento);
  void ao_ws_texto(const std::string&);
  void ao_lan(const std::string& painel, const std::string& quadro);
  void ao_portal(const DadosPortal&);

  // Vindo da tela
  Erro executar(const Intencao&);
  void definir_repouso(bool);  // a tela avisa quando entra/sai do repouso (brilho)

  const EstadoUi& estado() const;  // "rev" muda quando algo muda
  std::shared_ptr<const Imagem> foto(const std::string& toque_id) const;

 private:
  struct Interno;
  Portas portas_;
  std::vector<IFonteAparelhos*> fontes_;
  std::unique_ptr<Interno> p_;
};
}  // namespace casa
