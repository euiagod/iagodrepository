// O que os painéis dizem um ao outro (doc 03, 6.7).
#include <algorithm>
#include "interno.h"

namespace casa {
using namespace tempos;
namespace {
constexpr size_t kParte = 3072;  // vira 4 KB em base64
constexpr Ms kLanMin = 100;
constexpr size_t kEstadoMax = 24 * 1024;  // cabe com folga nos 64 KB do transporte, já em base64
std::string texto(JsonVariantConst d) {
  std::string s;
  serializeJson(d, s);
  return s;
}
}  // namespace

// so_para: retrato completo para um painel. Nulo: só o que mudou, para todos.
void Nucleo::Interno::lan_estado(const std::string* so_para) {
  JsonDocument d;
  d["t"] = "estado";
  JsonArray cs = d["comodos"].to<JsonArray>();
  for (auto& c : ui.comodos) por(cs.add<JsonObject>(), c);
  JsonArray ids = d["ids"].to<JsonArray>();
  for (auto& a : aparelhos) ids.add(a.id);
  por(d["campainha"].to<JsonObject>(), ui.campainha, false);
  por(d["conexao"].to<JsonObject>(), ui.conexao);
  por(d["clima"].to<JsonObject>(), ui.clima);
  JsonArray av = d["avisos"].to<JsonArray>();
  for (auto& a : ui.avisos) por(av.add<JsonObject>(), a);
  uint32_t resto = fnv1a(texto(d));
  JsonArray as = d["aparelhos"].to<JsonArray>();
  std::map<std::string, uint32_t> novo;
  // A casa grande vai em vários quadros: quem recebe já aceita "aparelhos" parcial.
  size_t cheio = 0;
  bool mandou = false;
  auto mandar = [&] {
    if (so_para) pn.enviar_a(*so_para, d); else pn.a_todos(d);
    as.clear();
    cheio = 0;
    mandou = true;
  };
  for (auto& a : aparelhos) {
    JsonDocument x;
    por(x.to<JsonObject>(), a);
    std::string t = texto(x);
    uint32_t h = fnv1a(t);
    novo[a.id] = h;
    auto it = lan_ultimo.find(a.id);
    if (so_para || it == lan_ultimo.end() || it->second != h) {
      if (as.size() && cheio + t.size() > kEstadoMax) mandar();
      as.add(x);
      cheio += t.size();
    }
  }
  if (so_para) return mandar();
  if (resto == lan_resto && as.size() == 0 && !mandou) return;
  lan_resto = resto;
  lan_ultimo = std::move(novo);
  mandar();
}

void Nucleo::Interno::lan_foto(const std::string& t, const std::vector<uint8_t>& j) {
  if (!pn.clientes_ligados()) return;
  FotoSaindo e;
  e.toque = t;
  e.jpeg = j;
  while (envios.size() > 1) envios.pop_front();
  envios.push_back(std::move(e));
}

void Nucleo::Interno::lan_passo() {
  Ms t = agora();
  if (!envios.empty() && t >= envio_prox) {  // uma parte por vez, para não encher a memória do transporte
    envio_prox = t + 20;
    FotoSaindo& e = envios.front();
    JsonDocument d;
    d["id"] = e.toque;
    if (!e.comecou) {
      e.comecou = true;
      d["t"] = "foto_inicio";
      d["tam"] = e.jpeg.size();
    } else if (e.pos < e.jpeg.size()) {
      size_t n = std::min(kParte, e.jpeg.size() - e.pos);
      d["t"] = "foto_parte";
      d["pos"] = e.pos;
      d["d"] = base64(e.jpeg.data() + e.pos, n);
      e.pos += n;
    } else {
      d["t"] = "foto_fim";
    }
    bool fim = d["t"] == "foto_fim";
    pn.a_todos(d);
    if (fim) envios.pop_front();
  }
  if (eh_espelho() || t < lan_prox || !pn.clientes_ligados()) return;
  lan_prox = t + kLanMin;
  if (lan_rev != ui.rev) {
    lan_rev = ui.rev;
    lan_estado(nullptr);
  }
}

void Nucleo::Interno::lan_mensagem(const std::string& de, JsonObjectConst m) {
  std::string t = m["t"] | "";
  sujo = true;
  if (!eh_espelho()) {  // principal (ou reserva em exercício): só aceita pedidos
    if (t == "intencao") {
      Intencao i;
      Erro e = ler_intencao(m["i"].as<JsonObjectConst>(), i);
      if (e == Erro::Nenhum) e = executar(i, true);
      if (e != Erro::Nenhum) registrar("Pedido do painel %s recusado: %s", de.c_str(), casa::nome(e));
    } else if (t == "aviso_externo") {
      tocar(0, false);
    }
    return;
  }
  if (t == "estado") {
    comodos.clear();
    for (JsonObjectConst o : m["comodos"].as<JsonArrayConst>()) {
      ComodoUi c;
      ler(o, c);
      comodos.push_back({c.id, c.nome, c.ordem, c.sensor_id});
    }
    std::map<std::string, Aparelho> novos;
    for (JsonObjectConst o : m["aparelhos"].as<JsonArrayConst>()) {
      Aparelho a;
      if (ler(o, a)) novos[a.id] = std::move(a);
    }
    std::vector<Aparelho> v;
    for (JsonVariantConst x : m["ids"].as<JsonArrayConst>()) {
      std::string k = x | "";
      auto it = novos.find(k);
      if (it != novos.end()) v.push_back(std::move(it->second));
      else if (Aparelho* a = achar(k)) v.push_back(*a);
    }
    aparelhos = std::move(v);
    ler(m["campainha"].as<JsonObjectConst>(), camp_remota);
    ler(m["conexao"].as<JsonObjectConst>(), con_remota);
    ler(m["clima"].as<JsonObjectConst>(), clima_remoto);
    avisos_remotos.clear();
    for (JsonObjectConst o : m["avisos"].as<JsonArrayConst>()) {
      Aviso a;
      if (ler(o, a)) avisos_remotos.push_back(std::move(a));
    }
    tem_espelho = true;
  } else if (t == "toque") {
    camp.tocar(agora(), m["quando"] | (int64_t)0, m["teste"] | false, m["id"] | "", !(m["de_novo"] | false));
  } else if (t == "silenciar") {
    camp.silenciar(m["id"] | "");
  } else if (t == "visto") {
    camp.ver(m["id"] | "");
  } else if (t == "foto") {
    int e = m["estado"] | 0, r = m["motivo"] | 0;
    if (e >= 0 && e <= (int)EstadoFoto::Indisponivel && r >= 0 && r <= (int)MotivoSemFoto::Limite)
      por_foto(m["id"] | "", (EstadoFoto)e, (MotivoSemFoto)r);
  } else if (t == "foto_inicio") {
    size_t n = m["tam"] | 0;
    chegada.reset();
    if (n > 0 && n <= kFotoMaxBytes) {
      chegada = Chegada{};
      chegada->toque = m["id"] | "";
      chegada->total = n;
      chegada->jpeg.reserve(n);
    }
  } else if (t == "foto_parte") {
    std::vector<uint8_t> b;
    if (!chegada || chegada->toque != (m["id"] | "") || (m["pos"] | (size_t)0) != chegada->jpeg.size() ||
        !de_base64(m["d"] | "", b) || chegada->jpeg.size() + b.size() > chegada->total) {
      chegada.reset();
      return;
    }
    chegada->jpeg.insert(chegada->jpeg.end(), b.begin(), b.end());
  } else if (t == "foto_fim") {
    std::string x = m["id"] | "";
    if (chegada && chegada->toque == x && chegada->jpeg.size() == chegada->total) {
      auto j = std::move(chegada->jpeg);
      chegada.reset();
      abrir_foto(x, std::move(j));
    } else {
      chegada.reset();
      por_foto(x, EstadoFoto::Indisponivel, MotivoSemFoto::ErroBaixar);
    }
  }
}

void Nucleo::Interno::assumir(bool sim) {
  sujo = true;
  lan_ultimo.clear();
  lan_resto = 0;
  if (sim) {
    for (auto& a : aparelhos)
      for (auto& c : a.controles) { c.fase = FaseComando::Ocioso; c.desejado.reset(); }
    quer_sync = true;
  } else {
    cmd.esquecer();
    captura.cancelar();
    grupo.reset();
    fila_sync.clear();
  }
  aplicar_config();
}
}  // namespace casa
