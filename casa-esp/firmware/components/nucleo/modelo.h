// Dados do sistema. C++ puro: sem ESP-IDF e sem LVGL.
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace casa {
using Ms = int64_t;  // tempo desde que ligou
using Valor = std::variant<bool, int64_t, std::string>;

// Caixa máxima da foto já aberta. A tela desenha 1:1, sem redimensionar.
constexpr int kFotoMaxL = 352;
constexpr int kFotoMaxA = 264;

enum class FaseComando { Ocioso, Enviando, Aguardando, Falhou, SemConfirmacao };
enum class TipoControle { Liga, Faixa, Opcao, SoLeitura, Cor };

struct Controle {
  std::string codigo;  // vem do "model"; nunca fixo no código
  std::string nome;
  TipoControle tipo = TipoControle::SoLeitura;
  int64_t minimo = 0, maximo = 0, passo = 1;
  bool numerico = false;  // "value" no model: escala e unidade valem
  int escala = 0;         // casas decimais: 215 com escala 1 = 21,5
  std::string unidade;
  std::vector<std::string> opcoes;
  std::optional<Valor> confirmado;  // último valor dito pela Tuya; vazio = desconhecido
  std::optional<Valor> desejado;    // só enquanto há comando pendente
  FaseComando fase = FaseComando::Ocioso;
  bool recem = false;      // um comando daqui acabou de ser confirmado (some sozinho)
  int64_t carimbo_ms = 0;     // horário (Tuya) do valor confirmado; interno
  int64_t atualizado_ms = 0;  // quando o aparelho informou; 0 = não se sabe (só foi lido da nuvem)
  Ms visto = -1;              // relógio do painel no último informe; interno
  bool velho = false;         // só leitura e calado há mais que kLeituraVale
};

struct Aparelho {
  std::string id, nome, categoria, categoria_nome, comodo_id;
  std::string icone = "outro";
  bool online = false;
  bool oculto = false;
  bool fora_do_apagar_tudo = false;
  bool desatualizado = false;
  bool carregando = false;  // o "model" ainda não foi lido: não dá para dizer que não há controle
  std::string principal;  // código do liga/desliga mostrado no cartão
  std::vector<Controle> controles;
};
struct Comodo {
  std::string id, nome;
  int ordem = 0;
  std::string sensor_id;  // de onde vem a temperatura do cômodo; vazio = de lugar nenhum
};

enum class EstadoConexao {
  SemConfiguracao, ConectandoWifi, SemWifi, AcertandoHora, SemInternet,
  Validando, ChaveInvalida, RegiaoDesconhecida, Limitado, SemTempoReal,
  SemPrincipal, Pronto
};

enum class Comparacao { QualquerMudanca, Igual, Subiu };
struct RegraToque {  // "o que conta como toque"
  std::string aparelho_id, codigo;
  Comparacao comparacao = Comparacao::Subiu;
  std::optional<Valor> alvo;  // só para Igual
};

enum class EstadoFoto { Nenhuma, Pedindo, Aguardando, Baixando, Pronta, Indisponivel };
enum class MotivoSemFoto {
  Nenhum, SemConsentimento, SemCampainha, Recusada, TempoEsgotado,
  ErroBaixar, FormatoNaoSuportado, SemConexao, Limite
};
struct Toque {
  std::string id;  // aleatório; igual em todos os painéis
  int64_t quando_epoch_ms = 0;
  EstadoFoto foto = EstadoFoto::Nenhuma;
  MotivoSemFoto motivo = MotivoSemFoto::Nenhum;
  bool visto = false;  // alguém fechou, silenciou ou olhou os últimos toques
};

struct Imagem {  // RGB565, na ordem de bytes do processador
  int largura = 0, altura = 0;
  std::vector<uint16_t> pixels;
};

enum class Papel { Sozinho, Principal, Secundario };
}  // namespace casa
