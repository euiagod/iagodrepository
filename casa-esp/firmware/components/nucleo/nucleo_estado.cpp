// Monta o EstadoUi inteiro a partir do que se sabe. Única escrita de ui.
#include <algorithm>
#include "interno.h"

namespace casa {
using namespace tempos;

void Nucleo::Interno::montar() {
  sujo = false;
  Ms t = agora();
  bool espelho = eh_espelho();
  ++ui.rev;
  ui.hora_ms = p.relogio.epoch_ms();
  ui.configuracao = portal.has_value() || con.config() == Conexao::Config::Falta;
  ui.painel_id = id;
  ui.painel_nome = nome;
  ui.painel_comodo_id = comodo_id;
  ui.papel = pn.papel();
  ui.assumiu = pn.assumiu();
  ui.painel_cfg = cfg;

  // --- conexão ---
  ConexaoUi& c = ui.conexao;
  EstadoConexao local = con.estado();
  bool sem_principal = false;
  if (espelho && local == EstadoConexao::Pronto) {
    if (pn.com_servidor() && tem_espelho) {
      c = con_remota;
    } else {
      sem_principal = pn.sem_servidor_ha() >= kSemPrincipal;
      c = {};
      c.estado = sem_principal ? EstadoConexao::SemPrincipal : EstadoConexao::Validando;
      c.desatualizado = sem_principal;
    }
  } else {
    c = {};
    c.estado = local;
    c.tempo_real = con.tempo_real();
    c.conectando_avisos = con.conectando_avisos();
    c.desatualizado = con.desatualizado();
    c.nova_tentativa_s = con.nova_tentativa_s();
    c.regiao = tem_regiao ? regiao.prefixo : "";
    c.pedidos_hoje = cli.pedidos_hoje();
  }

  // --- aparelhos e cômodos ---
  ui.aparelhos = aparelhos;
  for (auto& a : ui.aparelhos) a.desatualizado = a.desatualizado || sem_principal || (c.desatualizado && fonte_de(a.id) == kTuya);
  ui.decks = decks;
  ui.comodos.clear();
  for (auto& x : comodos) {
    ComodoUi u;
    u.id = x.id;
    u.nome = x.nome;
    u.ordem = x.ordem;
    u.sensor_id = x.sensor_id;
    if (auto* s = achar_aparelho(ui.aparelhos, x.sensor_id)) {
      auto ls = leituras(*s);
      if (auto* l = achar_leitura(ls, TipoLeitura::Temperatura)) u.temperatura = *l;
      if (auto* l = achar_leitura(ls, TipoLeitura::Umidade)) u.umidade = *l;
    }
    for (auto& a : aparelhos) {
      if (a.comodo_id != x.id || a.oculto) continue;
      if (!a.online) { ++u.sem_sinal; continue; }
      if (interruptores(a).empty()) { if (a.carregando) ++u.desconhecidos; continue; }
      auto l = ligado(a);
      if (!l) ++u.desconhecidos;
      else if (*l) ++u.ligados;
    }
    ui.comodos.push_back(std::move(u));
  }

  // --- campainha ---
  CampainhaUi& k = ui.campainha;
  if (espelho) {
    k = camp_remota;
  } else {
    k = {};
    k.configurada = regra.regra().has_value();
    k.aparelho_id = campainha_id;
    if (const Aparelho* a = campainha_id.empty() ? nullptr : achar(campainha_id)) k.online = a->online;
    k.fonte = k.configurada ? "regra" : "";
    k.foto_permitida = foto_permitida;
    k.aprendizado = apr.ui();
  }
  ui.clima = espelho ? clima_remoto : clima.ui();
  if (sem_principal) ui.clima.valido = false;
  auto toque = [&](const Campainha::Registro& r) {
    ToqueUi u;
    u.id = r.t.id;
    u.quando_ms = r.t.quando_epoch_ms;
    u.ha_s = (int)((t - r.em) / 1000);
    u.repeticoes = r.repeticoes;
    u.teste = r.teste;
    u.visto = r.t.visto;
    u.som = &r == camp.aberto() && camp.som() && !em_silencio();
    u.foto.estado = r.t.foto;
    u.foto.motivo = r.t.motivo;
    if (r.imagem && r.t.foto == EstadoFoto::Pronta) { u.foto.largura = r.imagem->largura; u.foto.altura = r.imagem->altura; }
    return u;
  };
  k.toque.reset();
  if (auto* a = camp.aberto()) k.toque = toque(*a);
  ui.historico.clear();
  for (auto* r : camp.historico()) ui.historico.push_back(toque(*r));

  // --- portal, painéis ---
  ui.portal.reset();
  if (portal) ui.portal = portal->u;
  ui.outros_paineis = pn.lista();
  ui.codigo_pareamento = pn.codigo();

  // --- avisos, do mais grave ao menos ---
  auto& v = ui.avisos;
  v.clear();
  auto por = [&](TipoAviso x) -> Aviso& { Aviso a{}; a.tipo = x; v.push_back(a); return v.back(); };
  if (local == EstadoConexao::SemWifi) por(TipoAviso::SemWifi);
  if (!a_gravar.empty()) por(TipoAviso::NaoSalvou);  // a mudança se perde se faltar luz
  if (sem_principal) por(TipoAviso::SemPrincipal).nome = pn.nome_principal();
  if (espelho) {
    if (pn.com_servidor() && local == EstadoConexao::Pronto) v.insert(v.end(), avisos_remotos.begin(), avisos_remotos.end());
  } else {
    if (local == EstadoConexao::SemInternet) por(TipoAviso::SemInternet);
    if (local == EstadoConexao::Limitado) por(TipoAviso::Limitado).segundos = c.nova_tentativa_s.value_or(0);
    if (local == EstadoConexao::SemTempoReal && c.desatualizado) por(TipoAviso::SemTempoReal);
    if (con.validado()) {
      if (!regra.regra()) por(TipoAviso::CampainhaNaoConfigurada);
      else if (k.online == false) por(TipoAviso::CampainhaSemSinal);
    }
    if (ficou_sem) v.push_back(*ficou_sem);
    if (grupo_aviso) v.push_back(*grupo_aviso);
  }

  ui.diagnostico.ativo = t < diag_ate;
  ui.diagnostico.eventos = ev_total;
  ui.diagnostico.desconhecidos = ev_desc;
  ui.diagnostico.descartados = ev_fora + pn.recusadas();
  ui.diagnostico.ultimo_erro = ultimo_erro;
}
}  // namespace casa
