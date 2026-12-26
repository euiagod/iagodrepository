#include "mundo_falso.h"
using namespace casa;

namespace {
std::string texto(const JsonDocument& d) { std::string s; serializeJson(d, s); return s; }
}

PainelFalso::PainelFalso(OpcoesPainel o)
    : nuvem({[this] { return t; }, [this] { return epoch_ms(); }, [this] { return cofre["chave"]; },
             [this](RespostaHttp r) { n_->ao_http(std::move(r)); }, [this](SituacaoWs s, int c) { n_->ao_ws(s, c); },
             [this](const std::string& s) { n_->ao_ws_texto(s); }}),
      op_(std::move(o)), x_(op_.semente * 2654435761u | 1) {
  tela_.d = this;
  nuvem.montar_casa("padrao", {});
  if (op_.configurado) semear();
  reiniciar();
}

void PainelFalso::semear() {  // o que uma instalação já feita teria no cofre
  cofre.clear();
  cofre["wifi_ssid"] = "Casa falsa";
  cofre["wifi_senha"] = kSenhaFalsa;
  if (op_.papel != "secundario") cofre["chave"] = kChaveFalsa;
  JsonDocument p;
  p["id"] = op_.id; p["nome"] = op_.nome; p["pede_foto"] = op_.pede_foto; p["comodo"] = "c1";
  p["papel"] = op_.papel == "principal" ? 1 : op_.papel == "secundario" ? 2 : 0;
  cofre["painel"] = texto(p);
  if (op_.papel != "sozinho") {  // um par já feito entre p1 (principal) e p2
    JsonDocument q;
    bool sec = op_.papel == "secundario";
    JsonObject x = q[sec ? "servidores" : "clientes"].add<JsonObject>();
    x["id"] = sec ? "p1" : "p2"; x["nome"] = sec ? "Painel da sala" : "Painel da cozinha"; x["reserva"] = false;
    x["k"] = "AAECAwQFBgcICQoLDA0ODxAREhMUFRYXGBkaGxwdHh8=";
    cofre["pares"] = texto(q);
  }
  if (op_.papel == "secundario") return;
  JsonDocument c;
  JsonArray cs = c["comodos"].to<JsonArray>();
  std::map<std::string, std::string> ids;
  for (auto& nome : nuvem.comodos) {
    JsonObject o = cs.add<JsonObject>();
    ids[nome] = "c" + std::to_string(cs.size());
    o["id"] = ids[nome]; o["n"] = nome;
  }
  for (auto& a : nuvem.aps) {
    JsonObject o = c["org"]["tuya:" + a.id].to<JsonObject>();
    if (!a.comodo.empty()) o["c"] = ids[a.comodo];
    if (a.cat == "cz") o["i"] = "tomada";
    if (a.id == "falso-espelho") o["o"] = true;
  }
  cofre["casa"] = texto(c);
  if (nuvem.aps.empty()) return;
  JsonDocument b;
  b["id"] = "tuya:falso-campainha"; b["foto"] = true; b["foto_em"] = 1798300000000;
  b["regra"]["ap"] = "tuya:falso-campainha"; b["regra"]["cod"] = "toque_falso"; b["regra"]["cmp"] = (int)Comparacao::QualquerMudanca;
  cofre["campainha"] = texto(b);
}

void PainelFalso::reiniciar() {
  nuvem.desligar();
  brilho = -1;
  tocando = portal_aberto = servindo = false;
  wifi_em_ = -1;
  n_ = std::make_unique<Nucleo>(Portas{nuvem, nuvem, *this, *this, *this, tela_, jpeg_, *this, *this, *this});
  for (auto* f : fontes) n_->acrescentar_fonte(*f);
  n_->iniciar();
}
void PainelFalso::casa_nova(const std::string& nome, JsonVariantConst nomes) {
  nuvem.montar_casa(nome, nomes);
  semear();
  reiniciar();
}

void PainelFalso::conectar(const std::string&, const std::string&) { wifi_em_ = t + 800; }

void PainelFalso::passo(Ms q) {
  t += q;
  if (!ligado) return;
  if (wifi_em_ >= 0 && t >= wifi_em_) {
    wifi_em_ = -1;
    n_->ao_wifi(senha_wifi_errada ? ResultadoWifi::SenhaErrada : wifi ? ResultadoWifi::Conectou : ResultadoWifi::Caiu);
  }
  nuvem.passo();
  n_->passo();
}
void PainelFalso::avancar(Ms total, Ms de) {
  for (Ms f = t + total; t < f;) passo(std::min(de, f - t));
}

bool PainelFalso::cenario(const std::string& j) {
  JsonDocument d;
  return !deserializeJson(d, j) && cenario(d.as<JsonObjectConst>());
}
bool PainelFalso::cenario(JsonObjectConst c) {
  std::string x = c["tipo"] | "";
  if (x == "casa") {
    std::string n = c["nome"] | "";
    if (n != "padrao" && n != "vazia" && n != "grande" && n != "estranha" && n != "sensores") return false;
    casa_nova(n, c["nomes"]);
    return true;
  }
  if (x == "rede") {
    if (c["wifi"].is<bool>() && c["wifi"].as<bool>() != wifi) {
      wifi = c["wifi"];
      nuvem.wifi(wifi);
      if (!wifi && ligado) n_->ao_wifi(ResultadoWifi::Caiu);
    }
    return nuvem.cenario(c);
  }
  if (x == "hora") { hora_conhecida = c["conhecida"] | true; if (c["epoch_ms"].is<int64_t>()) base_epoch = c["epoch_ms"].as<int64_t>() - t; return true; }
  if (x == "chave") {
    std::string s = c["situacao"] | "";
    if (s == "sem_chave" || s == "regiao_desconhecida") {
      cofre["chave"] = s == "sem_chave" ? "" : "sk-ZZchavefalsa0MARCADA0nao0vaze";
      reiniciar();
      return true;
    }
    if (s == "valida" && cofre["chave"] != kChaveFalsa && op_.papel != "secundario") { cofre["chave"] = kChaveFalsa; reiniciar(); }
    return nuvem.cenario(c);
  }
  if (x == "painel") {
    bool l = c["ligado"] | true;
    if (l == ligado) return true;
    ligado = l;
    if (l) reiniciar(); else { nuvem.desligar(); tocando = false; }
    return true;
  }
  if (x == "portal_enviar") {
    std::string r = c["resultado"] | "ok";
    DadosPortal d{"Casa falsa", kSenhaFalsa, r == "regiao_desconhecida" ? "sk-ZZfalsa00" : kChaveFalsa, c["codigo"] | "", c["nome"] | "", c["cidade"] | ""};
    senha_wifi_errada = r == "senha_wifi_errada";
    JsonDocument k;
    k["tipo"] = "chave";
    k["situacao"] = r == "chave_recusada" ? "invalida" : "valida";
    nuvem.cenario(k.as<JsonObjectConst>());
    n_->ao_portal(d);
    return true;
  }
  if (x == "cofre") { if (c["cheio"] | true) cofre_recusa = [](const std::string&) { return true; }; else cofre_recusa = nullptr; return true; }
  if (x == "avancar") { avancar(c["ms"] | 0); return true; }
  return nuvem.cenario(c);
}

void PainelFalso::trocar(std::vector<PainelFalso*> ps) {
  for (auto* a : ps) {
    std::deque<Quadro> q;
    q.swap(a->lan_saida);
    for (auto& f : q)
      for (auto* b : ps) {
        if (a == b || !a->ligado || !b->ligado || !a->wifi || !b->wifi) continue;
        if (f.para == b->id() || (f.para == "*" && b->servindo)) b->n_->ao_lan(f.de, f.texto);
      }
    std::deque<std::string> n;
    n.swap(a->nuvem.saida);
    for (auto& s : n) for (auto* b : ps) if (a != b) b->nuvem.entrar(s);
  }
}
