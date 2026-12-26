#include "conexao.h"
#include <algorithm>
#include "registro.h"

namespace casa {
using namespace tempos;
using tuya::Falha;

Conexao::Conexao(IRelogio& r, IAleatorio& a, Acoes x)
    : r_(r), x_(std::move(x)), recuo_wifi_(a, 2000), recuo_rest_(a, 2000), recuo_ws_(a), recuo_lista_(a, 2000, kListaRecuoMax) {}

void Conexao::configurar(Config c) {
  bool antes = nuvem();
  if (cfg_ == Config::Falta && c != Config::Falta) {
    wifi_desde_ = r_.agora();
    wifi_prox_ = 0;
    wifi_falhou_ = false;
  }
  cfg_ = c;
  if (antes && !nuvem()) { largar_ws(); validado_ = false; lista_prox_ = -1; }
  if (!antes && nuvem()) nuvem_nova();
}
void Conexao::nuvem_nova() {
  largar_ws();
  validado_ = sem_internet_ = chave_ruim_ = ws_fatal_ = comprovado_ = conferido_ = ja_foi_ = false;
  falhas_ = suspeitas_ = limites_ = 0;
  confere_de_ = confere_passo_ = 0;
  limitado_ate_ = 0;
  ws_prox_ = 0;
  ws_caiu_ = wifi_ok_em_ = r_.agora();
  recuo_rest_.zerar();
  recuo_ws_.zerar();
  recuo_lista_.zerar();
  lista_prox_ = -1;
}

void Conexao::agendar_lista(Ms q) {
  if (lista_prox_ < 0 || q < lista_prox_) lista_prox_ = q;
}

void Conexao::largar_ws() {
  if (ws_ == Ws::Fechado) return;
  ws_ = Ws::Fechado;
  x_.fechar_ws();
  Ms agora = r_.agora();
  ws_caiu_ = agora;
  if (comprovado_) { comprovado_ = false; caiu_epoch_ = r_.epoch_ms(); caiu_ms_ = agora; }
}

void Conexao::ao_wifi(bool c) {
  Ms agora = r_.agora();
  if (c) {
    if (wifi_) return;
    wifi_ = true;
    wifi_falhou_ = false;
    wifi_ok_em_ = agora;
    recuo_wifi_.zerar();
    recuo_rest_.zerar();
    recuo_ws_.zerar();
    recuo_lista_.zerar();
    ws_prox_ = 0;
    falhas_ = 0;
    if (validado_ || sem_internet_) agendar_lista(agora);
  } else {
    if (wifi_) { wifi_desde_ = agora; largar_ws(); wifi_prox_ = agora + 500; }
    else if (cfg_ != Config::Falta) wifi_prox_ = agora + recuo_wifi_.proximo();
    wifi_ = false;
    lista_voando_ = false;
  }
}

void Conexao::ao_resposta(const tuya::Envelope& e) {
  Ms agora = r_.agora();
  switch (e.falha) {
    case Falha::NaoSaiu: return;
    case Falha::Rede:
      ++falhas_;
      if (falhas_ >= 3 && !sem_internet_) {
        sem_internet_ = true;
        recuo_rest_.zerar();
        largar_ws();
      }
      agendar_lista(agora + recuo_rest_.proximo());
      return;
    case Falha::Limite: {
      Ms piso = std::min(kLimiteDobraAte, kLimiteMin << std::min(limites_++, 10));
      Ms pedido = e.retry_after_s >= 0 ? e.retry_after_s * 1000LL : kLimitePadrao;
      limitado_ate_ = agora + std::min(kLimiteMax, std::max(piso, pedido));
      falhas_ = 0;
      sem_internet_ = false;
      if (!validado_) lista_prox_ = limitado_ate_;
      return;
    }
    case Falha::Chave:
      falhas_ = 0;
      sem_internet_ = false;
      if (++suspeitas_ >= 2) {
        if (!chave_ruim_) registrar("A Tuya recusou a chave (1010) duas vezes");
        chave_ruim_ = true;
        validado_ = false;
        largar_ws();
        lista_prox_ = agora + kChaveInvalidaTenta;
      } else {
        lista_prox_ = agora + kReconfere1010;
      }
      return;
    default: break;
  }
  // Houve resposta do servidor: a internet funciona e a chave foi lida.
  falhas_ = 0;
  sem_internet_ = false;
  recuo_rest_.zerar();
  if (e.falha == Falha::Nenhuma) {
    suspeitas_ = limites_ = 0;
    chave_ruim_ = false;
    ultimo_ok_ = agora;
  }
}

void Conexao::ao_lista(bool ok) {
  lista_voando_ = false;
  if (!ok) {
    if (lista_prox_ < 0) agendar_lista(r_.agora() + recuo_lista_.proximo());
    return;
  }
  validado_ = true;
  conferido_ = true;
  lista_prox_ = -1;
  recuo_rest_.zerar();
  recuo_lista_.zerar();
}

void Conexao::ao_ws_abriu() {
  if (ws_ != Ws::Abrindo) return;
  ws_ = Ws::Aberto;
  ws_desde_ = r_.agora();
  voltou_epoch_ = r_.epoch_ms();
  if (ja_foi_) x_.reconectou();
}
void Conexao::provar() {
  if (comprovado_ || ws_ != Ws::Aberto) return;
  comprovado_ = true;
  ws_fatal_ = false;
  if (ja_foi_ && ws_desde_ - caiu_ms_ >= kFicouSemMin) x_.ficou_sem(caiu_epoch_, voltou_epoch_);
  ja_foi_ = true;
}
void Conexao::ao_ws_evento() { provar(); }

void Conexao::ao_ws_fechou(int codigo) {
  if (ws_ == Ws::Fechado) return;
  Ms agora = r_.agora();
  registrar("Avisos ao vivo fechados, código %d", codigo);
  bool perdeu = comprovado_;
  // Só uma conexão que durou zera a espera: abrir, receber um aviso e cair não prova nada.
  if (ws_ == Ws::Aberto && agora - ws_desde_ >= kWsComprovado) { recuo_ws_.zerar(); confere_de_ = confere_passo_ = 0; }
  ws_ = Ws::Fechado;
  if (perdeu) {
    comprovado_ = false;
    caiu_epoch_ = r_.epoch_ms();
    caiu_ms_ = agora;
  }
  // Fechou o que nunca foi comprovado: a "queda" continua sendo a antiga.
  if (perdeu || ws_caiu_ == 0) ws_caiu_ = agora;
  if (tuya::fechamento_fatal(codigo)) {
    ws_fatal_ = true;
    ws_prox_ = agora + kWsFatalTenta;
    agendar_lista(agora + 200);  // é a chave ou é outra coisa?
    return;
  }
  ws_prox_ = agora + recuo_ws_.proximo();
  // Uma conferência por REST a cada queda; depois disso, só a cada 15 min.
  if (perdeu) conferido_ = false;
  if (!conferido_ || agora - ultimo_ok_ >= kPollSemTempoReal) {
    agendar_lista(agora + 1500);
  } else if (lista_prox_ < 0) {
    // Caiu sem ter firmado: pode ser a internet. Confere logo, e cada vez mais espaçado.
    Ms q = std::max(agora + 1500, confere_de_);
    agendar_lista(q);
    confere_passo_ = std::min(kPollSemTempoReal, confere_passo_ ? confere_passo_ * 2 : kConfereMin);
    confere_de_ = q + confere_passo_;
  }
}

void Conexao::tentar_de_novo() {
  Ms agora = r_.agora();
  if (!wifi_) { wifi_prox_ = agora; return; }
  if (!nuvem() || agora < limitado_ate_) return;
  suspeitas_ = 0;
  recuo_rest_.zerar();
  recuo_ws_.zerar();
  recuo_lista_.zerar();
  ws_prox_ = agora;
  lista_prox_ = agora;
}

void Conexao::passo() {
  Ms agora = r_.agora();
  if (cfg_ == Config::Falta) return;
  if (!wifi_) {
    if (agora - wifi_desde_ >= kWifiDemorado) wifi_falhou_ = true;
    if (agora >= wifi_prox_) {
      wifi_prox_ = agora + 25000;  // a porta avisa antes se falhar
      x_.conectar_wifi();
    }
    return;
  }
  if (!nuvem()) return;

  // Primeira validação: espera a hora (o TLS precisa dela). Sem hora após 30 s,
  // mostra "sem internet" e tenta mesmo assim; a porta HTTPS é quem confere.
  if (!validado_ && !chave_ruim_ && lista_prox_ < 0 && !lista_voando_) {
    if (r_.epoch_ms() > 0) lista_prox_ = agora;
    else if (agora - wifi_ok_em_ >= kHoraDemorada) { sem_internet_ = true; lista_prox_ = agora; }
  }
  if (validado_ && ws_ != Ws::Aberto && lista_prox_ < 0 && !lista_voando_ && agora - ultimo_ok_ >= kPollSemTempoReal &&
      agora - ws_caiu_ > kDesatualizadoApos)
    lista_prox_ = agora;

  if (lista_prox_ >= 0 && agora >= lista_prox_ && !lista_voando_ && agora >= limitado_ate_) {
    lista_prox_ = -1;
    lista_voando_ = true;
    x_.pedir_lista();
  }

  if (ws_ == Ws::Fechado && validado_ && !chave_ruim_ && !sem_internet_ && agora >= ws_prox_ && agora >= limitado_ate_) {
    ws_ = Ws::Abrindo;
    ws_desde_ = agora;
    x_.abrir_ws();
  } else if (ws_ == Ws::Abrindo && agora - ws_desde_ >= kWsAbrirLimite) {
    x_.fechar_ws();
    ao_ws_fechou(0);
  } else if (ws_ == Ws::Aberto && agora - ws_desde_ >= kWsComprovado) {
    provar();
  }
}

EstadoConexao Conexao::estado() const {
  using E = EstadoConexao;
  if (cfg_ == Config::Falta) return E::SemConfiguracao;
  if (cfg_ == Config::RegiaoRuim) return E::RegiaoDesconhecida;
  if (!wifi_) return wifi_falhou_ ? E::SemWifi : E::ConectandoWifi;
  if (cfg_ == Config::SoWifi) return E::Pronto;
  if (chave_ruim_) return E::ChaveInvalida;
  if (r_.agora() < limitado_ate_) return E::Limitado;
  if (sem_internet_) return E::SemInternet;
  if (!validado_) return r_.epoch_ms() > 0 ? E::Validando : E::AcertandoHora;
  return comprovado_ ? E::Pronto : E::SemTempoReal;
}
bool Conexao::conectando_avisos() const {
  // Discreto só enquanto não há motivo para achar que deu errado.
  return nuvem() && validado_ && !comprovado_ && !ws_fatal_ && !desatualizado();
}
Ms Conexao::sem_tempo_real_ha() const {
  if (comprovado_) return 0;
  if (ws_ == Ws::Aberto && !ws_fatal_) return 0;
  Ms d = r_.agora() - ws_caiu_;
  return d > 0 ? d : 1;
}
bool Conexao::desatualizado() const {
  if (cfg_ == Config::Falta) return false;
  if (!wifi_ || sem_internet_ || chave_ruim_) return true;
  if (!nuvem()) return false;
  return sem_tempo_real_ha() > kDesatualizadoApos;
}
bool Conexao::api_liberada() const {
  return nuvem() && wifi_ && validado_ && !chave_ruim_ && !sem_internet_ && suspeitas_ == 0 && r_.agora() >= limitado_ate_;
}
std::optional<int> Conexao::nova_tentativa_s() const {
  Ms alvo = -1, agora = r_.agora();
  EstadoConexao e = estado();
  if (e == EstadoConexao::SemWifi) alvo = wifi_prox_;
  else if (e == EstadoConexao::Limitado) alvo = limitado_ate_;
  else if (e == EstadoConexao::SemInternet && lista_prox_ >= 0) alvo = lista_prox_;
  if (alvo < 0) return std::nullopt;
  return (int)std::max<Ms>(0, (alvo - agora + 999) / 1000);
}
}  // namespace casa
