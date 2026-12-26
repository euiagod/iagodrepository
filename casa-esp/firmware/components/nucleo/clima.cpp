#include "clima.h"
#include <algorithm>
#include <cmath>
#include "texto.h"

namespace casa {
using namespace tempos;
namespace openmeteo {
std::string url_busca(const std::string& t) {
  std::string u = "https://geocoding-api.open-meteo.com/v1/search?count=6&language=pt&format=json&name=";
  for (unsigned char c : t) {
    if (isalnum(c) || c == '-' || c == '.' || c == '_') { u += (char)c; continue; }
    char b[4];
    snprintf(b, sizeof b, "%%%02X", c);
    u += b;
  }
  return u;
}
std::string url_agora(double lat, double lon) {
  char b[320];  // duas casas (~1 km): chega para o clima e não entrega a casa
  snprintf(b, sizeof b, "https://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f&current=temperature_2m,weather_code,is_day&daily=weather_code,temperature_2m_max,temperature_2m_min&timezone=auto&forecast_days=5&timeformat=unixtime", lat, lon);
  return b;
}
bool ler_cidades(const RespostaHttp& h, std::vector<Cidade>& v) {
  JsonDocument d;
  if (h.status != 200 || deserializeJson(d, h.corpo.data(), h.corpo.size()) || !d.is<JsonObject>() || (d["error"] | false)) return false;
  for (JsonObjectConst o : d["results"].as<JsonArrayConst>()) {  // sem resultado, "results" nem vem
    if (!o["latitude"].is<double>() || !o["longitude"].is<double>()) continue;
    Cidade c;
    c.nome = limpar_nome(o["name"] | "", 40);
    std::string uf = limpar_nome(o["admin1"] | "", 40), pais = limpar_nome(o["country"] | "", 40);
    c.regiao = uf.empty() || pais.empty() ? uf + pais : uf + ", " + pais;
    c.lat = o["latitude"];
    c.lon = o["longitude"];
    if (!c.nome.empty() && std::fabs(c.lat) <= 90 && std::fabs(c.lon) <= 180) v.push_back(std::move(c));
    if (v.size() == 6) break;
  }
  return true;
}
bool ler_agora(const RespostaHttp& h, Agora& a) {
  JsonDocument d;
  if (h.status != 200 || deserializeJson(d, h.corpo.data(), h.corpo.size())) return false;
  JsonObjectConst c = d["current"];
  if (!c["temperature_2m"].is<double>() || !c["weather_code"].is<int>()) return false;
  a.graus = c["temperature_2m"];
  a.codigo = c["weather_code"];
  a.dia = (c["is_day"] | 1) != 0;
  a.quando_s = c["time"] | (int64_t)0;
  a.fuso_s = d["utc_offset_seconds"] | 0;
  a.dias.clear();
  // Sem previsão, o clima de agora continua valendo; um dia sem número é pulado.
  JsonObjectConst p = d["daily"];
  JsonArrayConst ts = p["time"], ks = p["weather_code"], mx = p["temperature_2m_max"], mn = p["temperature_2m_min"];
  for (size_t i = 0; i < ts.size() && i < 7; ++i) {
    if (!ts[i].is<int64_t>() || !ks[i].is<int>() || !mx[i].is<double>() || !mn[i].is<double>()) continue;
    Dia x{(ts[i].as<int64_t>() + a.fuso_s) / 86400, mn[i], mx[i], ks[i]};
    if (x.minima > -90 && x.maxima < 70 && x.minima <= x.maxima) a.dias.push_back(x);
  }
  return a.graus > -90 && a.graus < 70;
}
}  // namespace openmeteo

TempoCeu ceu_de(int k) {  // tabela WMO da documentação
  if (k == 0 || k == 1) return TempoCeu::Limpo;
  if (k == 2) return TempoCeu::Parcial;
  if (k == 3) return TempoCeu::Nublado;
  if (k == 45 || k == 48) return TempoCeu::Neblina;
  if (k >= 51 && k <= 57) return TempoCeu::Garoa;
  if ((k >= 61 && k <= 67) || (k >= 80 && k <= 82)) return TempoCeu::Chuva;
  if ((k >= 71 && k <= 77) || k == 85 || k == 86) return TempoCeu::Neve;
  if (k >= 95 && k <= 99) return TempoCeu::Tempestade;
  return TempoCeu::Desconhecido;
}

void Clima::buscar(const std::string& t) {
  buscar_ = limpar_nome(t, 60);
  achadas_.clear();
  busca_ = buscar_.size() < 2 ? BuscaCidade::NadaEncontrado : BuscaCidade::Buscando;
  if (busca_ != BuscaCidade::Buscando) buscar_.clear();
  mudou_ = true;
}
bool Clima::escolher(int i) {
  if (i < 0) cidade(std::nullopt);
  else if (i >= (int)achadas_.size()) return false;
  else cidade(achadas_[i]);
  achadas_.clear();
  busca_ = BuscaCidade::Nenhuma;
  return true;
}
void Clima::cidade(std::optional<Cidade> c) {
  cidade_ = std::move(c);
  agora_.reset();
  ++serie_;
  voando_ = false;
  prox_ = 0;
  recuo_.zerar();
  mudou_ = true;
}
bool Clima::velho() const { return !agora_ || r_.agora() - lido_em_ > kClimaVale; }

bool Clima::passo(bool liberado) {
  Ms t = r_.agora();
  if (velho() != era_velho_) { era_velho_ = velho(); mudou_ = true; }
  if (liberado && !buscar_.empty()) {
    PedidoHttp p;
    p.url = openmeteo::url_busca(buscar_);
    p.com_chave = false;
    p.max_bytes = 32768;
    buscar_.clear();
    cli_.pedir(std::move(p), [this](const RespostaHttp& h) {
      if (busca_ != BuscaCidade::Buscando || !buscar_.empty()) return;  // já é outra busca
      achadas_.clear();
      bool ok = openmeteo::ler_cidades(h, achadas_);
      busca_ = !ok ? BuscaCidade::Falhou : achadas_.empty() ? BuscaCidade::NadaEncontrado : BuscaCidade::Escolher;
      mudou_ = true;
    });
  }
  if (liberado && cidade_ && !voando_ && t >= prox_) {
    PedidoHttp p;
    p.url = openmeteo::url_agora(cidade_->lat, cidade_->lon);
    p.com_chave = false;
    p.limite_ms = 5000;
    p.max_bytes = 8192;
    voando_ = true;
    uint32_t s = serie_;
    cli_.pedir(std::move(p), [this, s](const RespostaHttp& h) {
      if (s != serie_) return;
      voando_ = false;
      openmeteo::Agora a;
      int64_t e = r_.epoch_ms() / 1000;
      bool ok = openmeteo::ler_agora(h, a) && (!e || !a.quando_s || e - a.quando_s < kClimaVale / 1000);
      if (!ok) { prox_ = r_.agora() + recuo_.proximo(); return; }
      recuo_.zerar();
      agora_ = a;
      lido_em_ = r_.agora();
      prox_ = lido_em_ + kClimaCada;
      mudou_ = true;
    });
  }
  bool m = mudou_;
  mudou_ = false;
  return m;
}

ClimaUi Clima::ui() const {
  ClimaUi u;
  u.configurado = cidade_.has_value();
  if (cidade_) u.cidade = cidade_->nome;
  u.busca = busca_;
  for (auto& c : achadas_) u.cidades.push_back({c.nome, c.regiao});
  if (!velho()) {
    u.valido = true;
    u.graus = (int)std::lround(agora_->graus);
    u.ceu = ceu_de(agora_->codigo);
    u.dia = agora_->dia;
    int64_t e = r_.epoch_ms() / 1000, hoje = e ? (e + agora_->fuso_s) / 86400 : 0;
    for (auto& d : agora_->dias)
      if (d.dia >= hoje) u.dias.push_back({(int)((d.dia + 4) % 7), (int)std::lround(d.minima), (int)std::lround(d.maxima), ceu_de(d.codigo)});  // 1/1/1970 foi quinta
  }
  return u;
}
}  // namespace casa
