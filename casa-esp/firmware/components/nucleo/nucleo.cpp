#include <algorithm>
#include "interno.h"

namespace casa {
using namespace tempos;
using tuya::Falha;

// ------------------------------------------------------------------ montagem
Nucleo::Interno::Interno(Portas portas)
    : p(portas),
      cli(p.http, p.relogio),
      con(p.relogio, p.aleatorio,
          {[this] { p.rede.conectar(cofre("wifi_ssid"), cofre("wifi_senha")); },
           [this] { pedir_lista(); },
           [this] { if (tem_regiao) p.ws.abrir(regiao.ws); },
           [this] { p.ws.fechar(); },
           [this] {  // reler estados, no máximo uma vez por minuto
             regra.esquecer_anterior();
             sync_pedido = std::max(agora(), ultimo_sync + kReleituraMin);
           },
           [this](int64_t de, int64_t ate) {
             Aviso a{};
             a.tipo = TipoAviso::FicouSemConexao;
             a.de_ms = de;
             a.ate_ms = ate;
             ficou_sem = a;
             ficou_sem_ate = agora() + kAvisoFicouSem;
             sujo = true;
           }}),
      tuya_(regiao, [this](PedidoHttp r, std::function<void(const tuya::Envelope&)> cb) { chamar(std::move(r), std::move(cb)); },
            [this] { return cli.pausado() ? Erro::Limitado : con.api_liberada() ? Erro::Nenhum : Erro::SemConexao; }),
      cmd({[this](const std::string& ap, const std::string& cod, const Valor& v, std::function<void(Envio)> cb) {
             if (auto* f = fonte(ap)) f->comandar(cru_de(ap), cod, v, std::move(cb)); else cb(Envio::Recusado);
             sujo = true;
           },
           [this](const std::string& ap, std::function<void(bool)> cb) { ler_detalhe(ap, Prioridade::Confirmacao, std::move(cb)); },
           [this](const std::string& ap, const std::string& cod) -> Controle* {
             Aparelho* a = achar(ap);
             if (a) for (auto& c : a->controles) if (c.codigo == cod) return &c;
             return nullptr;
           },
           [this](const std::string& ap) { if (Aparelho* a = achar(ap)) a->desatualizado = true; },
           [this](const std::string& ap, const std::string& cod, bool certo) { grupo_terminou(ap, cod, certo); sujo = true; },
           [this] { sujo = true; }}),
      regra(p.relogio),
      captura(p.relogio,
              [this](bool alocar, const std::string& ap, const std::string& corpo, std::function<void(const tuya::Envelope&)> cb) {
                PedidoHttp r;
                r.post = true;
                r.url = alocar ? tuya::url_alocar(regiao.rest, ap) : tuya::url_resolver(regiao.rest, ap);
                r.corpo = corpo;
                r.prioridade = Prioridade::Foto;
                chamar(std::move(r), std::move(cb));
              }),
      camp({[this](const std::string& t) { pedir_foto(t); },
            [this] { if (!em_silencio()) p.som.campainha(cfg.volume); },
            [this] { p.som.parar(); },
            [this](const Campainha::Registro& r) {
              if (eh_espelho()) return;
              JsonDocument d;
              d["t"] = "toque";
              d["id"] = r.t.id;
              d["quando"] = r.t.quando_epoch_ms;
              d["teste"] = r.teste;
              pn.a_todos(d);
            },
            [this](const Campainha::Registro& r) {
              if (eh_espelho()) return;
              JsonDocument d;
              d["t"] = "toque";
              d["id"] = r.t.id;
              d["quando"] = p.relogio.epoch_ms();
              d["de_novo"] = true;
              pn.a_todos(d);
            }}),
      pn(p.lan, p.relogio, p.aleatorio,
         {[this] { salvar_pares(); sujo = true; },
          [this](const std::string& de, JsonObjectConst m) { lan_mensagem(de, m); },
          [this](const std::string& c) { montar(); lan_estado(&c); },
          [this] { tem_espelho = tem_espelho && pn.com_servidor(); sujo = true; },
          [this](bool certo) {
            if (portal) {
              portal->u.passo = certo ? PassoPortal::Pronto : PassoPortal::CodigoRecusado;
              if (certo) {
                portal->fechar_em = agora() + kPortalPronto;
                guardar("chave", "");  // secundário não guarda a chave
                guardar("volta", "");
                aparelhos.clear();
                comodos.clear();
              }
            }
            salvar_painel();
            aplicar_config();
            sujo = true;
          },
          [this](bool a) { assumir(a); },
          [this] {
            guardar("chave", "");
            aparelhos.clear();
            comodos.clear();
            tem_espelho = false;
            pn.papel(Papel::Sozinho);
            salvar_painel();
            aplicar_config();
            sujo = true;
          },
          [this](JsonObject d) {
            d["segredo"] = cofre("chave");
            por_campainha(d["campainha"].to<JsonObject>());
            por_casa(d["casa"].to<JsonObject>());
          },
          [this](JsonObjectConst d) {
            bool ativa = d["ativa"] | false;
            guardar("chave", ativa ? (d["segredo"] | "") : "");
            if (!ativa) return;
            auto aps = aparelhos;
            ler_campainha(d["campainha"]);
            ler_casa(d["casa"]);
            aparelhos = std::move(aps);  // o retrato vivo vale mais que o guardado
            salvar_campainha();
            salvar_casa();
          },
          [this] { return con.validado() && con.api_liberada(); },
          [this] { return nome; }}),
      clima(cli, p.relogio, p.aleatorio) {
  regra.ao_tocar([this](int64_t q) { if (!apr.ativo()) tocar(q, false); });
}

void Nucleo::Interno::iniciar() {
  carregar();
  aplicar_config();
  if (con.config() == Conexao::Config::Falta) abrir_portal();
  montar();
}

Aparelho* Nucleo::Interno::achar(const std::string& x) {
  for (auto& a : aparelhos) if (a.id == x) return &a;
  return nullptr;
}
void Nucleo::Interno::erro(const std::string& e) {
  ultimo_erro = redigir(e);
  registrar("%s", ultimo_erro.c_str());
  sujo = true;
}

void Nucleo::Interno::aplicar_config() {
  using C = Conexao::Config;
  std::string chave = cofre("chave");
  bool wifi = !cofre("wifi_ssid").empty();
  auto f = tuya::conferir_chave(chave, &regiao);
  tem_regiao = f == tuya::FormatoChave::Ok;
  if (uint32_t h = fnv1a(chave); h != chave_vista) { chave_vista = h; ++geracao; }
  C c;
  if (!wifi) c = C::Falta;
  else if (eh_espelho()) c = pn.tem_servidor() ? C::SoWifi : C::Falta;
  else if (chave.empty()) c = C::Falta;
  else c = tem_regiao ? C::Ok : C::RegiaoRuim;
  if (c == C::Ok) quer_sync = true;
  con.configurar(c);
  sujo = true;
}

// ------------------------------------------------------------------ API
void Nucleo::Interno::chamar(PedidoHttp r, std::function<void(const tuya::Envelope&)> cb, bool furar) {
  cli.pedir(std::move(r), [this, cb = std::move(cb), g = geracao](const RespostaHttp& h) {
    if (g != geracao) {  // a chave mudou no meio: não prova nem condena a nova
      tuya::Envelope velha;
      velha.falha = Falha::NaoSaiu;
      return cb(velha);
    }
    tuya::Envelope e = tuya::ler_envelope(h);
    EstadoConexao antes = con.estado();
    con.ao_resposta(e);
    if (e.falha == Falha::Limite) {
      cli.pausar(con.limitado_ate() - agora());
      quer_sync = true;  // o que ficou para trás será relido
      sync_pedido = agora() + cli.pausa_restante_s() * 1000LL + 500;
    }
    if (con.estado() == EstadoConexao::SemInternet) quer_sync = true;
    if (!e.ok() && e.falha != Falha::NaoSaiu)
      erro("Resposta com erro: http " + std::to_string(e.status) + " code " + e.codigo + " " + e.msg);
    cb(e);
    if (con.estado() != antes) sujo = true;
  }, furar);
}

void Nucleo::Interno::pedir_lista() {
  PedidoHttp r;
  r.url = tuya::url_lista(regiao.rest);
  // O teto diário não pode impedir a reconexão; as outras listas contam nele.
  r.prioridade = con.lista_essencial() ? Prioridade::Confirmacao : Prioridade::Sincronia;
  chamar(std::move(r), [this, g = geracao](const tuya::Envelope& e) {
    if (g != geracao) return;
    std::vector<ResumoAparelho> v;
    bool ok = tuya::ler_lista(e, v);
    con.ao_lista(ok);
    sujo = true;
    if (!ok) return;
    lista(kTuya, v);
    if (quer_sync) sincronizar();
  }, true);
}

IFonteAparelhos* Nucleo::Interno::fonte(const std::string& x) const {
  std::string pre = fonte_de(x);
  for (auto* f : fontes) if (f->prefixo() == pre) return f;
  return nullptr;
}

// A lista inteira de uma fonte. As das outras ficam como estão.
void Nucleo::Interno::lista(const std::string& pre, const std::vector<ResumoAparelho>& v) {
  if (eh_espelho()) return;  // quem lista é o principal
  std::vector<Aparelho> novos;
  size_t antes = 0;
  bool mudou = false;
  for (auto& a : aparelhos) antes += fonte_de(a.id) == pre;
  for (auto& r : v) {
    std::string x = com_fonte(pre, r.id);
    if (x.empty() || std::any_of(novos.begin(), novos.end(), [&](auto& y) { return y.id == x; })) continue;
    Aparelho a;
    if (Aparelho* velho = achar(x)) a = *velho;
    else {
      a.id = x;
      a.carregando = true;
      mudou = true;
      modelo_guardado(a);
      if (pre != kTuya) fila_sync.push_back(x);
    }
    if (a.nome != r.nome) mudou = true;
    a.nome = r.nome;
    a.categoria = r.categoria;
    a.categoria_nome = r.categoria_nome;
    a.online = r.online && !sumiu_em.count(x);  // está na lista, mas o detail diz que não existe
    vestir(a);
    novos.push_back(std::move(a));
  }
  mudou = mudou || novos.size() != antes;
  for (auto& a : aparelhos)  // o cofre é pequeno: não guarda o modelo de quem saiu
    if (fonte_de(a.id) == pre && std::none_of(novos.begin(), novos.end(), [&](auto& y) { return y.id == a.id; })) esquecer_modelo(a.id);
  std::vector<Aparelho> todos;
  for (auto* f : fontes)  // Tuya primeiro, sempre na mesma ordem
    for (auto& a : f->prefixo() == pre ? novos : aparelhos)
      if (fonte_de(a.id) == f->prefixo()) todos.push_back(a);
  aparelhos = std::move(todos);
  if (mudou) salvar_casa();
  sujo = true;
}
void Nucleo::Interno::valor(const std::string& pre, const std::string& cru, const std::string& cod, const Valor& v, int64_t quando) {
  std::string x = com_fonte(pre, cru);
  if (eh_espelho()) return;
  if (Aparelho* a = achar(x)) valor(*a, cod, v, quando, true);
  EventoNuvem ev{x, cod, v, quando};
  apr.evento(agora(), ev);
  regra.evento(ev);
}
void Nucleo::Interno::online(const std::string& pre, const std::string& cru, bool on) {
  if (eh_espelho()) return;
  if (Aparelho* a = achar(com_fonte(pre, cru)); a && a->online != on) { a->online = on; sujo = true; }
}

void Nucleo::Interno::sincronizar() {
  quer_sync = false;
  ultimo_sync = agora();
  sync_pedido = -1;
  fila_sync.clear();
  for (auto& a : aparelhos) if (!a.oculto || a.id == campainha_id) fila_sync.push_back(a.id);
  sync_prox = agora();
}

void Nucleo::Interno::passo_sync() {
  Ms t = agora();
  if (sync_pedido >= 0 && t >= sync_pedido && con.api_liberada()) {
    sync_pedido = -1;
    quer_sync = true;
    pedir_lista();
  }
  if (fila_sync.empty()) { reler_modelos = false; return; }
  if (t < sync_prox) return;
  auto it = std::find_if(fila_sync.begin(), fila_sync.end(), [&](auto& x) { auto* f = fonte(x); return !f || f->situacao() != Erro::SemConexao; });
  if (it == fila_sync.end()) return;
  std::string x = *it;
  fila_sync.erase(it);
  Aparelho* a = achar(x);
  if (!a || !fonte(x)) return;
  sync_prox = t + kEntreAparelhos;
  int64_t e = p.relogio.epoch_ms();
  auto m = modelo_em.find(x);
  if (a->carregando || reler_modelos || m == modelo_em.end() || (e > 0 && e - m->second > kModeloValeMs)) ler_modelo(x);
  ler_detalhe(x, Prioridade::Sincronia, [](bool) {});
}

void Nucleo::Interno::ler_modelo(const std::string& x) {
  fonte(x)->modelo(cru_de(x), [this, x](IFonteAparelhos::Modelo m) {
    using M = IFonteAparelhos::Modelo;
    Aparelho* a = achar(x);
    if (!a || m.situacao == M::Depois) return;
    sujo = true;
    a->carregando = false;
    if (m.situacao == M::NaoTem) return;
    for (auto& c : m.controles)
      if (const Controle* v = achar_controle(*a, c.codigo)) {
        c.confirmado = v->confirmado;
        c.desejado = v->desejado;
        c.fase = v->fase;
        c.carimbo_ms = v->carimbo_ms;
        c.atualizado_ms = v->atualizado_ms;
        c.visto = v->visto;
        c.velho = v->velho;
      }
    a->controles = std::move(m.controles);
    vestir(*a);
    modelo_em[x] = p.relogio.epoch_ms();
    guardar_modelo(*a);
  });
}

void Nucleo::Interno::ler_detalhe(const std::string& x, Prioridade prio, std::function<void(bool)> cb) {
  auto* f = fonte(x);
  if (!f) return cb(false);
  f->detalhe(cru_de(x), prio, [this, x, cb = std::move(cb)](IFonteAparelhos::Detalhe d) {
    Aparelho* a = achar(x);
    bool ok = a && d.veio;
    if (ok && !d.existe) {  // some da lista só depois de uma lista nova
      ok = false;
      a->online = false;
      a->carregando = false;
      if (!sumiu_em.count(x) || agora() - sumiu_em[x] > 3600000) {
        sumiu_em[x] = agora();
        if (fonte_de(x) == kTuya) pedir_lista();
      }
    }
    if (ok) {
      a->desatualizado = false;
      sumiu_em.erase(x);
      if (d.online) a->online = *d.online;
      for (auto& [cod, v] : d.valores) valor(*a, cod, v, d.quando_ms, false);
    }
    sujo = true;
    cb(ok);
  });
}

// Vale o mais novo: "time" do aviso contra "t" da leitura.
void Nucleo::Interno::valor(Aparelho& a, const std::string& cod, const Valor& v, int64_t quando, bool informado) {
  for (auto& c : a.controles) {
    if (c.codigo != cod) continue;
    if (quando > 0 && quando < c.carimbo_ms) return;
    if (quando > 0) c.carimbo_ms = quando;
    // A leitura do "detail" é a última que a nuvem guardou: só prova novidade se o valor mudou.
    if (c.confirmado && c.confirmado != v) informado = true;
    if (informado || c.visto < 0) {
      int64_t e = p.relogio.epoch_ms();
      c.visto = agora() - (quando > 0 && e > quando ? e - quando : 0);
      c.atualizado_ms = informado ? quando : 0;
      sujo = true;
    }
    if (c.confirmado != v) sujo = true;
    c.confirmado = v;
    cmd.ao_valor(agora(), a.id, cod, v);
    return;
  }
}

bool Nucleo::Interno::envelhecer() {
  if (eh_espelho()) return false;  // quem sabe é o principal
  bool mudou = false;
  for (auto& a : aparelhos)
    for (auto& c : a.controles) {
      if (c.tipo != TipoControle::SoLeitura || !c.confirmado) continue;
      bool v = agora() - c.visto > kLeituraVale;
      if (v != c.velho) { c.velho = v; mudou = true; }
    }
  return mudou;
}

// ------------------------------------------------------------------ avisos ao vivo
void Nucleo::Interno::ws_texto(const std::string& t) {
  if (t.size() > kWsMaxBytes) { ++ev_fora; sujo = true; return; }
  using T = tuya::MensagemWs::Tipo;
  tuya::MensagemWs m = tuya::ler_ws(t);
  m.aparelho_id = com_fonte(kTuya, m.aparelho_id);
  if (m.tipo == T::Invalida) { ++ev_fora; sujo = true; return; }
  if (m.tipo == T::Erro) { erro("O servidor de avisos informou um erro"); return; }
  ++ev_total;
  sujo = true;
  if (m.tipo == T::Desconhecida) {
    ++ev_desc;
    registrar("Aviso desconhecido: tipo %s, aparelho %s, %u bytes", m.tipo_evento.c_str(), id_curto(m.aparelho_id).c_str(), (unsigned)t.size());
    return;
  }
  con.ao_ws_evento();
  Aparelho* a = achar(m.aparelho_id);
  if (m.tipo == T::Online) {
    if (!a) { ++ev_desc; return; }
    bool voltou = m.online && !a->online;
    a->online = m.online;
    if (voltou && a->id != campainha_id && std::find(fila_sync.begin(), fila_sync.end(), a->id) == fila_sync.end())
      fila_sync.push_back(a->id);
    return;
  }
  for (auto& e : m.eventos) {
    bool conhecido = a && achar_controle(*a, e.codigo);
    if (!conhecido) ++ev_desc;
    if (m.aparelho_id == campainha_id || !conhecido) {
      const char* tipo = std::holds_alternative<bool>(e.valor) ? "bool" : std::holds_alternative<int64_t>(e.valor) ? "numero" : "texto";
      size_t n = std::holds_alternative<std::string>(e.valor) ? std::get<std::string>(e.valor).size() : 0;
      registrar("Aviso de %s: codigo %s, %s, %u letras", id_curto(m.aparelho_id).c_str(), e.codigo.c_str(), tipo, (unsigned)n);
      if (agora() < diag_ate) {
        JsonDocument d;
        por_valor(d.to<JsonVariant>(), e.valor);
        std::string s;
        serializeJson(d, s);
        registrar("  valor (diagnostico): %.200s", s.c_str());
      }
    }
    if (a) valor(*a, e.codigo, e.valor, e.quando_ms, true);
    EventoNuvem ev{m.aparelho_id, e.codigo, e.valor, e.quando_ms};
    apr.evento(agora(), ev);
    regra.evento(ev);
    a = achar(m.aparelho_id);
  }
}

// ------------------------------------------------------------------ campainha e foto
bool Nucleo::Interno::em_silencio() const {
  int64_t e = p.relogio.epoch_ms();
  if (!cfg.silencio.ativo || e <= 0) return false;
  int de = minutos_do_dia(cfg.silencio.de), ate = minutos_do_dia(cfg.silencio.ate);
  int m = (int)(((e / 60000 + cfg.fuso_min) % 1440 + 1440) % 1440);
  if (de < 0 || ate < 0 || de == ate) return false;
  return de < ate ? m >= de && m < ate : m >= de || m < ate;
}

void Nucleo::Interno::tocar(int64_t quando, bool teste) {
  int64_t e = p.relogio.epoch_ms();
  camp.tocar(agora(), quando > 0 ? quando : e, teste, "t-" + hex_aleatorio(p.aleatorio, 4));
  sujo = true;
}

void Nucleo::Interno::por_foto(const std::string& t, EstadoFoto e, MotivoSemFoto m, std::shared_ptr<Imagem> img) {
  camp.foto(agora(), t, e, m, std::move(img));
  sujo = true;
  if (eh_espelho() || e == EstadoFoto::Pronta) return;  // a pronta segue como arquivo
  JsonDocument d;
  d["t"] = "foto";
  d["id"] = t;
  d["estado"] = (int)e;
  d["motivo"] = (int)m;
  pn.a_todos(d);
}

void Nucleo::Interno::pedir_foto(const std::string& t) {
  if (eh_espelho() || !cfg.pede_foto) return;
  auto nao = [&](MotivoSemFoto m) { por_foto(t, EstadoFoto::Indisponivel, m); };
  if (foto_permitida != true) return nao(MotivoSemFoto::SemConsentimento);
  if (campainha_id.empty() || fonte_de(campainha_id) != kTuya) return nao(MotivoSemFoto::SemCampainha);
  if (cli.pausado()) return nao(MotivoSemFoto::Limite);
  if (!con.api_liberada()) return nao(MotivoSemFoto::SemConexao);
  if (captura.ativo() && foto_toque != t) {
    captura.cancelar();
    por_foto(foto_toque, EstadoFoto::Indisponivel, MotivoSemFoto::TempoEsgotado);
  }
  foto_toque = t;
  captura.pedir(cru_de(campainha_id), [this, t](const IFonteFoto::Resultado& r) {
    por_foto(t, r.estado, r.motivo);
    if (r.estado == EstadoFoto::Baixando) baixar_foto(t, r.url);
  });
}

void Nucleo::Interno::baixar_foto(const std::string& t, const std::string& url) {
  PedidoHttp r;
  r.url = url;
  r.com_chave = false;
  r.limite_ms = kFotoBaixarLimite;
  r.max_bytes = kFotoMaxBytes;
  r.prioridade = Prioridade::Foto;
  cli.pedir(std::move(r), [this, t](const RespostaHttp& h) {
    if (h.status != 200 || h.corpo.empty() || h.corpo.size() > kFotoMaxBytes) {
      erro("Foto nao baixou: http " + std::to_string(h.status));
      return por_foto(t, EstadoFoto::Indisponivel, MotivoSemFoto::ErroBaixar);
    }
    abrir_foto(t, h.corpo);
  });
}

void Nucleo::Interno::abrir_foto(const std::string& t, std::vector<uint8_t> jpeg) {
  InfoJpeg i = ler_info_jpeg(jpeg.data(), jpeg.size());
  registrar("Foto: %u bytes, %dx%d, %s", (unsigned)jpeg.size(), i.largura, i.altura, i.baseline ? "baseline" : "nao baseline");
  if (!i.valido) return por_foto(t, EstadoFoto::Indisponivel, MotivoSemFoto::ErroBaixar);
  auto img = std::make_shared<Imagem>();
  int l, a;
  if (!i.baseline || i.largura > kJpegMaxL || i.altura > kJpegMaxA || !caber(i.largura, i.altura, kFotoMaxL, kFotoMaxA, l, a) ||
      !p.jpeg.decodificar(jpeg, kFotoMaxL, kFotoMaxA, img->pixels, img->largura, img->altura) || img->largura <= 0 ||
      img->pixels.size() != (size_t)img->largura * img->altura)
    return por_foto(t, EstadoFoto::Indisponivel, MotivoSemFoto::FormatoNaoSuportado);
  por_foto(t, EstadoFoto::Pronta, MotivoSemFoto::Nenhum, std::move(img));
  if (!eh_espelho()) lan_foto(t, jpeg);
}

void Nucleo::Interno::passo_clima() {
  EstadoConexao e = ui.conexao.estado;
  if (!cidade_pedida.empty() && !portal && (e == EstadoConexao::Pronto || e == EstadoConexao::SemTempoReal)) {
    Intencao i;
    i.tipo = Intencao::Tipo::BuscarCidade;
    i.nome = cidade_pedida;
    cidade_pedida.clear();
    executar(i, false);
  }
  if (eh_espelho()) return;  // vem do principal
  // Sem hora certa não dá para conferir a validade do certificado.
  bool livre = con.wifi() && !portal && p.relogio.epoch_ms() > 0 && !camp.aberto() && !captura.ativo();
  if (clima.passo(livre)) sujo = true;
}

void Nucleo::Interno::ajustar_brilho() {
  int b = cfg.brilho;
  bool quieto = em_silencio();
  if (camp.aberto()) b = quieto ? 20 : std::max(cfg.brilho, 80);
  else if (repouso) b = quieto ? 2 : std::max(3, cfg.brilho / 8);
  if (b != brilho_atual) { brilho_atual = b; p.tela.brilho(b); }
}

// ------------------------------------------------------------------ volta
void Nucleo::Interno::passo() {
  Ms t = agora();
  con.passo();
  EstadoConexao e = con.estado();
  bool nuvem_ok = con.api_liberada() || e == EstadoConexao::Limitado;
  cli.bloquear(!nuvem_ok);
  cli.passo();
  cmd.passo(t);
  captura.passo();
  camp.passo(t);
  if (apr.passo(t)) sujo = true;
  passo_sync();
  if (!eh_espelho()) for (auto* f : fontes) f->passo();
  pn.passo();
  lan_passo();
  passo_portal();
  passo_guardar();
  passo_clima();
  ajustar_brilho();
  if (e == EstadoConexao::ChaveInvalida && cmd.algum()) cmd.esquecer(std::string(kTuya) + ":");
  if (ficou_sem && t >= ficou_sem_ate) { ficou_sem.reset(); sujo = true; }
  if (grupo_aviso && t >= grupo_ate) { grupo_aviso.reset(); sujo = true; }
  if (diag_ate && t >= diag_ate) { diag_ate = 0; sujo = true; }
  Visto v{con.estado(), con.desatualizado(), con.conectando_avisos(), camp.rev(), pn.recusadas(), em_silencio()};
  if (v != visto) { visto = v; sujo = true; }
  // Contagens visíveis mudam uma vez por segundo; o relógio, uma vez por minuto.
  int64_t seg = t / 1000, min = p.relogio.epoch_ms() / 60000;
  bool contando = camp.aberto() || portal || ui.conexao.nova_tentativa_s;
  if (min != ultimo_min || (seg != ultimo_seg && (contando || (eh_espelho() && !pn.com_servidor())))) sujo = true;
  ultimo_seg = seg;
  ultimo_min = min;
  if (envelhecer()) sujo = true;
  if (sujo) montar();
  ui.hora_ms = p.relogio.epoch_ms();
  if (ui.campainha.toque && camp.aberto()) ui.campainha.toque->ha_s = (int)(camp.aberto()->ha_ms(t) / 1000);
}

// ------------------------------------------------------------------ fachada
Nucleo::Nucleo(Portas portas) : portas_(portas), p_(std::make_unique<Interno>(portas)) {}
Nucleo::~Nucleo() = default;
void Nucleo::acrescentar_fonte(IFonteAparelhos& f) {
  fontes_.push_back(&f);
  p_->fontes.push_back(&f);
}
void Nucleo::iniciar() {
  p_->iniciar();
  for (auto* f : fontes_) f->iniciar(*p_);
}
void Nucleo::passo() {
  p_->passo();
  if (p_->quer_zerar) {
    uint32_t rev = p_->ui.rev;
    p_->con.configurar(Conexao::Config::Falta);
    portas_.rede.fechar_portal();
    portas_.som.parar();
    portas_.lan.servir(false, "");
    portas_.lan.seguir({});
    portas_.cofre.apagar_tudo();
    p_ = std::make_unique<Interno>(portas_);
    p_->ui.rev = rev;
    for (auto* f : fontes_) p_->fontes.push_back(f);
    iniciar();
  }
}
void Nucleo::ao_wifi(ResultadoWifi r) { p_->ao_wifi(r); }
void Nucleo::ao_http(RespostaHttp r) { p_->cli.ao_http(r); }
void Nucleo::ao_ws(SituacaoWs s, int c) {
  if (s == SituacaoWs::Abriu) p_->con.ao_ws_abriu(); else p_->con.ao_ws_fechou(c);
  p_->sujo = true;
}
void Nucleo::ao_ws_texto(const std::string& t) { p_->ws_texto(t); }
void Nucleo::ao_lan(const std::string& de, const std::string& q) { p_->pn.ao_lan(de, q); }
void Nucleo::ao_portal(const DadosPortal& d) { p_->ao_portal(d); }
Erro Nucleo::executar(const Intencao& i) {
  Erro e = p_->executar(i, false);
  p_->montar();
  return e;
}
void Nucleo::definir_repouso(bool r) { p_->repouso = r; }
const EstadoUi& Nucleo::estado() const { return p_->ui; }
std::shared_ptr<const Imagem> Nucleo::foto(const std::string& t) const {
  auto* r = p_->camp.achar(t);
  return r ? r->imagem : nullptr;
}
}  // namespace casa
