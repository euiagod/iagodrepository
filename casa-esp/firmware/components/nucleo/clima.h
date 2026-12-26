// Clima opcional, pela Open-Meteo (open-meteo.com, dados CC BY 4.0, uso não
// comercial, sem chave). A cidade é escolhida pela pessoa numa lista; nada é
// adivinhado por IP, fuso ou aparelho. Sem cidade, nenhum pedido é feito.
#pragma once
#include <ArduinoJson.h>
#include "estado_ui.h"
#include "orcamento.h"

namespace casa {
struct Cidade { std::string nome, regiao; double lat = 0, lon = 0; };

namespace openmeteo {
std::string url_busca(const std::string& texto);
std::string url_agora(double lat, double lon);
bool ler_cidades(const RespostaHttp&, std::vector<Cidade>&);  // falso = resposta inválida; lista vazia é válida
struct Dia { int64_t dia = 0; double minima = 0, maxima = 0; int codigo = 0; };  // dia: dias desde 1970, no fuso da cidade
struct Agora { double graus = 0; int codigo = 0; bool dia = true; int64_t quando_s = 0; int fuso_s = 0; std::vector<Dia> dias; };
bool ler_agora(const RespostaHttp&, Agora&);
}  // namespace openmeteo
TempoCeu ceu_de(int codigo_wmo);

class Clima {
 public:
  Clima(Cliente& c, IRelogio& r, IAleatorio& a) : cli_(c), r_(r), recuo_(a, 60000, 30 * 60000) {}
  void buscar(const std::string& texto);
  bool escolher(int indice);  // da última busca; -1 = tirar o clima
  // liberado: há Wi-Fi e hora certa (sem hora não dá para conferir certificado) e a campainha não está ocupada
  bool passo(bool liberado);  // verdadeiro = mudou
  const std::optional<Cidade>& cidade() const { return cidade_; }
  void cidade(std::optional<Cidade>);
  ClimaUi ui() const;

 private:
  bool velho() const;
  Cliente& cli_;
  IRelogio& r_;
  Recuo recuo_;
  std::optional<Cidade> cidade_;
  std::vector<Cidade> achadas_;
  std::string buscar_;
  BuscaCidade busca_ = BuscaCidade::Nenhuma;
  std::optional<openmeteo::Agora> agora_;
  Ms lido_em_ = 0, prox_ = 0;
  uint32_t serie_ = 0;
  bool voando_ = false, mudou_ = false, era_velho_ = false;
};
}  // namespace casa
