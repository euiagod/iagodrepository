// Só para nucleo*.cpp.
#pragma once
#include <deque>
#include <map>
#include <tuple>
#include "campainha.h"
#include "clima.h"
#include "comando.h"
#include "conexao.h"
#include "contrato_json.h"
#include "decks.h"
#include "fonte_tuya.h"
#include "foto.h"
#include "nucleo.h"
#include "orcamento.h"
#include "paineis.h"
#include "registro.h"
#include "regra_toque.h"
#include "texto.h"
#include "tuya_protocolo.h"

namespace casa {
struct Nucleo::Interno : IDestinoFonte {
  explicit Interno(Portas portas);
  void iniciar();
  void passo();

  tuya::Regiao regiao{};
  bool tem_regiao = false;
  uint32_t chave_vista = 0, geracao = 0;  // resposta pedida com a chave anterior não conta

  // --- partes ---
  Portas p;
  Cliente cli;
  Conexao con;
  FonteTuya tuya_;
  std::vector<IFonteAparelhos*> fontes{&tuya_};
  Comandos cmd;
  FonteToqueRegra regra;
  Aprendizado apr;
  FotoCapturaIpc captura;
  Campainha camp;
  Paineis pn;
  Clima clima;

  // --- configuração guardada ---
  struct Org { std::string comodo, icone, principal; bool oculto = false, fora = false; };
  std::string id, nome = "Painel", comodo_id;
  PainelCfg cfg;
  std::string campainha_id;
  std::optional<bool> foto_permitida;
  int64_t consentimento_ms = 0;
  std::vector<Deck> decks;
  std::vector<Comodo> comodos;
  std::map<std::string, Org> org;
  std::map<std::string, int64_t> modelo_em;  // quando o model foi lido (epoch); 0 = sem hora

  // --- vivo ---
  EstadoUi ui;
  bool sujo = true, repouso = false, quer_zerar = false;
  std::vector<Aparelho> aparelhos;
  std::deque<std::string> fila_sync;
  Ms sync_prox = 0, ultimo_sync = -1000000, sync_pedido = -1;
  bool quer_sync = true, reler_modelos = false;
  std::map<std::string, Ms> sumiu_em;
  std::string foto_toque;
  std::optional<Aviso> ficou_sem;
  Ms ficou_sem_ate = 0;
  struct Grupo {
    struct Item { Valor quer; int fim = 0; /* 0 espera, 1 ok, 2 falhou */ };
    std::map<std::pair<std::string, std::string>, Item> itens;
    std::optional<Cena> cena;
  };
  std::optional<Grupo> grupo;
  std::optional<Aviso> grupo_aviso;
  Ms grupo_ate = 0;
  int brilho_atual = -1;
  using Visto = std::tuple<EstadoConexao, bool, bool, uint32_t, uint32_t, bool>;
  Visto visto{};  // muda só com o tempo, sem ninguém avisar
  int64_t ultimo_seg = -1, ultimo_min = -1;
  uint32_t ev_total = 0, ev_desc = 0, ev_fora = 0;
  std::string ultimo_erro;
  Ms diag_ate = 0;

  struct Portal {
    PortalUi u;
    Ms ate = 0, testando_em = 0, fechar_em = 0;
    bool mexeu = false, com_codigo = false, wifi_ok = false;
    std::string ssid0, senha0, chave0;  // o que valia antes
    bool era_secundario = false;
    std::string codigo, cidade;
  };
  std::optional<Portal> portal;

  // --- secundário: espelho do principal ---
  CampainhaUi camp_remota;
  ConexaoUi con_remota;
  ClimaUi clima_remoto;
  std::vector<Aviso> avisos_remotos;
  bool tem_espelho = false;

  // --- foto pela rede ---
  struct FotoSaindo { std::string toque; std::vector<uint8_t> jpeg; size_t pos = 0; bool comecou = false; };
  std::deque<FotoSaindo> envios;
  Ms envio_prox = 0;
  struct Chegada { std::string toque; std::vector<uint8_t> jpeg; size_t total = 0; };
  std::optional<Chegada> chegada;
  std::map<std::string, uint32_t> lan_ultimo;  // resumo do que já foi enviado
  uint32_t lan_resto = 0;
  uint32_t lan_rev = 0;
  Ms lan_prox = 0;

  // --- nucleo.cpp ---
  Ms agora() const { return p.relogio.agora(); }
  bool eh_espelho() const { return pn.papel() == Papel::Secundario && !pn.assumiu(); }
  Aparelho* achar(const std::string& id);
  void aplicar_config();
  void chamar(PedidoHttp, std::function<void(const tuya::Envelope&)>, bool furar = false);
  void pedir_lista();
  IFonteAparelhos* fonte(const std::string& id) const;
  void lista(const std::string& prefixo, const std::vector<ResumoAparelho>&) override;
  void valor(const std::string& prefixo, const std::string& cru, const std::string& codigo, const Valor&, int64_t quando) override;
  void online(const std::string& prefixo, const std::string& cru, bool) override;
  void sincronizar();
  void passo_sync();
  void ler_modelo(const std::string& id);
  void ler_detalhe(const std::string& id, Prioridade, std::function<void(bool)>);
  void valor(Aparelho&, const std::string& codigo, const Valor&, int64_t quando, bool informado);  // informado: o aparelho avisou agora
  bool envelhecer();  // marca leituras velhas; true se algo mudou
  void ws_texto(const std::string&);
  void tocar(int64_t quando_ms, bool teste);
  void pedir_foto(const std::string& toque);
  void baixar_foto(const std::string& toque, const std::string& url);
  void abrir_foto(const std::string& toque, std::vector<uint8_t> jpeg);
  void por_foto(const std::string& toque, EstadoFoto, MotivoSemFoto, std::shared_ptr<Imagem> = nullptr);
  bool em_silencio() const;
  void ajustar_brilho();
  void erro(const std::string&);

  // --- nucleo_intencao.cpp ---
  Erro executar(const Intencao&, bool pela_rede);
  Erro definir(const Intencao&);
  Erro apagar_tudo(const std::optional<std::string>& comodo);
  Erro aplicar_cena(const std::string& comodo_id, Cena);
  void avaliar_grupo();
  void grupo_terminou(const std::string& ap, const std::string& cod, bool certo);
  void abrir_portal();
  void fechar_portal(bool certo);
  void ao_portal(const DadosPortal&);
  void ao_wifi(ResultadoWifi);
  void passo_portal();
  std::string cidade_pedida;  // do portal; vai para a busca quando a casa estiver no ar
  void passo_clima();

  // --- nucleo_guardar.cpp ---
  void carregar();
  void vestir(Aparelho&);  // põe cômodo, ícone, principal…
  bool modelo_guardado(Aparelho&);
  void guardar_modelo(const Aparelho&);
  void esquecer_modelo(const std::string& id);
  void salvar_painel();
  void salvar_campainha();
  void salvar_casa();
  void salvar_pares();
  void salvar_decks();
  void por_campainha(JsonObject) const;
  void ler_campainha(JsonObjectConst);
  void por_casa(JsonObject) const;
  void ler_casa(JsonObjectConst);
  std::string cofre(const char* k) { return p.cofre.ler(k).value_or(""); }
  std::map<std::string, std::string> a_gravar;  // o que a memória recusou; no cofre segue o valor anterior
  Ms regravar_em = 0;
  bool guardar(const char* k, const std::string& v);  // false = não coube: avisa na tela e tenta de novo
  void passo_guardar();
  void desfazer_teste();  // faltou luz com o portal testando dados novos

  // --- nucleo_lan.cpp ---
  void lan_estado(const std::string* so_para);
  void lan_passo();
  void lan_mensagem(const std::string& de, JsonObjectConst);
  void lan_foto(const std::string& toque, const std::vector<uint8_t>&);
  void assumir(bool);

  // --- nucleo_estado.cpp ---
  void montar();
};
}  // namespace casa
