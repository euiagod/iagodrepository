// O contrato entre o núcleo e a tela (doc 03, seção 5).
// A tela SÓ lê EstadoUi e SÓ devolve Intencao.
#pragma once
#include "capacidades.h"
#include "modelo.h"

namespace casa {
constexpr int kVersaoContrato = 1;

struct FotoUi {
  EstadoFoto estado = EstadoFoto::Nenhuma;
  MotivoSemFoto motivo = MotivoSemFoto::Nenhum;
  int largura = 0, altura = 0;
};
struct ToqueUi {
  std::string id;
  int64_t quando_ms = 0;  // 0 = sem hora
  int ha_s = 0;           // segundos desde o toque; funciona mesmo sem hora
  int repeticoes = 1;
  bool teste = false;
  bool som = true;
  bool visto = false;     // falso no histórico = ninguém atendeu nem olhou ainda
  FotoUi foto;
};
struct ComodoUi {
  std::string id, nome;
  int ordem = 0, ligados = 0, desconhecidos = 0, sem_sinal = 0;
  std::string sensor_id;
  std::optional<Leitura> temperatura, umidade;  // do sensor escolhido; vazio = não mostrar
};
struct Candidato {
  std::string aparelho_id, codigo;
  int vezes = 0;
  Comparacao comparacao = Comparacao::QualquerMudanca;  // sugerida pelo que foi visto
};
enum class FaseAprendizado { Silencio, Aperte, NadaChegou, Escolher };
struct AprendizadoUi {
  int passo = 1, total = 3;
  FaseAprendizado fase = FaseAprendizado::Silencio;
  std::vector<Candidato> candidatos;
};
enum class PassoPortal { Esperando, Testando, SenhaWifiErrada, ChaveRecusada, RegiaoDesconhecida, SemInternet, CodigoRecusado, NaoSalvou, Pronto };
struct PortalUi {
  PassoPortal passo = PassoPortal::Esperando;
  std::string rede, senha;  // temporárias, da rede do próprio painel
  int expira_s = 0, encontrados = 0;
};
struct PainelRemotoUi {
  std::string id, nome;
  Papel papel = Papel::Secundario;
  bool ligado = false, reserva = false;
};
struct SilencioCfg {
  bool ativo = false;
  std::string de = "22:00", ate = "07:00";
};
struct PainelCfg {
  int brilho = 80, volume = 70, repouso_s = 60;
  bool pede_foto = true;
  int fuso_min = -180;  // horário de Brasília
  bool reduzir_animacoes = false;   // mesmo conteúdo, sem movimento
  bool transicoes_simples = false;  // sem deslizar a tela inteira
  bool noite = true;                // das 20h às 6h, o que está ligado aparece mais escuro
  SilencioCfg silencio;
};
enum class Cena { Claro, Cinema, Noite };
enum class TipoAviso {
  SemWifi, SemInternet, SemPrincipal, Limitado, SemTempoReal,
  CampainhaNaoConfigurada, CampainhaSemSinal, FicouSemConexao, GrupoParcial, NaoSalvou
};
struct Aviso {
  TipoAviso tipo;
  int64_t de_ms = 0, ate_ms = 0;  // FicouSemConexao
  int ok = 0, total = 0;          // GrupoParcial
  int segundos = 0;               // Limitado
  std::string nome;               // SemPrincipal; GrupoParcial: o primeiro que falhou
  std::optional<Cena> cena;       // GrupoParcial: vazio = era "Apagar tudo"
};
struct ConexaoUi {
  EstadoConexao estado = EstadoConexao::SemConfiguracao;
  bool tempo_real = false;
  bool conectando_avisos = false;  // aviso discreto, não é erro
  bool desatualizado = false;
  std::optional<int> nova_tentativa_s;
  std::string regiao;
  int pedidos_hoje = 0;
};
struct CampainhaUi {
  bool configurada = false;
  std::string aparelho_id;
  std::optional<bool> online;
  std::string fonte;  // "regra" ou ""
  std::optional<bool> foto_permitida;  // vazio = ainda não perguntado
  std::optional<AprendizadoUi> aprendizado;
  std::optional<ToqueUi> toque;
};
struct DiagnosticoUi {
  bool ativo = false;
  uint32_t eventos = 0, desconhecidos = 0, descartados = 0;
  std::string ultimo_erro;
};
enum class TempoCeu { Desconhecido, Limpo, Parcial, Nublado, Neblina, Garoa, Chuva, Neve, Tempestade };
enum class BuscaCidade { Nenhuma, Buscando, Escolher, NadaEncontrado, Falhou };
struct ClimaUi {
  bool configurado = false;
  bool valido = false;  // falso = nunca lido ou velho: NÃO mostrar
  std::string cidade;
  int graus = 0;
  TempoCeu ceu = TempoCeu::Desconhecido;
  bool dia = true;
  struct Dia { int semana = 0, minima = 0, maxima = 0; TempoCeu ceu = TempoCeu::Desconhecido; };  // semana: 0 = domingo
  std::vector<Dia> dias;  // de hoje em diante; vazio = sem previsão: NÃO mostrar
  BuscaCidade busca = BuscaCidade::Nenhuma;
  struct Achada { std::string nome, regiao; };
  std::vector<Achada> cidades;  // para a pessoa escolher
};
// Decks: telas principais entre as quais a pessoa alterna.
enum class TipoDeck { Comodos, Grade };
enum class TipoBloco { Relogio, Aparelho, ApagarTudo, UltimaVisita, Conexao, Clima };
struct Bloco {
  TipoBloco tipo = TipoBloco::Relogio;
  int coluna = 0, linha = 0, largura = 1, altura = 1;
  std::string aparelho_id, codigo;  // Aparelho; id vazio = lugar livre; código vazio = o principal
  std::string comodo_id;            // ApagarTudo; vazio = casa toda
};
struct Deck {
  std::string id, nome;
  TipoDeck tipo = TipoDeck::Grade;
  int colunas = 4, linhas = 3;
  std::vector<Bloco> blocos;
};
struct EstadoUi {
  uint32_t rev = 0;
  int64_t hora_ms = 0;
  bool configuracao = false;  // modo
  std::string painel_id, painel_nome, painel_comodo_id;
  Papel papel = Papel::Sozinho;
  bool assumiu = false;  // reserva fazendo o papel de principal
  ConexaoUi conexao;
  std::vector<ComodoUi> comodos;
  std::vector<Aparelho> aparelhos;
  std::vector<Deck> decks;  // nunca vazio; o primeiro é a casa por cômodos
  ClimaUi clima;
  CampainhaUi campainha;
  std::vector<ToqueUi> historico;
  std::optional<PortalUi> portal;
  std::vector<PainelRemotoUi> outros_paineis;
  std::optional<std::string> codigo_pareamento;
  PainelCfg painel_cfg;
  std::vector<Aviso> avisos;  // do mais grave para o menos
  DiagnosticoUi diagnostico;
};

struct Intencao {
  enum class Tipo {
    Definir, ApagarTudo, Silenciar, FecharToque, TestarCampainha, EscolherCampainha,
    AprenderCampainha, SalvarRegraToque, PermitirFoto, CriarComodo, RenomearComodo,
    ApagarComodo, Organizar, ConfigurarPainel, DefinirSilencio, AtualizarAparelhos,
    TentarDeNovo, MostrarCodigoPareamento, DefinirReserva, RemoverPainel,
    ModoDiagnostico, AbrirPortal, FecharPortal, ApagarConfiguracao, SalvarDeck,
    BuscarCidade, EscolherCidade, DefinirSensor, VerToque, AplicarCena
  };
  Tipo tipo = Tipo::TentarDeNovo;
  std::string aparelho_id, codigo, toque_id, painel_id, de, ate;
  std::optional<std::string> comodo_id, nome, icone, principal;  // vazio = não mexer
  std::optional<Valor> valor, alvo;
  Comparacao comparacao = Comparacao::Subiu;
  bool comecar = true;                                // AprenderCampainha
  bool ligado = false;                                // permitir, ativo, reserva
  int indice = -1;                                    // EscolherCidade; -1 = sem clima
  std::optional<bool> oculto, fora_do_apagar_tudo, pede_foto, reduzir_animacoes, transicoes_simples, noite;
  Cena cena = Cena::Claro;                            // AplicarCena, com comodo_id
  std::optional<Deck> deck;                           // SalvarDeck: a grade inteira
  std::optional<int> brilho, volume, repouso_s, fuso_min;
};

enum class Erro {
  Nenhum, JsonInvalido, Versao, TipoDesconhecido, AparelhoDesconhecido, ControleDesconhecido,
  ValorForaDaFaixa, AparelhoSemSinal, SemConexao, Limitado, SoNoPrincipal, CampoInvalido
};

// ---- Contas que a tela e o núcleo fazem do mesmo jeito ----
const Controle* achar_controle(const Aparelho&, const std::string& codigo);
const Aparelho* achar_aparelho(const std::vector<Aparelho>&, const std::string& id);
// Liga/desliga de verdade: o principal e os códigos com "switch".
bool eh_interruptor(const Aparelho&, const Controle&);
std::vector<const Controle*> interruptores(const Aparelho&);
// true/false conhecido, vazio = "—"
std::optional<bool> ligado(const Aparelho&);
// Aparelhos que "Apagar tudo" atingiria agora. comodo vazio = casa toda.
std::vector<std::string> apagaveis(const std::vector<Aparelho>&, const std::optional<std::string>& comodo_id);
// Cenas: o que cada luz deve ficar, só com o que ela declarou. Quem não regula
// o brilho fica ligada em Claro e desligada em Cinema e Noite.
struct PassoCena { const Controle* controle; Valor valor; };
std::vector<PassoCena> plano_cena(const Aparelho&, Cena);
std::vector<const Aparelho*> luzes_da_cena(const std::vector<Aparelho>&, const std::string& comodo_id);  // inclui as sem sinal
enum class SituacaoCena { Nao, Indo, Sim };
SituacaoCena situacao_cena(const std::vector<Aparelho>&, const std::string& comodo_id, Cena);
bool de_noite(const PainelCfg&, int64_t hora_ms);  // hora 0 = não se sabe: falso
// O caminho de um comando, para a tela animar sem mentir. Confirmado dura
// pouco e só acontece quando a fonte disse que mudou.
enum class Ciclo { Parado, Pendente, Confirmado, Falhou };
Ciclo ciclo(const Controle&);
// Blocos que devem aparecer. Sem clima válido, um bloco alto vira relógio (se
// o deck ainda não tem um); um baixo some e o vizinho da
// esquerda ocupa o lugar.
std::vector<Bloco> blocos_visiveis(const Deck&, const ClimaUi&);
int para_pct(const Controle&, int64_t valor);
int64_t de_pct(const Controle&, int pct);
// Intensidade: o primeiro controle de faixa com nome de brilho, se houver.
const Controle* intensidade(const Aparelho&);
// Brilho informado pelo aparelho, em %. Vazio = não tem ou não se sabe.
std::optional<int> brilho_pct(const Aparelho&);
}  // namespace casa
