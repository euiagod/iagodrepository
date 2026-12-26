// O que a pessoa pediu: comandos, configuração, portal.
#include <algorithm>
#include "interno.h"

namespace casa {
using namespace tempos;

Erro Nucleo::Interno::definir(const Intencao& i) {
  Aparelho* a = achar(i.aparelho_id);
  if (!a) return Erro::AparelhoDesconhecido;
  const Controle* c = achar_controle(*a, i.codigo);
  if (!c || c->tipo == TipoControle::SoLeitura) return Erro::ControleDesconhecido;
  if (!i.valor) return Erro::CampoInvalido;
  Valor quer = *i.valor;
  switch (c->tipo) {
    case TipoControle::Liga:
      if (!std::holds_alternative<bool>(*i.valor)) return Erro::ValorForaDaFaixa;
      break;
    case TipoControle::Faixa: {
      auto* n = std::get_if<int64_t>(&*i.valor);
      if (!n || *n < c->minimo || *n > c->maximo || (*n - c->minimo) % c->passo) return Erro::ValorForaDaFaixa;
      break;
    }
    case TipoControle::Opcao: {
      auto* s = std::get_if<std::string>(&*i.valor);
      if (!s || std::find(c->opcoes.begin(), c->opcoes.end(), *s) == c->opcoes.end()) return Erro::ValorForaDaFaixa;
      break;
    }
    case TipoControle::Cor: {
      auto x = cor_pedida(*i.valor);
      if (!x) return Erro::ValorForaDaFaixa;
      auto t = escrever_cor(*c, *x);
      if (!t) return Erro::ControleDesconhecido;  // formato que não reconhecemos: não arriscar
      quer = *t;
      break;
    }
    default: break;
  }
  if (!a->online) return Erro::AparelhoSemSinal;
  if (eh_espelho()) return pn.com_servidor() ? Erro::Nenhum : Erro::SemConexao;
  auto* f = fonte(a->id);
  if (Erro e = f ? f->situacao() : Erro::SemConexao; e != Erro::Nenhum) return e;
  // Cor e tom só aparecem no modo certo, quando o aparelho tem esse modo.
  const char* modo = c->tipo == TipoControle::Cor ? "colour" : luz(*a).branco == c ? "white" : nullptr;
  if (auto* m = modo ? achar_controle(*a, "work_mode") : nullptr;
      m && m->tipo == TipoControle::Opcao && m->confirmado != Valor(std::string(modo)) && std::find(m->opcoes.begin(), m->opcoes.end(), modo) != m->opcoes.end())
    cmd.pedir(agora(), a->id, m->codigo, Valor(std::string(modo)));
  cmd.pedir(agora(), a->id, c->codigo, quer);
  return Erro::Nenhum;
}

Erro Nucleo::Interno::apagar_tudo(const std::optional<std::string>& comodo) {
  if (eh_espelho()) return pn.com_servidor() ? Erro::Nenhum : Erro::SemConexao;
  auto ids = apagaveis(aparelhos, comodo);
  Grupo g;
  std::vector<std::pair<std::string, std::string>> alvos;
  Erro impede = fontes.size() == 1 ? tuya_.situacao() : Erro::Nenhum;
  for (auto& x : ids) {
    auto* f = fonte(x);
    Erro e = f ? f->situacao() : Erro::SemConexao;
    if (e != Erro::Nenhum) impede = e;
    for (auto* c : interruptores(*achar(x))) {
      if (c->confirmado != Valor(true)) continue;
      g.itens[{x, c->codigo}] = {Valor(false), e == Erro::Nenhum ? 0 : 2};  // fonte fora do ar conta como falha
      if (e == Erro::Nenhum) alvos.push_back({x, c->codigo});
    }
  }
  if (alvos.empty()) return impede;
  grupo = std::move(g);
  grupo_aviso.reset();
  for (auto& [ap, cod] : alvos) cmd.pedir(agora(), ap, cod, Valor(false));
  return Erro::Nenhum;
}

Erro Nucleo::Interno::aplicar_cena(const std::string& comodo, Cena cena) {
  auto luzes = luzes_da_cena(aparelhos, comodo);
  if (luzes.empty()) return Erro::CampoInvalido;
  if (eh_espelho()) return pn.com_servidor() ? Erro::Nenhum : Erro::SemConexao;
  Grupo g;
  g.cena = cena;
  struct Alvo { std::string ap, cod; Valor v; };
  std::vector<Alvo> alvos;
  Erro impede = Erro::AparelhoSemSinal;  // só vale se nenhuma puder receber
  bool alguma = false;
  for (auto* a : luzes) {
    auto* f = fonte(a->id);
    Erro e = !a->online ? Erro::AparelhoSemSinal : f ? f->situacao() : Erro::SemConexao;
    if (e != Erro::Nenhum) {  // conta como falha: a pessoa fica sabendo qual ficou de fora
      if (e != Erro::AparelhoSemSinal) impede = e;
      g.itens[{a->id, ""}] = {Valor(false), 2};
      continue;
    }
    alguma = true;
    for (auto& p : plano_cena(*a, cena)) {
      auto& c = *p.controle;
      const auto& tem = c.desejado ? c.desejado : c.confirmado;
      if (tem && mesmo_valor(&c, *tem, p.valor)) {  // já está ou já vai: nenhum pedido a mais
        if (c.desejado) g.itens[{a->id, c.codigo}] = {p.valor, 0};
        continue;
      }
      g.itens[{a->id, c.codigo}] = {p.valor, 0};
      alvos.push_back({a->id, c.codigo, p.valor});
    }
    g.itens.emplace(std::make_pair(a->id, std::string()), Grupo::Item{Valor(true), 1});  // a luz entra na conta mesmo sem nada a mudar
  }
  if (!alguma) return impede;
  grupo = std::move(g);
  grupo_aviso.reset();
  for (auto& x : alvos) cmd.pedir(agora(), x.ap, x.cod, x.v);
  avaliar_grupo();
  return Erro::Nenhum;
}

void Nucleo::Interno::grupo_terminou(const std::string& ap, const std::string& cod, bool certo) {
  if (!grupo) return;
  auto it = grupo->itens.find({ap, cod});
  if (it == grupo->itens.end() || it->second.fim) return;
  Aparelho* a = achar(ap);
  const Controle* c = a ? achar_controle(*a, cod) : nullptr;
  it->second.fim = certo && c && c->confirmado && mesmo_valor(c, *c->confirmado, it->second.quer) ? 1 : 2;
  avaliar_grupo();
}
void Nucleo::Interno::avaliar_grupo() {
  if (!grupo) return;
  std::map<std::string, bool> por_ap;  // a conta é por aparelho, não por tecla
  for (auto& [k, r] : grupo->itens) {
    if (!r.fim) return;
    auto x = por_ap.emplace(k.first, true).first;
    x->second = x->second && r.fim == 1;
  }
  Aviso v{};
  v.tipo = TipoAviso::GrupoParcial;
  v.cena = grupo->cena;
  v.total = (int)por_ap.size();
  for (auto& [k, ok] : por_ap) {
    v.ok += ok;
    if (auto* x = ok || !v.nome.empty() ? nullptr : achar(k)) v.nome = x->nome;
  }
  grupo.reset();
  if (v.ok < v.total) { grupo_aviso = v; grupo_ate = agora() + kAvisoGrupo; }
  sujo = true;
}

Erro Nucleo::Interno::executar(const Intencao& i, bool pela_rede) {
  using T = Intencao::Tipo;
  bool espelho = eh_espelho(), acting = pn.assumiu();
  switch (i.tipo) {  // nunca passam pela rede
    case T::ApagarConfiguracao: case T::AbrirPortal: case T::FecharPortal: case T::ConfigurarPainel: case T::DefinirSilencio:
    case T::DefinirReserva: case T::RemoverPainel: case T::ModoDiagnostico: case T::MostrarCodigoPareamento: case T::FecharToque:
    case T::SalvarDeck:
      if (pela_rede) return Erro::SoNoPrincipal;
      break;
    default: break;
  }
  sujo = true;
  // Secundário: confere aqui o que der e manda para o principal.
  auto repassar = [&](Erro e) {
    if (e != Erro::Nenhum) return e;
    JsonDocument d;
    d["t"] = "intencao";
    d["i"] = serialized(intencao_para_json(i));
    return pn.ao_servidor(d) ? Erro::Nenhum : Erro::SemConexao;
  };
  switch (i.tipo) {
    case T::Definir: return espelho ? repassar(definir(i)) : definir(i);
    case T::ApagarTudo: return espelho ? repassar(apagar_tudo(i.comodo_id)) : apagar_tudo(i.comodo_id);
    case T::AplicarCena: return espelho ? repassar(aplicar_cena(*i.comodo_id, i.cena)) : aplicar_cena(*i.comodo_id, i.cena);
    case T::Silenciar: {
      bool ok = camp.silenciar(i.toque_id);
      if (espelho) { repassar(Erro::Nenhum); return ok ? Erro::Nenhum : Erro::CampoInvalido; }
      JsonDocument d;
      d["t"] = "silenciar";
      d["id"] = i.toque_id;
      pn.a_todos(d);
      return ok || pela_rede ? Erro::Nenhum : Erro::CampoInvalido;
    }
    case T::FecharToque: {  // fecha só aqui; que alguém viu vale para todos
      if (!camp.fechar(i.toque_id)) return Erro::CampoInvalido;
      Intencao v;
      v.tipo = T::VerToque;
      v.toque_id = i.toque_id;
      return executar(v, false);
    }
    case T::VerToque: {
      camp.ver(i.toque_id);
      if (espelho) { repassar(Erro::Nenhum); return Erro::Nenhum; }
      JsonDocument d;
      d["t"] = "visto";
      d["id"] = i.toque_id;
      pn.a_todos(d);
      return Erro::Nenhum;
    }
    case T::TestarCampainha:
      if (espelho) return repassar(Erro::Nenhum);
      tocar(0, true);
      return Erro::Nenhum;
    case T::TentarDeNovo:
      if (espelho) {
        con.tentar_de_novo();
        repassar(Erro::Nenhum);
        return Erro::Nenhum;
      }
      con.tentar_de_novo();
      return Erro::Nenhum;
    case T::AtualizarAparelhos:
      if (espelho) return repassar(Erro::Nenhum);
      if (cli.pausado()) return Erro::Limitado;
      if (!con.api_liberada()) return Erro::SemConexao;
      quer_sync = reler_modelos = true;
      pedir_lista();
      return Erro::Nenhum;

    // --- só deste painel ---
    case T::ConfigurarPainel: {
      if (i.nome) { std::string n = limpar_nome(*i.nome, 30); if (n.empty()) return Erro::CampoInvalido; nome = n; }
      if (i.comodo_id) comodo_id = *i.comodo_id;
      if (i.brilho) cfg.brilho = std::clamp(*i.brilho, 5, 100);
      if (i.volume) cfg.volume = std::clamp(*i.volume, 0, 100);
      if (i.repouso_s) cfg.repouso_s = std::clamp(*i.repouso_s, 15, 3600);
      if (i.pede_foto) cfg.pede_foto = *i.pede_foto;
      if (i.reduzir_animacoes) cfg.reduzir_animacoes = *i.reduzir_animacoes;
      if (i.transicoes_simples) cfg.transicoes_simples = *i.transicoes_simples;
      if (i.noite) cfg.noite = *i.noite;
      if (i.fuso_min) cfg.fuso_min = std::clamp(*i.fuso_min, -720, 840);
      salvar_painel();
      return Erro::Nenhum;
    }
    case T::DefinirSilencio:
      cfg.silencio = {i.ligado, i.de, i.ate};
      salvar_painel();
      return Erro::Nenhum;
    case T::SalvarDeck: {
      if (!i.deck || i.deck->tipo != TipoDeck::Grade || !deck_valido(*i.deck)) return Erro::CampoInvalido;
      auto it = std::find_if(decks.begin(), decks.end(), [&](auto& d) { return d.id == i.deck->id; });
      if (it != decks.end()) {
        if (it->tipo != TipoDeck::Grade) return Erro::CampoInvalido;
        *it = *i.deck;
      } else {
        if (decks.size() >= (size_t)kDecksMax) return Erro::CampoInvalido;
        decks.push_back(*i.deck);
      }
      salvar_decks();
      return Erro::Nenhum;
    }
    case T::ModoDiagnostico: diag_ate = i.ligado ? agora() + kDiagnosticoVale : 0; return Erro::Nenhum;
    case T::AbrirPortal: abrir_portal(); return Erro::Nenhum;
    case T::FecharPortal: if (portal) fechar_portal(portal->u.passo == PassoPortal::Pronto); return Erro::Nenhum;
    case T::ApagarConfiguracao: quer_zerar = true; return Erro::Nenhum;

    case T::MostrarCodigoPareamento:
      if (pn.papel() == Papel::Secundario) return Erro::SoNoPrincipal;
      pn.mostrar_codigo();
      salvar_painel();
      return Erro::Nenhum;
    case T::DefinirReserva:
      if (pn.papel() != Papel::Principal) return Erro::SoNoPrincipal;
      return pn.definir_reserva(i.painel_id, i.ligado) ? Erro::Nenhum : Erro::CampoInvalido;
    case T::RemoverPainel:
      if (pn.papel() != Papel::Principal) return Erro::SoNoPrincipal;
      if (!pn.remover(i.painel_id)) return Erro::CampoInvalido;
      salvar_painel();
      return Erro::Nenhum;
    default: break;
  }

  // --- configuração da casa: vale para todos os painéis ---
  if (acting) return Erro::SoNoPrincipal;  // seria perdida quando o principal voltasse
  if (espelho) return repassar(Erro::Nenhum);
  bool da_casa = true;
  switch (i.tipo) {
    case T::EscolherCampainha:
      if (!i.aparelho_id.empty() && !achar(i.aparelho_id)) return Erro::AparelhoDesconhecido;
      campainha_id = i.aparelho_id;
      da_casa = false;
      break;
    case T::AprenderCampainha:
      if (!i.comecar) { apr.cancelar(); return Erro::Nenhum; }
      if (!con.api_liberada()) return Erro::SemConexao;
      apr.comecar(agora());
      return Erro::Nenhum;
    case T::SalvarRegraToque: {
      if (!achar(i.aparelho_id)) return Erro::AparelhoDesconhecido;
      RegraToque r;
      r.aparelho_id = i.aparelho_id;
      r.codigo = i.codigo;
      r.comparacao = i.comparacao;
      if (i.comparacao == Comparacao::Igual) r.alvo = i.alvo;
      regra.regra(r);
      apr.cancelar();
      da_casa = false;
      break;
    }
    case T::PermitirFoto:
      foto_permitida = i.ligado;
      consentimento_ms = p.relogio.epoch_ms();
      if (!i.ligado) captura.cancelar();
      da_casa = false;
      break;
    case T::BuscarCidade: clima.buscar(*i.nome); return Erro::Nenhum;
    case T::EscolherCidade: if (!clima.escolher(i.indice)) return Erro::CampoInvalido; break;
    case T::CriarComodo: {
      std::string n = limpar_nome(i.nome.value_or(""), 24);
      if (n.empty() || comodos.size() >= 12) return Erro::CampoInvalido;
      int m = 0;
      for (auto& c : comodos) m = std::max(m, atoi(c.id.c_str() + 1));
      comodos.push_back({"c" + std::to_string(m + 1), n, (int)comodos.size(), ""});
      break;
    }
    case T::DefinirSensor: {
      auto it = std::find_if(comodos.begin(), comodos.end(), [&](auto& c) { return c.id == *i.comodo_id; });
      if (it == comodos.end()) return Erro::CampoInvalido;
      if (!i.aparelho_id.empty()) {
        Aparelho* a = achar(i.aparelho_id);
        if (!a) return Erro::AparelhoDesconhecido;
        if (!eh_sensor(*a)) return Erro::ControleDesconhecido;
      }
      it->sensor_id = i.aparelho_id;
      break;
    }
    case T::RenomearComodo:
    case T::ApagarComodo: {
      auto it = std::find_if(comodos.begin(), comodos.end(), [&](auto& c) { return c.id == *i.comodo_id; });
      if (it == comodos.end()) return Erro::CampoInvalido;
      if (i.tipo == T::RenomearComodo) {
        std::string n = limpar_nome(i.nome.value_or(""), 24);
        if (n.empty()) return Erro::CampoInvalido;
        it->nome = n;
      } else {
        if (comodo_id == it->id) { comodo_id.clear(); salvar_painel(); }
        for (auto& [k, o] : org) if (o.comodo == it->id) o.comodo.clear();
        comodos.erase(it);
        for (size_t k = 0; k < comodos.size(); ++k) comodos[k].ordem = (int)k;
      }
      break;
    }
    case T::Organizar: {
      Aparelho* a = achar(i.aparelho_id);
      if (!a) return Erro::AparelhoDesconhecido;
      if (i.comodo_id && !i.comodo_id->empty() &&
          std::none_of(comodos.begin(), comodos.end(), [&](auto& c) { return c.id == *i.comodo_id; }))
        return Erro::CampoInvalido;
      if (i.icone) {
        static const char* const ks[] = {"lampada", "tomada", "ar", "campainha", "outro"};
        if (std::none_of(std::begin(ks), std::end(ks), [&](auto k) { return *i.icone == k; })) return Erro::CampoInvalido;
      }
      if (i.principal && !i.principal->empty()) {
        auto* c = achar_controle(*a, *i.principal);
        if (!c || c->tipo != TipoControle::Liga) return Erro::ControleDesconhecido;
      }
      Org& o = org[a->id];
      if (i.comodo_id) o.comodo = *i.comodo_id;
      if (i.icone) o.icone = *i.icone;
      if (i.principal) o.principal = *i.principal;
      if (i.oculto) o.oculto = *i.oculto;
      if (i.fora_do_apagar_tudo) o.fora = *i.fora_do_apagar_tudo;
      break;
    }
    default: return Erro::TipoDesconhecido;
  }
  for (auto& a : aparelhos) vestir(a);
  if (da_casa) salvar_casa(); else salvar_campainha();
  pn.reenviar_reserva();
  return Erro::Nenhum;
}

// ------------------------------------------------------------------ Wi-Fi e portal
void Nucleo::Interno::abrir_portal() {
  if (portal && portal->u.passo != PassoPortal::Pronto && agora() < portal->ate && !portal->mexeu) return;
  if (portal) fechar_portal(false);
  Portal o;
  o.ate = agora() + kPortalLimite;
  o.u.rede = "Painel-" + hex_aleatorio(p.aleatorio, 2);
  uint8_t b[10];  // só números: digita-se no celular
  p.aleatorio.preencher(b, sizeof b);
  for (uint8_t x : b) o.u.senha += (char)('0' + x % 10);
  portal = std::move(o);
  p.rede.abrir_portal(portal->u.rede, portal->u.senha);
  sujo = true;
}

void Nucleo::Interno::fechar_portal(bool certo) {
  if (!portal) return;
  bool restaurar = portal->mexeu && !certo;
  if (restaurar) {
    desfazer_teste();  // sem cópia não havia configuração anterior: apaga a que não funcionou
    if (portal->ssid0.empty()) for (auto k : {"wifi_ssid", "wifi_senha", "chave"}) guardar(k, "");
    if (portal->era_secundario) {
      JsonDocument q;
      deserializeJson(q, cofre("pares"));
      pn.voltar(q.as<JsonObjectConst>(), Papel::Secundario);
    }
  }
  if (certo) cidade_pedida = portal->cidade;
  portal.reset();
  p.rede.fechar_portal();
  if (restaurar) {
    con.configurar(Conexao::Config::Falta);
    con.ao_wifi(false);
    aplicar_config();
  }
  sujo = true;
}

void Nucleo::Interno::ao_portal(const DadosPortal& d) {
  if (!portal || portal->u.passo == PassoPortal::Testando || portal->u.passo == PassoPortal::Pronto) return;
  sujo = true;
  std::string chave = tuya::aparar(d.chave), codigo;
  std::string atual = portal->mexeu ? portal->chave0 : cofre("chave");
  if (!d.codigo.empty()) {
    codigo = normalizar_codigo(d.codigo);
    if (codigo.empty()) { portal->u.passo = PassoPortal::CodigoRecusado; return; }
  } else {
    if (chave.empty()) chave = atual;
    bool secundario = pn.papel() == Papel::Secundario && d.chave.empty();
    if (!secundario) {
      auto f = tuya::conferir_chave(chave);
      if (f != tuya::FormatoChave::Ok) {  // nada é salvo nem enviado
        portal->u.passo = f == tuya::FormatoChave::Malformada ? PassoPortal::ChaveRecusada : PassoPortal::RegiaoDesconhecida;
        return;
      }
    }
  }
  if (!portal->mexeu) {
    auto vale = [&](const char* k) { auto x = a_gravar.find(k); return x == a_gravar.end() ? cofre(k) : x->second; };
    portal->ssid0 = vale("wifi_ssid");
    portal->senha0 = vale("wifi_senha");
    portal->chave0 = vale("chave");
  }
  std::string ssid = d.ssid.empty() ? portal->ssid0 : d.ssid, senha = d.ssid.empty() ? portal->senha0 : d.senha;
  if (ssid.empty()) { portal->u.passo = PassoPortal::SenhaWifiErrada; return; }
  // Primeiro uma cópia do que funciona; ela só sai quando os dados novos derem certo.
  std::string copia;
  if (!portal->ssid0.empty()) {
    JsonDocument c;
    c["ssid"] = portal->ssid0;
    c["senha"] = portal->senha0;
    c["chave"] = portal->chave0;
    serializeJson(c, copia);
  }
  if (!p.cofre.gravar("volta", copia)) { portal->u.passo = PassoPortal::NaoSalvou; return; }
  if (!p.cofre.gravar("wifi_ssid", ssid) || !p.cofre.gravar("wifi_senha", senha) || (codigo.empty() && !p.cofre.gravar("chave", chave))) {
    portal->u.passo = PassoPortal::NaoSalvou;
    if (copia.empty()) for (auto k : {"wifi_ssid", "wifi_senha", "chave"}) guardar(k, "");
    else desfazer_teste();
    return;
  }
  for (auto k : {"wifi_ssid", "wifi_senha"}) a_gravar.erase(k);
  if (codigo.empty()) a_gravar.erase("chave");
  portal->mexeu = true;
  if (std::string n = limpar_nome(d.nome, 30); !n.empty()) { nome = n; salvar_painel(); }
  // O papel só vai para o cofre quando a chave nova funcionar.
  if (codigo.empty() && !d.chave.empty() && pn.papel() == Papel::Secundario) { portal->era_secundario = true; pn.papel(Papel::Sozinho); }
  portal->codigo = codigo;
  portal->cidade = d.cidade;
  portal->com_codigo = !codigo.empty();
  portal->wifi_ok = false;
  portal->u.passo = PassoPortal::Testando;
  portal->testando_em = agora();
  con.configurar(Conexao::Config::Falta);
  con.ao_wifi(false);
  cli.retomar();
  tem_regiao = false;
  if (portal->com_codigo) con.configurar(Conexao::Config::SoWifi);
  else aplicar_config();
}

void Nucleo::Interno::ao_wifi(ResultadoWifi r) {
  sujo = true;
  con.ao_wifi(r == ResultadoWifi::Conectou);
  if (r != ResultadoWifi::Conectou) quer_sync = true;
  pn.ao_rede(r == ResultadoWifi::Conectou);
  if (!portal || portal->u.passo != PassoPortal::Testando) return;
  if (r == ResultadoWifi::SenhaErrada) {
    portal->u.passo = PassoPortal::SenhaWifiErrada;
    con.configurar(Conexao::Config::Falta);
  } else if (r == ResultadoWifi::Conectou && !portal->wifi_ok) {
    portal->wifi_ok = true;
    if (portal->com_codigo) pn.parear(portal->codigo);
  }
}

void Nucleo::Interno::passo_portal() {
  if (!portal) return;
  Ms t = agora();
  auto& u = portal->u;
  u.expira_s = (int)std::max<Ms>(0, (portal->ate - t) / 1000);
  if (u.passo == PassoPortal::Pronto) {
    u.encontrados = (int)aparelhos.size();
    if (t >= portal->fechar_em) fechar_portal(true);
    return;
  }
  if (u.passo == PassoPortal::Testando) {
    auto falhou = [&](PassoPortal x) { u.passo = x; con.configurar(Conexao::Config::Falta); sujo = true; };
    if (!portal->com_codigo) {
      EstadoConexao e = con.estado();
      if (con.validado()) {
        u.passo = PassoPortal::Pronto;
        guardar("volta", "");
        if (portal->era_secundario) salvar_pares();
        u.encontrados = (int)aparelhos.size();
        portal->fechar_em = t + kPortalPronto;
        sujo = true;
      } else if (e == EstadoConexao::ChaveInvalida) falhou(PassoPortal::ChaveRecusada);
      else if (e == EstadoConexao::SemInternet) falhou(PassoPortal::SemInternet);
    }
    if (u.passo == PassoPortal::Testando && t - portal->testando_em > (portal->wifi_ok ? 90000 : 30000))
      falhou(PassoPortal::SemInternet);
    return;
  }
  if (t >= portal->ate) fechar_portal(false);
}
}  // namespace casa
