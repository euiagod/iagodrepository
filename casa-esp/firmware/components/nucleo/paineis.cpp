#include "paineis.h"
#include <algorithm>
#include "registro.h"
#include "texto.h"

namespace casa {
using namespace tempos;
namespace {
std::string texto(const JsonDocument& d) {
  std::string s;
  serializeJson(d, s);
  return s;
}
std::string b64(const std::string& s) { return base64((const uint8_t*)s.data(), s.size()); }
std::string deb64(const char* s) {
  std::vector<uint8_t> v;
  if (!s || !de_base64(s, v)) return "";
  return std::string(v.begin(), v.end());
}
void por_par(JsonObject o, const Paineis::Par& p) {
  o["id"] = p.id;
  o["nome"] = p.nome;
  o["k"] = b64(p.chave);
  o["reserva"] = p.reserva;
}
bool ler_par(JsonObjectConst o, Paineis::Par& p) {
  p.id = o["id"] | "";
  p.nome = limpar_nome(o["nome"] | "", 30);
  p.chave = deb64(o["k"]);
  p.reserva = o["reserva"] | false;
  return !p.id.empty() && p.id.size() <= 32 && p.chave.size() == 32;
}
constexpr Ms kVivo = kSemPrincipal;
}  // namespace

Paineis::Paineis(ILan& l, IRelogio& r, IAleatorio& a, Ganchos g) : l_(l), r_(r), a_(a), g_(std::move(g)) {}

void Paineis::iniciar(const std::string& id, Papel p) {
  id_ = id;
  papel_ = p;
  perdeu_em_ = r_.agora();
}
void Paineis::carregar(JsonObjectConst o) {
  clientes_.clear();
  servidores_.clear();
  Par p;
  for (JsonObjectConst x : o["clientes"].as<JsonArrayConst>()) if (ler_par(x, p)) clientes_.push_back(p);
  for (JsonObjectConst x : o["servidores"].as<JsonArrayConst>()) if (ler_par(x, p)) servidores_.push_back(p);
  sou_reserva_ = o["sou_reserva"] | false;
}
void Paineis::guardar(JsonObject o) const {
  JsonArray c = o["clientes"].to<JsonArray>();
  for (auto& p : clientes_) por_par(c.add<JsonObject>(), p);
  JsonArray s = o["servidores"].to<JsonArray>();
  for (auto& p : servidores_) por_par(s.add<JsonObject>(), p);
  o["sou_reserva"] = sou_reserva_;
}
std::string Paineis::sortear() {
  uint8_t b[16];
  a_.preencher(b, 16);
  return base64(b, 16);
}
Paineis::Par* Paineis::cliente(const std::string& id) {
  for (auto& p : clientes_) if (p.id == id) return &p;
  return nullptr;
}

void Paineis::papel(Papel p) {
  if (p == papel_) return;
  papel_ = p;
  if (p == Papel::Secundario) { clientes_.clear(); lig_.clear(); codigo_.clear(); }
  else { servidores_.clear(); sub_.clear(); atual_.clear(); sou_reserva_ = assumiu_ = false; }
  perdeu_em_ = r_.agora();
  ajustar_transporte();
}
void Paineis::ao_rede(bool c) {
  if (c == rede_) return;
  rede_ = c;
  rede_desde_ = r_.agora();
  if (!c) {
    lig_.clear();
    for (auto& [id, s] : sub_) s = {};
    if (!atual_.empty()) { atual_.clear(); perdeu_em_ = r_.agora(); g_.servidor_mudou(); }
  }
  ajustar_transporte();
}
void Paineis::ajustar_transporte() {
  l_.servir(rede_ && serve(), id_);
  std::vector<std::string> v;
  if (rede_) {
    if (!codigo_digitado_.empty()) v.push_back("*");
    else if (papel_ == Papel::Secundario) for (auto& p : servidores_) v.push_back(p.id);
  }
  l_.seguir(v);
}

// ---------------------------------------------------------------- principal
std::string Paineis::mostrar_codigo() {
  if (papel_ == Papel::Secundario) return "";
  if (papel_ == Papel::Sozinho) papel(Papel::Principal);
  codigo_ = novo_codigo(a_);
  codigo_ate_ = r_.agora() + kCodigoVale;
  ajustar_transporte();
  g_.salvar();
  return codigo_;
}
bool Paineis::definir_reserva(const std::string& id, bool sim) {
  Par* p = cliente(id);
  if (!p) return false;
  for (auto& x : clientes_) x.reserva = sim && x.id == id;
  g_.salvar();
  reenviar_reserva();
  return true;
}
bool Paineis::remover(const std::string& id) {
  if (!cliente(id)) return false;
  JsonDocument d;
  d["t"] = "removido";
  enviar_a(id, d);
  lig_.erase(id);
  for (size_t i = 0; i < clientes_.size(); ++i)
    if (clientes_[i].id == id) { clientes_.erase(clientes_.begin() + i); break; }
  if (clientes_.empty() && codigo_.empty()) papel(Papel::Sozinho);
  g_.salvar();
  reenviar_reserva();
  return true;
}
void Paineis::por_papel_do_cliente(const std::string& id) {
  Par* eu = cliente(id);
  if (!eu) return;
  Par* res = nullptr;
  for (auto& x : clientes_) if (x.reserva) res = &x;
  JsonDocument d;
  d["t"] = "reserva";
  d["ativa"] = eu->reserva;
  JsonArray o = d["outros"].to<JsonArray>();
  // A reserva e cada secundário dividem uma chave derivada das chaves que só o
  // principal conhece; ninguém recebe a chave de ninguém com o principal.
  auto comum = [](const Par& a, const Par& r) {
    return lan::derivar(a.chave + r.chave, "reserva|" + a.id + "|" + r.id);
  };
  if (eu->reserva) {
    for (auto& x : clientes_) {
      if (x.id == id) continue;
      Par p = x;
      p.chave = comum(x, *eu);
      p.reserva = false;
      por_par(o.add<JsonObject>(), p);
    }
    g_.por_reserva(d.as<JsonObject>());
  } else if (res) {
    Par p = *res;
    p.chave = comum(*eu, *res);
    por_par(d["servidor_reserva"].to<JsonObject>(), p);
  }
  enviar_a(id, d);
}
void Paineis::reenviar_reserva() {
  if (papel_ != Papel::Principal) return;
  for (auto& id : ids_ligados()) por_papel_do_cliente(id);
}

bool Paineis::enviar_a(const std::string& id, const JsonDocument& d) {
  auto it = lig_.find(id);
  if (it == lig_.end() || !it->second.sessao.aberta()) return false;
  l_.enviar(it->second.endereco, it->second.sessao.cifrar(texto(d)));
  return true;
}
void Paineis::a_todos(const JsonDocument& d) {
  std::string t = texto(d);
  for (auto& [id, l] : lig_)
    if (l.sessao.aberta() && !l.pareando) l_.enviar(l.endereco, l.sessao.cifrar(t));
}
std::vector<std::string> Paineis::ids_ligados() const {
  std::vector<std::string> v;
  for (auto& [id, l] : lig_) if (l.sessao.aberta() && !l.pareando && r_.agora() - l.visto < kVivo) v.push_back(id);
  return v;
}
size_t Paineis::clientes_ligados() const { return ids_ligados().size(); }
std::vector<PainelRemotoUi> Paineis::lista() const {
  std::vector<PainelRemotoUi> v;
  if (papel_ == Papel::Secundario) {
    for (size_t i = 0; i < servidores_.size(); ++i) {
      auto it = sub_.find(servidores_[i].id);
      bool lig = it != sub_.end() && it->second.sessao.aberta() && r_.agora() - it->second.visto < kVivo;
      v.push_back({servidores_[i].id, servidores_[i].nome, i ? Papel::Secundario : Papel::Principal, lig, i > 0});
    }
  } else {
    auto on = ids_ligados();
    for (auto& p : clientes_)
      v.push_back({p.id, p.nome, Papel::Secundario, std::find(on.begin(), on.end(), p.id) != on.end(), p.reserva});
  }
  return v;
}

void Paineis::ao_ola(const std::string& end, const lan::Ola& o) {
  if (!serve() || o.de == id_) return;
  std::string ikm;
  if (o.pareando) {
    if (papel_ != Papel::Principal || codigo_.empty()) return;
    ikm = codigo_;
  } else {
    Par* p = cliente(o.de);
    if (!p) return;
    ikm = p->chave;
  }
  if (lig_.size() > 8 && !lig_.count(o.de)) return;
  if (!lig_.count(o.de)) lig_[o.de].visto = r_.agora();
  Ligacao& l = lig_[o.de];
  std::string n = sortear();
  // A sessão antiga vale até a nova provar que conhece a chave: um "olá" forjado não derruba ninguém.
  if (!l.nova.abrir(ikm, o.de, id_, o.sorteio, n, false)) return;
  l.nova_pareando = o.pareando;
  l.nova_endereco = end;
  l_.enviar(end, lan::escrever({true, o.pareando, id_, n}));
}

void Paineis::do_cliente(const std::string& id, Ligacao& l, const std::string& t) {
  JsonDocument d;
  if (deserializeJson(d, t)) return;
  std::string tipo = d["t"] | "";
  l.visto = r_.agora();
  if (l.pareando) {
    if (tipo == "pronto") {
      Par p;
      p.id = id;
      p.nome = limpar_nome(d["nome"] | "", 30);
      uint8_t k[32];
      a_.preencher(k, 32);
      p.chave.assign((char*)k, 32);
      if (Par* velho = cliente(id)) *velho = p;
      else if (clientes_.size() < 6) clientes_.push_back(p);
      else return;
      g_.salvar();
      JsonDocument r;
      r["t"] = "chave";
      Par eu{id_, g_.meu_nome(), p.chave, false};
      por_par(r["par"].to<JsonObject>(), eu);
      l_.enviar(l.endereco, l.sessao.cifrar(texto(r)));
    } else if (tipo == "chave_ok") {
      codigo_.clear();
      lig_.erase(id);
      g_.salvar();
    }
    return;
  }
  if (tipo == "pronto") {
    if (Par* p = cliente(id)) {
      std::string n = limpar_nome(d["nome"] | "", 30);
      if (!n.empty() && n != p->nome) { p->nome = n; g_.salvar(); }
    }
    JsonDocument p;
    p["t"] = "pulso";
    p["ok"] = g_.validado();
    enviar_a(id, p);
    if (papel_ == Papel::Principal) por_papel_do_cliente(id);
    g_.cliente_chegou(id);
    return;
  }
  if (tipo == "pulso") return;
  g_.mensagem(id, d.as<JsonObjectConst>());
}

// ---------------------------------------------------------------- secundário
void Paineis::parear(const std::string& c) {
  codigo_digitado_ = c;
  parear_ate_ = r_.agora() + 30000;
  sub_.erase("*");
  ajustar_transporte();
}
void Paineis::mandar_ola(const std::string& id, Subida& s, bool p) {
  s.sorteio = sortear();
  s.ola_em = r_.agora();
  l_.enviar(id, lan::escrever({false, p, id_, s.sorteio}));
}
void Paineis::ao_ola_ok(const lan::Ola& o) {
  std::string ikm;
  Subida* s;
  if (o.pareando) {
    if (codigo_digitado_.empty()) return;
    s = &sub_["*"];
    ikm = codigo_digitado_;
    par_id_ = o.de;
  } else {
    auto it = sub_.find(o.de);
    if (it == sub_.end()) return;
    s = &it->second;
    for (auto& p : servidores_) if (p.id == o.de) ikm = p.chave;
  }
  if (ikm.empty() || s->sessao.aberta() || s->sorteio.empty()) return;
  if (!s->sessao.abrir(ikm, id_, o.de, s->sorteio, o.sorteio, true)) return;
  s->sorteio.clear();
  s->visto = r_.agora();
  JsonDocument d;
  d["t"] = "pronto";
  d["nome"] = g_.meu_nome();
  l_.enviar(o.de, s->sessao.cifrar(texto(d)));
}
void Paineis::do_servidor(const std::string& id, const std::string& t) {
  JsonDocument d;
  if (deserializeJson(d, t)) return;
  std::string tipo = d["t"] | "";
  if (id == "*") {
    Par p;
    if (tipo != "chave" || !ler_par(d["par"], p)) return;
    JsonDocument r;
    r["t"] = "chave_ok";
    l_.enviar(p.id, sub_["*"].sessao.cifrar(texto(r)));
    sub_.clear();
    codigo_digitado_.clear();
    papel(Papel::Secundario);
    servidores_.assign(1, p);
    ajustar_transporte();
    g_.salvar();
    g_.pareou(true);
    return;
  }
  Subida& s = sub_[id];
  s.visto = r_.agora();
  bool principal = !servidores_.empty() && servidores_[0].id == id;
  if (tipo == "pulso") { s.validado = d["ok"] | false; escolher_servidor(); return; }
  if (tipo == "tchau") { s = {}; s.ola_em = r_.agora(); escolher_servidor(); return; }
  if (tipo == "removido" && principal) {
    servidores_.clear();
    sub_.clear();
    atual_.clear();
    if (sou_reserva_) { JsonDocument v; g_.ler_reserva(v.to<JsonObject>()); }
    sou_reserva_ = false;
    if (assumiu_) { assumiu_ = false; g_.assumir(false); }
    ajustar_transporte();
    g_.salvar();
    g_.removido();
    return;
  }
  if (tipo == "reserva" && principal) {
    bool ativa = d["ativa"] | false;
    if (ativa || sou_reserva_) g_.ler_reserva(d.as<JsonObjectConst>());
    sou_reserva_ = ativa;
    clientes_.clear();
    Par p;
    if (ativa) for (JsonObjectConst x : d["outros"].as<JsonArrayConst>()) if (ler_par(x, p)) clientes_.push_back(p);
    servidores_.resize(1);
    if (ler_par(d["servidor_reserva"], p)) servidores_.push_back(p);
    ajustar_transporte();
    g_.salvar();
    return;
  }
  if (id == atual_) g_.mensagem(id, d.as<JsonObjectConst>());
}

void Paineis::escolher_servidor() {
  Ms agora = r_.agora();
  std::string novo;
  auto vivo = [&](const std::string& id) {
    auto it = sub_.find(id);
    return it != sub_.end() && it->second.sessao.aberta() && agora - it->second.visto < kVivo;
  };
  if (!servidores_.empty()) {
    const std::string& p = servidores_[0].id;
    bool p_ok = vivo(p);
    bool r_ok = servidores_.size() > 1 && vivo(servidores_[1].id);
    if (assumiu_) {
      if (p_ok && sub_[p].validado) {  // o principal voltou de verdade
        assumiu_ = false;
        JsonDocument t;
        t["t"] = "tchau";
        a_todos(t);
        lig_.clear();
        g_.assumir(false);
        ajustar_transporte();
        novo = p;
      }
    } else if (p_ok && (sub_[p].validado || !r_ok || atual_ == p)) novo = p;
    else if (r_ok) novo = servidores_[1].id;
  }
  if (novo == atual_) return;
  std::string velho = atual_;
  atual_ = novo;
  if (novo.empty()) {
    auto it = sub_.find(velho);
    perdeu_em_ = it != sub_.end() && it->second.visto > 0 ? it->second.visto : agora;
  } else {
    // Pede o retrato completo a quem passou a mandar.
    JsonDocument d;
    d["t"] = "pronto";
    d["nome"] = g_.meu_nome();
    ao_servidor(d);
  }
  g_.servidor_mudou();
}
Ms Paineis::sem_servidor_ha() const { return atual_.empty() ? r_.agora() - perdeu_em_ : 0; }
bool Paineis::ao_servidor(const JsonDocument& d) {
  if (atual_.empty()) return false;
  Subida& s = sub_[atual_];
  if (!s.sessao.aberta()) return false;
  l_.enviar(atual_, s.sessao.cifrar(texto(d)));
  return true;
}

// ---------------------------------------------------------------- comum
void Paineis::ao_lan(const std::string& end, const std::string& q) {
  if (!lan::eh_cifrado(q)) {
    lan::Ola o;
    if (!lan::ler(q, o)) { ++recusadas_; return; }
    if (o.resposta) ao_ola_ok(o); else ao_ola(end, o);
    return;
  }
  std::string t;
  for (auto& [id, l] : lig_) {
    std::string de = id;
    if (l.nova.aberta() && l.nova_endereco == end && l.nova.decifrar(q, t)) {
      l.sessao = l.nova;
      l.endereco = end;
      l.nova.fechar();
      l.pareando = l.nova_pareando;
      do_cliente(de, l, t);
      return;
    }
    if (l.endereco == end && l.sessao.decifrar(q, t)) { do_cliente(de, l, t); return; }
  }
  for (auto& [id, s] : sub_) {
    if (id != end && !(id == "*" && end == par_id_)) continue;
    std::string de = id;
    if (s.sessao.decifrar(q, t)) { do_servidor(de, t); return; }
  }
  ++recusadas_;
}

void Paineis::passo() {
  if (!rede_) return;
  Ms agora = r_.agora();
  if (!codigo_.empty() && agora >= codigo_ate_) {
    codigo_.clear();
    if (clientes_.empty()) papel(Papel::Sozinho);
    g_.salvar();
  }
  if (!codigo_digitado_.empty()) {
    if (agora >= parear_ate_) {
      codigo_digitado_.clear();
      sub_.erase("*");
      ajustar_transporte();
      g_.pareou(false);
    } else {
      Subida& s = sub_["*"];
      if (agora - s.ola_em >= 3000) { s.sessao.fechar(); mandar_ola("*", s, true); }
    }
    return;
  }
  bool pulso = agora - pulso_em_ >= kPulso;
  if (pulso) pulso_em_ = agora;
  if (papel_ == Papel::Secundario) {
    for (size_t i = 0; i < servidores_.size(); ++i) {
      const std::string& id = servidores_[i].id;
      // A reserva só é procurada quando o principal some.
      if (i > 0 && atual_ == servidores_[0].id) { sub_.erase(id); continue; }
      Subida& s = sub_[id];
      // Três pulsos perdidos: refazer a sessão, sem ainda dar o servidor por morto.
      if (s.sessao.aberta() && agora - s.visto >= 3 * kPulso && agora - s.ola_em >= kPulso) {
        Ms visto = s.visto;
        s.sessao.fechar();
        mandar_ola(id, s, false);
        s.visto = visto;
      } else if (!s.sessao.aberta() && agora - s.ola_em >= kPulso) {
        Ms visto = s.visto;
        mandar_ola(id, s, false);
        s.visto = visto;
      }
    }
    if (pulso && !atual_.empty()) {
      JsonDocument d;
      d["t"] = "pulso";
      ao_servidor(d);
    }
    // "atual" só cai após 30 s de silêncio, mesmo refazendo a sessão.
    if (!atual_.empty() && agora - sub_[atual_].visto >= kVivo) escolher_servidor();
    else if (atual_.empty()) escolher_servidor();
    if (sou_reserva_ && !assumiu_ && !servidores_.empty() &&
        agora - std::max(sub_[servidores_[0].id].visto, rede_desde_) >= kSemPrincipal) {
      assumiu_ = true;
      registrar("Principal ausente: assumindo como reserva");
      ajustar_transporte();
      g_.assumir(true);
    }
  }
  if (serve() && pulso) {
    for (auto it = lig_.begin(); it != lig_.end();) it = agora - it->second.visto > 2 * kSemPrincipal ? lig_.erase(it) : std::next(it);
    JsonDocument d;
    d["t"] = "pulso";
    d["ok"] = g_.validado();
    a_todos(d);
  }
}
}  // namespace casa
