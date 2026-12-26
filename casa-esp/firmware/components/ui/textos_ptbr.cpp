#include "textos_ptbr.h"
#include "acoes.h"
#include <cstdio>

namespace ui::txt {
using namespace casa;
std::string trocar(std::string s, const char* k, const std::string& v) {
  size_t i = s.find(k);
  if (i != std::string::npos) s.replace(i, std::char_traits<char>::length(k), v);
  return s;
}
std::string erro(Erro e) {
  switch (e) {
    case Erro::AparelhoSemSinal: return "Aparelho sem sinal.";
    case Erro::SemConexao: return "Sem conexão. Nada foi enviado.";
    case Erro::Limitado: return "A Tuya pediu uma pausa. Tente daqui a pouco.";
    case Erro::SoNoPrincipal: return "Isso só pode ser feito no painel principal.";
    default: return "Não deu certo";
  }
}
std::string sem_foto(MotivoSemFoto m) {
  switch (m) {
    case MotivoSemFoto::TempoEsgotado: return "A foto não chegou. A campainha pode estar dormindo.";
    case MotivoSemFoto::Recusada: return "A campainha recusou o pedido de foto.";
    case MotivoSemFoto::SemConsentimento: return "Fotos estão desligadas neste sistema.";
    case MotivoSemFoto::SemCampainha: return "Escolha a campainha em Ajustes.";
    case MotivoSemFoto::ErroBaixar:
    case MotivoSemFoto::FormatoNaoSuportado: return "A foto chegou, mas não consegui abrir.";
    case MotivoSemFoto::SemConexao: return "Sem internet para buscar a foto.";
    case MotivoSemFoto::Limite: return "A Tuya pediu uma pausa. Sem foto desta vez.";
    default: return "Sem foto";
  }
}
std::string hora(int64_t e, int fuso) {
  if (e <= 0) return "--:--";
  int m = (int)(((e / 60000 + fuso) % 1440 + 1440) % 1440);
  char b[24];
  snprintf(b, sizeof b, "%02d:%02d", m / 60, m % 60);
  return b;
}
namespace {
void dia_mes(int64_t dias, unsigned& dia, unsigned& mes) {  // dias desde 1970 → dia/mês (algoritmo de Howard Hinnant)
  int64_t z = dias + 719468, era = z / 146097;
  unsigned doe = (unsigned)(z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  dia = doy - (153 * mp + 2) / 5 + 1;
  mes = mp < 10 ? mp + 3 : mp - 9;
}
}  // namespace
std::string dia_hora(int64_t e, int64_t agora, int fuso) {
  if (e <= 0) return "Hora desconhecida";
  int64_t d = (e / 60000 + fuso) / 1440, h = (agora / 60000 + fuso) / 1440;
  std::string s;
  if (d == h) s = "Hoje";
  else if (d == h - 1) s = "Ontem";
  else {
    unsigned dia, mes;
    char b[32];
    dia_mes(d, dia, mes);
    snprintf(b, sizeof b, "%02u/%02u", dia, mes);
    s = b;
  }
  return s + ", " + hora(e, fuso);
}
std::string data(int64_t e, int fuso) {
  if (e <= 0) return "";
  static const char* const sem[] = {"Qui", "Sex", "Sáb", "Dom", "Seg", "Ter", "Qua"};  // 1970 começou numa quinta
  static const char* const ms[] = {"jan", "fev", "mar", "abr", "mai", "jun", "jul", "ago", "set", "out", "nov", "dez"};
  int64_t d = (e / 60000 + fuso) / 1440;
  unsigned dia, mes;
  dia_mes(d, dia, mes);
  return std::string(sem[d % 7]) + ", " + std::to_string(dia) + " " + ms[mes - 1];
}
std::string data_longa(int64_t e, int fuso) {
  if (e <= 0) return "";
  static const char* const sem[] = {"quinta-feira", "sexta-feira", "sábado", "domingo", "segunda-feira", "terça-feira", "quarta-feira"};
  static const char* const ms[] = {"janeiro", "fevereiro", "março", "abril", "maio", "junho", "julho", "agosto", "setembro", "outubro", "novembro", "dezembro"};
  int64_t d = (e / 60000 + fuso) / 1440;
  unsigned dia, mes;
  dia_mes(d, dia, mes);
  return std::string(sem[d % 7]) + ", " + std::to_string(dia) + " de " + ms[mes - 1];
}
std::string ha(int s) {
  if (s < 5) return "agora";
  if (s < 60) return "há " + std::to_string(s) + " s";
  if (s < 3600) return "há " + std::to_string(s / 60) + " min";
  return "há " + std::to_string(s / 3600) + " h";
}
std::string aviso(const EstadoUi& e, const Aviso& a) {
  switch (a.tipo) {
    case TipoAviso::SemWifi: return "Sem Wi-Fi. Tentando de novo.";
    case TipoAviso::SemInternet: return "Sem internet. Os botões não vão funcionar.";
    case TipoAviso::SemPrincipal: return "O painel principal (" + a.nome + ") está desligado.";
    case TipoAviso::Limitado: return "A Tuya pediu uma pausa. Volto em " + std::to_string(a.segundos) + " s.";
    case TipoAviso::SemTempoReal: return "Sem avisos ao vivo. A campainha pode não tocar aqui.";
    case TipoAviso::CampainhaNaoConfigurada: return "Campainha ainda não configurada.";
    case TipoAviso::CampainhaSemSinal: return "Campainha sem sinal. Confira a bateria.";
    case TipoAviso::FicouSemConexao: {
      if (a.de_ms <= 0 || a.ate_ms <= 0) return "Fiquei sem conexão. Toques nesse período podem não ter aparecido.";
      int f = e.painel_cfg.fuso_min;
      return "Fiquei sem conexão das " + hora(a.de_ms, f) + " às " + hora(a.ate_ms, f) + ". Toques nesse período podem não ter aparecido.";
    }
    case TipoAviso::NaoSalvou: return "Não consegui guardar uma mudança. Ela some se o painel desligar.";
    case TipoAviso::GrupoParcial:
      if (a.cena) {
        static const char* const cs[] = {"Claro", "Cinema", "Noite"};
        return std::string("Cena ") + cs[(int)*a.cena] + ": " + std::to_string(a.ok) + " de " + std::to_string(a.total) + (a.total == 1 ? " luz" : " luzes") + (a.nome.empty() ? "." : ". Faltou: " + a.nome + (a.total - a.ok > 1 ? " e mais " + std::to_string(a.total - a.ok - 1) : "") + ".");
      }
      return "Desliguei " + std::to_string(a.ok) + " de " + std::to_string(a.total) + (a.nome.empty() ? ". Confira os que faltam." : ". Faltou: " + a.nome + (a.total - a.ok > 1 ? " e mais " + std::to_string(a.total - a.ok - 1) : "") + ".");
  }
  return "";
}
std::string aviso_fixo(const EstadoUi& e) {
  if (e.conexao.estado == EstadoConexao::ChaveInvalida) return "Chave da Tuya recusada. Luzes e campainha paradas.";
  if (e.conexao.estado == EstadoConexao::RegiaoDesconhecida) return "Não reconheço a região desta chave.";
  return "";
}
std::string conexao(const EstadoUi& e) {
  if (e.conexao.conectando_avisos) return "Conectando avisos…";
  switch (e.conexao.estado) {
    case EstadoConexao::SemConfiguracao: return "Sem configuração";
    case EstadoConexao::ConectandoWifi: return "Conectando…";
    case EstadoConexao::SemWifi: return "Sem Wi-Fi";
    case EstadoConexao::AcertandoHora: return "Acertando a hora…";
    case EstadoConexao::SemInternet: return "Sem internet";
    case EstadoConexao::Validando: return "Conectando…";
    case EstadoConexao::ChaveInvalida: return "Chave recusada";
    case EstadoConexao::RegiaoDesconhecida: return "Região?";
    case EstadoConexao::Limitado: return "Em pausa";
    case EstadoConexao::SemTempoReal: return "Sem avisos";
    case EstadoConexao::SemPrincipal: return "Sem principal";
    case EstadoConexao::Pronto: return "Conectado";
  }
  return "";
}
std::string visita_perdida(const EstadoUi& e) {
  const ToqueUi* t = nullptr;
  int n = visitas_perdidas(&t);
  if (!n) return "";
  std::string s = n == 1 ? "Alguém tocou " : std::to_string(n) + " visitas, última ";
  if (t->quando_ms <= 0) return s + ha(t->ha_s);
  int f = e.painel_cfg.fuso_min;
  std::string d = dia_hora(t->quando_ms, e.hora_ms, f), h = "às " + hora(t->quando_ms, f);
  d = d.substr(0, d.find(','));
  return s + (d == "Hoje" ? h : d == "Ontem" ? "ontem " + h : "em " + d);
}
std::string comodo(const ComodoUi& c, int n, bool duvida, bool curto) {
  std::string s;
  if (c.ligados) s = std::to_string(c.ligados) + (c.ligados == 1 ? " ligado" : " ligados");
  else if (!n) s = "Vazio";
  else if (c.desconhecidos) s = "—";
  else if (c.sem_sinal < n) s = "Apagado";
  if (duvida && !s.empty() && s != "—" && n) s += curto ? "?" : " · pode ter mudado";
  if (c.sem_sinal) s += (s.empty() ? "" : "\n") + std::to_string(c.sem_sinal) + " sem sinal";
  return s;
}
std::string aparelhos(int n) { return std::to_string(n) + (n == 1 ? " aparelho" : " aparelhos"); }
std::string portal(const EstadoUi& e) {
  switch (e.portal ? e.portal->passo : PassoPortal::Esperando) {
    case PassoPortal::Testando: return "Testando…";
    case PassoPortal::SenhaWifiErrada: return "A senha do Wi-Fi da sua casa não funcionou. Entre de novo na rede abaixo e confira.";
    case PassoPortal::ChaveRecusada: return "A Tuya não aceitou esta chave. Confira e cole de novo.";
    case PassoPortal::RegiaoDesconhecida: return "Não reconheço a região desta chave.";
    case PassoPortal::SemInternet: return "Conectei no Wi-Fi, mas não consegui terminar. Confira a internet e tente de novo.";
    case PassoPortal::CodigoRecusado: return "Código recusado ou vencido. Peça outro no painel principal.";
    case PassoPortal::NaoSalvou: return "Não consegui guardar os dados novos, e nada mudou. Tente de novo.";
    case PassoPortal::Pronto: return "Tudo certo! Encontrei " + aparelhos(e.portal->encontrados) + ".";
    default: return "";
  }
}
std::string ceu(TempoCeu c, bool dia) {
  switch (c) {
    case TempoCeu::Limpo: return dia ? "Sol" : "Céu limpo";
    case TempoCeu::Parcial: return "Nuvens";
    case TempoCeu::Nublado: return "Nublado";
    case TempoCeu::Neblina: return "Neblina";
    case TempoCeu::Garoa: return "Garoa";
    case TempoCeu::Chuva: return "Chuva";
    case TempoCeu::Neve: return "Neve";
    case TempoCeu::Tempestade: return "Tempestade";
    default: return "";
  }
}
std::string nome_controle(const Controle& c) {
  const std::string& k = c.codigo;
  if (k.compare(0, 7, "switch_") == 0 && k.size() > 7 && k[7] >= '0' && k[7] <= '9') return "Tecla " + k.substr(7);
  if (k == "switch" || k == "switch_led") return "Ligar";
  if (k.find("colour_data") != std::string::npos) return "Cor";
  if (k.find("bright") != std::string::npos) return "Intensidade";
  if (k == "work_mode" || k == "mode") return "Modo";
  static const char* const ks[][2] = {{"do_not_disturb", "Não perturbe"}, {"countdown", "Temporizador"}, {"child_lock", "Trava para crianças"}, {"relay_status", "Quando a energia volta"}};
  for (auto& x : ks) if (k.compare(0, std::char_traits<char>::length(x[0]), x[0]) == 0) return x[1];
  return c.nome.empty() ? k : c.nome;  // sem tradução conhecida: o nome que a Tuya deu
}
std::string opcao(const std::string& o) {
  if (o == "white") return "Branco";
  if (o == "colour") return "Cor";
  if (o == "scene") return "Cena";
  if (o == "music") return "Música";
  return o;
}
std::string leitura(const Leitura& l) { return l.velha ? l.texto + " · antiga" : l.texto; }
std::string leitura_quando(const Leitura& l, const EstadoUi& e) {
  return l.atualizado_ms > 0 ? "Informado: " + dia_hora(l.atualizado_ms, e.hora_ms, e.painel_cfg.fuso_min) : "Não sei quando foi informado";
}
std::string estado(const Aparelho& a, const Controle* c, bool curto) {
  if (!a.online) return "Sem sinal";
  if (!c) {
    std::string s;
    auto ls = leituras(a);
    for (auto& l : ls) if (l.tipo != TipoLeitura::Bateria) s += (s.empty() ? "" : " · ") + l.texto;
    if (!s.empty()) return ls[0].velha ? s + " · antiga" : s;
    return a.carregando || eh_sensor(a) ? "—" : "Sem controle";
  }
  auto* querido = c->desejado ? std::get_if<bool>(&*c->desejado) : nullptr;
  auto* certo = c->confirmado ? std::get_if<bool>(&*c->confirmado) : nullptr;
  if (querido) return *querido ? "Ligando…" : "Desligando…";
  if (c->fase == FaseComando::Falhou) return "Não deu certo";
  if (c->fase == FaseComando::SemConfirmacao) return "Não consegui confirmar";
  if (!certo) return "—";
  std::string s = *certo ? "Ligada" : "Desligada";
  return !a.desatualizado ? s : s + (curto ? "?" : " · pode ter mudado");
}
}  // namespace ui::txt
