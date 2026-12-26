#include "comando.h"
#include "capacidades.h"

namespace casa {
using namespace tempos;

void Comandos::pintar(const Chave& k, const Item& i) {
  if (Controle* c = g_.achar(k.first, k.second)) {
    c->fase = i.fase;
    c->recem = false;
    bool pendente = i.fase == FaseComando::Enviando || i.fase == FaseComando::Aguardando;
    if (pendente) c->desejado = i.proximo ? *i.proximo : i.desejado;
    else c->desejado.reset();
  }
}

void Comandos::iniciar(Ms agora, const Chave& k, const Valor& v) {
  Item& i = p_[k];
  i = {};
  i.serie = ++serie_;
  i.desejado = v;
  pintar(k, i);
  uint32_t s = i.serie;
  g_.enviar(k.first, k.second, v, [this, k, s](Envio r) {
    auto it = p_.find(k);
    if (it == p_.end() || it->second.serie != s || it->second.fase != FaseComando::Enviando) return;
    Item& i = it->second;
    if (r == Envio::Recusado) { i.proximo.reset(); concluir(agora_, k, FaseComando::Falhou); return; }
    i.aceito_em = agora_;
    if (r == Envio::Aceito) {
      i.fase = FaseComando::Aguardando;
      pintar(k, i);
    } else {  // o comando pode ter chegado: conferir antes de dizer que falhou
      i.deu_erro = true;
      i.leituras = 1;
      reler(agora_, k);
    }
  });
  (void)agora;
}

void Comandos::pedir(Ms agora, const std::string& ap, const std::string& cod, const Valor& v) {
  agora_ = agora;
  Chave k{ap, cod};
  auto it = p_.find(k);
  if (it != p_.end() && (it->second.fase == FaseComando::Enviando || it->second.fase == FaseComando::Aguardando)) {
    it->second.proximo = v;
    pintar(k, it->second);
    return;
  }
  iniciar(agora, k, v);
}

void Comandos::reler(Ms agora, const Chave& k) {
  Item& i = p_[k];
  i.lendo = true;
  uint32_t s = i.serie;
  (void)agora;
  g_.reler(k.first, [this, k, s](bool ok) {
    auto it = p_.find(k);
    if (it == p_.end() || it->second.serie != s) return;  // já confirmado
    Item& i = it->second;
    if (i.fase != FaseComando::Enviando && i.fase != FaseComando::Aguardando) return;
    i.lendo = false;
    if (i.deu_erro) {
      if (!ok) g_.desatualizado(k.first);
      concluir(agora_, k, FaseComando::Falhou);
    } else if (i.leituras >= 2) {
      if (!ok) g_.desatualizado(k.first);
      concluir(agora_, k, FaseComando::SemConfirmacao);
    }
  });
}

void Comandos::ao_valor(Ms agora, const std::string& ap, const std::string& cod, const Valor& v) {
  agora_ = agora;
  Chave k{ap, cod};
  auto it = p_.find(k);
  if (it == p_.end()) return;
  Item& i = it->second;
  if (i.fase != FaseComando::Enviando && i.fase != FaseComando::Aguardando) return;
  if (mesmo_valor(g_.achar(ap, cod), v, i.desejado)) concluir(agora, k, FaseComando::Ocioso);
}

void Comandos::concluir(Ms agora, const Chave& k, FaseComando fim) {
  auto it = p_.find(k);
  if (it == p_.end()) return;
  Item i = it->second;
  Controle* c = g_.achar(k.first, k.second);
  if (i.proximo && c && c->confirmado != i.proximo) {  // vale o último toque
    iniciar(agora, k, *i.proximo);
    return;
  }
  // Se a pessoa já voltou atrás e o estado é o que ela quer, não há falha a mostrar.
  if (i.proximo) fim = FaseComando::Ocioso;
  if (fim == FaseComando::Ocioso) {
    p_.erase(it);
  } else {
    it->second.fase = fim;
    it->second.proximo.reset();
    it->second.limpar_em = agora + kFalhaVisivel;
  }
  if (c) { c->fase = fim; c->desejado.reset(); c->recem = fim == FaseComando::Ocioso; }
  if (fim == FaseComando::Ocioso) recentes_[k] = agora + kConfirmadoVisivel; else recentes_.erase(k);
  g_.terminou(k.first, k.second, fim == FaseComando::Ocioso);
}

void Comandos::passo(Ms agora) {
  agora_ = agora;
  for (auto it = recentes_.begin(); it != recentes_.end();) {
    if (agora < it->second) { ++it; continue; }
    if (Controle* c = g_.achar(it->first.first, it->first.second); c && c->recem) { c->recem = false; g_.mudou(); }
    it = recentes_.erase(it);
  }
  std::vector<Chave> chaves;
  for (auto& [k, i] : p_) chaves.push_back(k);
  for (auto& k : chaves) {
    auto it = p_.find(k);
    if (it == p_.end()) continue;
    Item& i = it->second;
    if (i.fase == FaseComando::Falhou || i.fase == FaseComando::SemConfirmacao) {
      if (agora < i.limpar_em) continue;
      if (Controle* c = g_.achar(k.first, k.second)) c->fase = FaseComando::Ocioso;
      p_.erase(it);
      g_.mudou();
      continue;
    }
    if (i.fase != FaseComando::Aguardando || i.deu_erro) continue;
    Ms d = agora - i.aceito_em;
    if (d >= kConfirmaLimite) { concluir(agora, k, FaseComando::SemConfirmacao); continue; }
    if (i.lendo) continue;
    if ((i.leituras == 0 && d >= kConfirma1) || (i.leituras == 1 && d >= kConfirma1 + kConfirma2)) {
      ++i.leituras;
      reler(agora, k);
    }
  }
}

bool Comandos::ocupado(const std::string& ap, const std::string& cod) const {
  auto it = p_.find({ap, cod});
  return it != p_.end() && (it->second.fase == FaseComando::Enviando || it->second.fase == FaseComando::Aguardando);
}
void Comandos::esquecer(const std::string& pre) {
  for (auto it = p_.begin(); it != p_.end();) {
    if (it->first.first.compare(0, pre.size(), pre)) { ++it; continue; }
    if (Controle* c = g_.achar(it->first.first, it->first.second)) { c->fase = FaseComando::Ocioso; c->desejado.reset(); }
    it = p_.erase(it);
  }
}
}  // namespace casa
