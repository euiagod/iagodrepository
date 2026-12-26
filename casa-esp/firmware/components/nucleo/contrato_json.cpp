#include "contrato_json.h"
#include <algorithm>
#include "decks.h"
#include "texto.h"

namespace casa {
namespace {
const char* const kEstadoConexao[] = {"sem_configuracao", "conectando_wifi", "sem_wifi", "acertando_hora", "sem_internet", "validando", "chave_invalida", "regiao_desconhecida", "limitado", "sem_tempo_real", "sem_principal", "pronto"};
const char* const kFaseComando[] = {"ocioso", "enviando", "aguardando", "falhou", "sem_confirmacao"};
const char* const kTipoControle[] = {"liga", "faixa", "opcao", "so_leitura", "cor"};
const char* const kTipoLeitura[] = {"temperatura", "umidade", "bateria"};
const char* const kEstadoFoto[] = {"nenhuma", "pedindo", "aguardando", "baixando", "pronta", "indisponivel"};
const char* const kMotivoSemFoto[] = {nullptr, "sem_consentimento", "sem_campainha", "recusada", "tempo_esgotado", "erro_baixar", "formato_nao_suportado", "sem_conexao", "limite"};
const char* const kPapel[] = {"sozinho", "principal", "secundario"};
const char* const kComparacao[] = {"qualquer_mudanca", "igual", "subiu"};
const char* const kPassoPortal[] = {"esperando", "testando", "senha_wifi_errada", "chave_recusada", "regiao_desconhecida", "sem_internet", "codigo_recusado", "nao_salvou", "pronto"};
const char* const kFaseAprendizado[] = {"silencio", "aperte", "nada_chegou", "escolher"};
const char* const kTipoAviso[] = {"sem_wifi", "sem_internet", "sem_principal", "limitado", "sem_tempo_real", "campainha_nao_configurada", "campainha_sem_sinal", "ficou_sem_conexao", "grupo_parcial", "nao_salvou"};
const char* const kCeu[] = {"desconhecido", "limpo", "parcial", "nublado", "neblina", "garoa", "chuva", "neve", "tempestade"};
const char* const kBuscaCidade[] = {"nenhuma", "buscando", "escolher", "nada_encontrado", "falhou"};
const char* const kCena[] = {"claro", "cinema", "noite"};
const char* const kCiclo[] = {"parado", "pendente", "confirmado", "falhou"};
const char* const kErro[] = {nullptr, "json_invalido", "versao", "tipo_desconhecido", "aparelho_desconhecido", "controle_desconhecido", "valor_fora_da_faixa", "aparelho_sem_sinal", "sem_conexao", "limitado", "so_no_principal", "campo_invalido"};
const char* const kIntencaoTipo[] = {"definir", "apagar_tudo", "silenciar", "fechar_toque", "testar_campainha", "escolher_campainha", "aprender_campainha", "salvar_regra_toque", "permitir_foto", "criar_comodo", "renomear_comodo", "apagar_comodo", "organizar", "configurar_painel", "definir_silencio", "atualizar_aparelhos", "tentar_de_novo", "mostrar_codigo_pareamento", "definir_reserva", "remover_painel", "modo_diagnostico", "abrir_portal", "fechar_portal", "apagar_configuracao", "salvar_deck", "buscar_cidade", "escolher_cidade", "definir_sensor", "ver_toque", "aplicar_cena"};
template <class E, size_t N>
bool achar(const char* const (&t)[N], const char* s, E& e) {
  if (!s) return false;
  for (size_t i = 0; i < N; ++i)
    if (t[i] && !strcmp(t[i], s)) { e = (E)i; return true; }
  return false;
}
}  // namespace
const char* nome(EstadoConexao e) { return kEstadoConexao[(int)e]; }
const char* nome(FaseComando e) { return kFaseComando[(int)e]; }
const char* nome(TipoControle e) { return kTipoControle[(int)e]; }
const char* nome(EstadoFoto e) { return kEstadoFoto[(int)e]; }
const char* nome(MotivoSemFoto e) { return kMotivoSemFoto[(int)e]; }
const char* nome(Papel e) { return kPapel[(int)e]; }
const char* nome(Comparacao e) { return kComparacao[(int)e]; }
const char* nome(PassoPortal e) { return kPassoPortal[(int)e]; }
const char* nome(FaseAprendizado e) { return kFaseAprendizado[(int)e]; }
const char* nome(TipoAviso e) { return kTipoAviso[(int)e]; }
const char* nome(TempoCeu e) { return kCeu[(int)e]; }
const char* nome(BuscaCidade e) { return kBuscaCidade[(int)e]; }
const char* nome(Ciclo e) { return kCiclo[(int)e]; }
const char* nome(Erro e) { return kErro[(int)e]; }
const char* nome(Intencao::Tipo e) { return kIntencaoTipo[(int)e]; }

void por_valor(JsonVariant v, const std::optional<Valor>& x) {
  if (!x) { v.set(nullptr); return; }
  std::visit([&](auto& y) { v.set(y); }, *x);
}
std::optional<Valor> ler_valor(JsonVariantConst v) {
  if (v.is<bool>()) return Valor(v.as<bool>());
  if (v.is<int64_t>()) return Valor(v.as<int64_t>());
  if (v.is<const char*>()) return Valor(std::string(v.as<const char*>()));
  return std::nullopt;
}

void por(JsonObject o, const Leitura& l) {
  o["tipo"] = kTipoLeitura[(int)l.tipo];
  o["codigo"] = l.codigo;
  o["texto"] = l.texto;
  o["atualizado_ms"] = l.atualizado_ms;
  o["velha"] = l.velha;
}
void por(JsonObject o, const Aparelho& a) {
  o["id"] = a.id;
  o["nome"] = a.nome;
  o["categoria"] = a.categoria;
  o["icone"] = a.icone;
  o["comodo_id"] = a.comodo_id;
  o["online"] = a.online;
  o["oculto"] = a.oculto;
  o["fora_do_apagar_tudo"] = a.fora_do_apagar_tudo;
  o["desatualizado"] = a.desatualizado;
  o["carregando"] = a.carregando;
  o["principal"] = a.principal;
  if (auto b = brilho_pct(a)) o["brilho_pct"] = *b; else o["brilho_pct"] = nullptr;
  Luz z = luz(a);
  JsonObject lz = o["luz"].to<JsonObject>();  // código de cada capacidade; ausente = o aparelho não tem
  if (z.liga) lz["liga"] = z.liga->codigo;
  if (z.brilho) lz["brilho"] = z.brilho->codigo;
  if (z.branco) lz["branco"] = z.branco->codigo;
  if (z.cor) {
    lz["cor"] = z.cor->codigo;
    Cor k = *cor_atual(*z.cor);
    lz["h"] = k.h; lz["s"] = k.s; lz["v"] = k.v;
  }
  JsonArray ls = o["leituras"].to<JsonArray>();
  for (auto& l : leituras(a)) por(ls.add<JsonObject>(), l);
  JsonArray cs = o["controles"].to<JsonArray>();
  for (auto& c : a.controles) {
    JsonObject j = cs.add<JsonObject>();
    j["codigo"] = c.codigo;
    j["nome"] = c.nome;
    j["tipo"] = nome(c.tipo);
    if (c.numerico) { j["escala"] = c.escala; j["unidade"] = c.unidade; }
    if (c.atualizado_ms) j["atualizado_ms"] = c.atualizado_ms;
    if (c.velho) j["velho"] = true;
    if (c.tipo == TipoControle::Faixa) { j["min"] = c.minimo; j["max"] = c.maximo; j["passo"] = c.passo; }
    if (c.tipo == TipoControle::Opcao) {
      JsonArray ops = j["opcoes"].to<JsonArray>();
      for (auto& s : c.opcoes) ops.add(s);
    }
    por_valor(j["confirmado"].to<JsonVariant>(), c.confirmado);
    por_valor(j["desejado"].to<JsonVariant>(), c.desejado);
    j["fase"] = nome(c.fase);
    j["ciclo"] = nome(ciclo(c));
  }
}
bool ler(JsonObjectConst o, Aparelho& a) {
  a = {};
  a.id = o["id"] | "";
  if (a.id.empty()) return false;
  a.nome = o["nome"] | "";
  a.categoria = o["categoria"] | "";
  a.icone = o["icone"] | "outro";
  a.comodo_id = o["comodo_id"] | "";
  a.online = o["online"] | false;
  a.oculto = o["oculto"] | false;
  a.fora_do_apagar_tudo = o["fora_do_apagar_tudo"] | false;
  a.desatualizado = o["desatualizado"] | false;
  a.carregando = o["carregando"] | false;
  a.principal = o["principal"] | "";
  for (JsonObjectConst j : o["controles"].as<JsonArrayConst>()) {
    Controle c;
    c.codigo = j["codigo"] | "";
    c.nome = j["nome"] | "";
    achar(kTipoControle, j["tipo"], c.tipo);
    c.minimo = j["min"] | (int64_t)0;
    c.maximo = j["max"] | (int64_t)0;
    c.numerico = j["escala"].is<int>();
    c.escala = j["escala"] | 0;
    c.unidade = j["unidade"] | "";
    c.atualizado_ms = j["atualizado_ms"] | (int64_t)0;
    c.velho = j["velho"] | false;
    c.passo = j["passo"] | (int64_t)1;
    for (JsonVariantConst s : j["opcoes"].as<JsonArrayConst>()) c.opcoes.push_back(s | "");
    c.confirmado = ler_valor(j["confirmado"]);
    c.desejado = ler_valor(j["desejado"]);
    achar(kFaseComando, j["fase"], c.fase);
    c.recem = !strcmp(j["ciclo"] | "", "confirmado");
    a.controles.push_back(std::move(c));
  }
  return true;
}

void por(JsonObject o, const ComodoUi& c) {
  o["id"] = c.id;
  o["nome"] = c.nome;
  o["ordem"] = c.ordem;
  o["ligados"] = c.ligados;
  o["desconhecidos"] = c.desconhecidos;
  o["sem_sinal"] = c.sem_sinal;
  o["sensor_id"] = c.sensor_id;
  if (c.temperatura) por(o["temperatura"].to<JsonObject>(), *c.temperatura); else o["temperatura"] = nullptr;
  if (c.umidade) por(o["umidade"].to<JsonObject>(), *c.umidade); else o["umidade"] = nullptr;
}
void ler(JsonObjectConst o, ComodoUi& c) {
  c.id = o["id"] | "";
  c.nome = o["nome"] | "";
  c.ordem = o["ordem"] | 0;
  c.sensor_id = o["sensor_id"] | "";
  c.ligados = o["ligados"] | 0;
  c.desconhecidos = o["desconhecidos"] | 0;
  c.sem_sinal = o["sem_sinal"] | 0;
}

namespace {
void por_foto(JsonObject f, const FotoUi& x) {
  f["estado"] = nome(x.estado);
  f["motivo"] = nome(x.motivo);
  f["largura"] = x.largura;
  f["altura"] = x.altura;
}
void por_toque(JsonObject o, const ToqueUi& t) {
  o["id"] = t.id;
  o["quando_ms"] = t.quando_ms;
  o["ha_s"] = t.ha_s;
  o["repeticoes"] = t.repeticoes;
  o["teste"] = t.teste;
  o["som"] = t.som;
  o["visto"] = t.visto;
  por_foto(o["foto"].to<JsonObject>(), t.foto);
}
}  // namespace

void por(JsonObject o, const CampainhaUi& c, bool com_toque) {
  o["configurada"] = c.configurada;
  if (c.aparelho_id.empty()) o["aparelho_id"] = nullptr; else o["aparelho_id"] = c.aparelho_id;
  if (c.online) o["online"] = *c.online; else o["online"] = nullptr;
  if (c.fonte.empty()) o["fonte"] = nullptr; else o["fonte"] = c.fonte;
  if (c.foto_permitida) o["foto_permitida"] = *c.foto_permitida; else o["foto_permitida"] = nullptr;
  if (c.aprendizado) {
    JsonObject a = o["aprendizado"].to<JsonObject>();
    a["passo"] = c.aprendizado->passo;
    a["total"] = c.aprendizado->total;
    a["fase"] = nome(c.aprendizado->fase);
    JsonArray cs = a["candidatos"].to<JsonArray>();
    for (auto& x : c.aprendizado->candidatos) {
      JsonObject j = cs.add<JsonObject>();
      j["aparelho_id"] = x.aparelho_id;
      j["codigo"] = x.codigo;
      j["vezes"] = x.vezes;
      j["comparacao"] = nome(x.comparacao);
    }
  } else {
    o["aprendizado"] = nullptr;
  }
  if (!com_toque) return;
  if (c.toque) por_toque(o["toque"].to<JsonObject>(), *c.toque); else o["toque"] = nullptr;
}
void ler(JsonObjectConst o, CampainhaUi& c) {
  c = {};
  c.configurada = o["configurada"] | false;
  c.aparelho_id = o["aparelho_id"] | "";
  if (o["online"].is<bool>()) c.online = o["online"].as<bool>();
  c.fonte = o["fonte"] | "";
  if (o["foto_permitida"].is<bool>()) c.foto_permitida = o["foto_permitida"].as<bool>();
  if (JsonObjectConst a = o["aprendizado"]; a) {
    AprendizadoUi x;
    x.passo = a["passo"] | 1;
    x.total = a["total"] | 3;
    achar(kFaseAprendizado, a["fase"], x.fase);
    for (JsonObjectConst j : a["candidatos"].as<JsonArrayConst>()) {
      Candidato k;
      k.aparelho_id = j["aparelho_id"] | "";
      k.codigo = j["codigo"] | "";
      k.vezes = j["vezes"] | 0;
      achar(kComparacao, j["comparacao"], k.comparacao);
      x.candidatos.push_back(std::move(k));
    }
    c.aprendizado = std::move(x);
  }
}

void por(JsonObject o, const ClimaUi& c) {
  o["configurado"] = c.configurado;
  o["valido"] = c.valido;
  o["cidade"] = c.cidade;
  if (c.valido) { o["graus"] = c.graus; o["ceu"] = nome(c.ceu); o["dia"] = c.dia; }
  if (c.valido && !c.dias.empty()) {
    JsonArray ds = o["dias"].to<JsonArray>();
    for (auto& x : c.dias) { JsonObject j = ds.add<JsonObject>(); j["semana"] = x.semana; j["min"] = x.minima; j["max"] = x.maxima; j["ceu"] = nome(x.ceu); }
  }
  o["busca"] = nome(c.busca);
  JsonArray v = o["cidades"].to<JsonArray>();
  for (auto& x : c.cidades) { JsonObject j = v.add<JsonObject>(); j["nome"] = x.nome; j["regiao"] = x.regiao; }
}
void ler(JsonObjectConst o, ClimaUi& c) {
  c = {};
  c.configurado = o["configurado"] | false;
  c.valido = o["valido"] | false;
  c.cidade = o["cidade"] | "";
  c.graus = o["graus"] | 0;
  achar(kCeu, o["ceu"], c.ceu);
  c.dia = o["dia"] | true;
  achar(kBuscaCidade, o["busca"], c.busca);
  for (JsonObjectConst j : o["dias"].as<JsonArrayConst>()) {
    ClimaUi::Dia x;
    x.semana = std::clamp(j["semana"] | 0, 0, 6);
    x.minima = j["min"] | 0;
    x.maxima = j["max"] | 0;
    achar(kCeu, j["ceu"], x.ceu);
    c.dias.push_back(x);
  }
  for (JsonObjectConst j : o["cidades"].as<JsonArrayConst>()) c.cidades.push_back({j["nome"] | "", j["regiao"] | ""});
}

void por(JsonObject o, const ConexaoUi& c) {
  o["estado"] = nome(c.estado);
  o["tempo_real"] = c.tempo_real;
  o["conectando_avisos"] = c.conectando_avisos;
  o["desatualizado"] = c.desatualizado;
  if (c.nova_tentativa_s) o["nova_tentativa_s"] = *c.nova_tentativa_s; else o["nova_tentativa_s"] = nullptr;
  if (c.regiao.empty()) o["regiao"] = nullptr; else o["regiao"] = c.regiao;
  o["pedidos_hoje"] = c.pedidos_hoje;
}
void ler(JsonObjectConst o, ConexaoUi& c) {
  c = {};
  achar(kEstadoConexao, o["estado"], c.estado);
  c.tempo_real = o["tempo_real"] | false;
  c.conectando_avisos = o["conectando_avisos"] | false;
  c.desatualizado = o["desatualizado"] | false;
  if (o["nova_tentativa_s"].is<int>()) c.nova_tentativa_s = o["nova_tentativa_s"].as<int>();
  c.regiao = o["regiao"] | "";
  c.pedidos_hoje = o["pedidos_hoje"] | 0;
}

void por(JsonObject o, const Aviso& a) {
  o["tipo"] = nome(a.tipo);
  JsonObject d = o["dados"].to<JsonObject>();
  if (a.tipo == TipoAviso::FicouSemConexao) { d["de_ms"] = a.de_ms; d["ate_ms"] = a.ate_ms; }
  if (a.tipo == TipoAviso::GrupoParcial) { d["ok"] = a.ok; d["total"] = a.total; d["nome"] = a.nome; if (a.cena) d["cena"] = kCena[(int)*a.cena]; }
  if (a.tipo == TipoAviso::Limitado) d["segundos"] = a.segundos;
  if (a.tipo == TipoAviso::SemPrincipal) d["nome"] = a.nome;
}
bool ler(JsonObjectConst o, Aviso& a) {
  a = {};
  if (!achar(kTipoAviso, o["tipo"], a.tipo)) return false;
  JsonObjectConst d = o["dados"];
  a.de_ms = d["de_ms"] | (int64_t)0;
  a.ate_ms = d["ate_ms"] | (int64_t)0;
  a.ok = d["ok"] | 0;
  a.total = d["total"] | 0;
  a.segundos = d["segundos"] | 0;
  a.nome = d["nome"] | "";
  if (Cena x; achar(kCena, d["cena"], x)) a.cena = x;
  return true;
}

std::string estado_para_json(const EstadoUi& e) {
  JsonDocument d;
  d["v"] = kVersaoContrato;
  d["rev"] = e.rev;
  d["hora_ms"] = e.hora_ms;
  d["modo"] = e.configuracao ? "configuracao" : "operacao";
  JsonObject p = d["painel"].to<JsonObject>();
  p["id"] = e.painel_id;
  p["nome"] = e.painel_nome;
  p["papel"] = nome(e.papel);
  p["comodo_id"] = e.painel_comodo_id;
  p["assumiu"] = e.assumiu;
  por(d["conexao"].to<JsonObject>(), e.conexao);
  JsonArray cs = d["comodos"].to<JsonArray>();
  for (auto& c : e.comodos) por(cs.add<JsonObject>(), c);
  JsonArray as = d["aparelhos"].to<JsonArray>();
  for (auto& a : e.aparelhos) por(as.add<JsonObject>(), a);
  JsonArray dk = d["decks"].to<JsonArray>();
  for (auto& x : e.decks) por(dk.add<JsonObject>(), x);
  por(d["clima"].to<JsonObject>(), e.clima);
  por(d["campainha"].to<JsonObject>(), e.campainha, true);
  JsonArray hs = d["historico"].to<JsonArray>();
  for (auto& t : e.historico) por_toque(hs.add<JsonObject>(), t);
  if (e.portal) {
    JsonObject o = d["portal"].to<JsonObject>();
    o["passo"] = nome(e.portal->passo);
    o["rede"] = e.portal->rede;
    o["senha"] = e.portal->senha;
    o["expira_s"] = e.portal->expira_s;
    o["encontrados"] = e.portal->encontrados;
  } else {
    d["portal"] = nullptr;
  }
  JsonArray os = d["outros_paineis"].to<JsonArray>();
  for (auto& x : e.outros_paineis) {
    JsonObject o = os.add<JsonObject>();
    o["id"] = x.id;
    o["nome"] = x.nome;
    o["papel"] = nome(x.papel);
    o["ligado"] = x.ligado;
    o["reserva"] = x.reserva;
  }
  if (e.codigo_pareamento) d["codigo_pareamento"] = *e.codigo_pareamento; else d["codigo_pareamento"] = nullptr;
  JsonObject g = d["painel_cfg"].to<JsonObject>();
  g["brilho"] = e.painel_cfg.brilho;
  g["volume"] = e.painel_cfg.volume;
  g["repouso_s"] = e.painel_cfg.repouso_s;
  g["pede_foto"] = e.painel_cfg.pede_foto;
  g["fuso_min"] = e.painel_cfg.fuso_min;
  g["reduzir_animacoes"] = e.painel_cfg.reduzir_animacoes;
  g["transicoes_simples"] = e.painel_cfg.transicoes_simples;
  g["noite"] = e.painel_cfg.noite;
  JsonObject s = g["silencio"].to<JsonObject>();
  s["ativo"] = e.painel_cfg.silencio.ativo;
  s["de"] = e.painel_cfg.silencio.de;
  s["ate"] = e.painel_cfg.silencio.ate;
  JsonArray av = d["avisos"].to<JsonArray>();
  for (auto& a : e.avisos) por(av.add<JsonObject>(), a);
  JsonObject g2 = d["diagnostico"].to<JsonObject>();
  g2["ativo"] = e.diagnostico.ativo;
  g2["eventos"] = e.diagnostico.eventos;
  g2["desconhecidos"] = e.diagnostico.desconhecidos;
  g2["descartados"] = e.diagnostico.descartados;
  g2["ultimo_erro"] = e.diagnostico.ultimo_erro;
  std::string t;
  serializeJson(d, t);
  return t;
}

namespace {
template <class T>
void opc(JsonVariantConst v, std::optional<T>& d) {
  if (v.is<T>()) d = v.as<T>();
}
template <class T>
void por_opc(JsonObject o, const char* k, const std::optional<T>& d) {
  if (d) o[k] = *d;
}
bool exige(JsonObjectConst o, const char* k, std::string& d) {
  if (!o[k].is<const char*>()) return false;
  d = o[k].as<const char*>();
  return !d.empty();
}
}  // namespace

Erro ler_intencao(JsonObjectConst o, Intencao& i) {
  using T = Intencao::Tipo;
  i = {};
  if (!o) return Erro::JsonInvalido;
  if ((o["v"] | 0) != kVersaoContrato) return Erro::Versao;
  if (!achar(kIntencaoTipo, o["tipo"], i.tipo)) return Erro::TipoDesconhecido;
  opc(o["comodo_id"], i.comodo_id);
  opc(o["nome"], i.nome);
  opc(o["icone"], i.icone);
  opc(o["principal"], i.principal);
  opc(o["oculto"], i.oculto);
  opc(o["fora_do_apagar_tudo"], i.fora_do_apagar_tudo);
  opc(o["pede_foto"], i.pede_foto);
  opc(o["brilho"], i.brilho);
  opc(o["volume"], i.volume);
  opc(o["repouso_s"], i.repouso_s);
  opc(o["fuso_min"], i.fuso_min);
  opc(o["reduzir_animacoes"], i.reduzir_animacoes);
  opc(o["transicoes_simples"], i.transicoes_simples);
  opc(o["noite"], i.noite);
  i.aparelho_id = o["aparelho_id"] | "";
  i.codigo = o["codigo"] | "";
  i.toque_id = o["toque_id"] | "";
  i.painel_id = o["painel_id"] | "";
  i.valor = ler_valor(o["valor"]);
  i.alvo = ler_valor(o["alvo"]);
  std::string s;
  bool ok = true;
  switch (i.tipo) {
    case T::Definir: ok = exige(o, "aparelho_id", s) && exige(o, "codigo", s) && i.valor; break;
    case T::Silenciar:
    case T::FecharToque: ok = exige(o, "toque_id", s); break;
    case T::EscolherCampainha:
    case T::Organizar: ok = exige(o, "aparelho_id", s); break;
    case T::AprenderCampainha: {
      std::string a = o["acao"] | "";
      ok = a == "comecar" || a == "cancelar";
      i.comecar = a == "comecar";
      break;
    }
    case T::SalvarRegraToque:
      ok = exige(o, "aparelho_id", s) && exige(o, "codigo", s) && achar(kComparacao, o["comparacao"], i.comparacao) &&
           (i.comparacao != Comparacao::Igual || i.alvo);
      break;
    case T::PermitirFoto: ok = o["permitir"].is<bool>(); i.ligado = o["permitir"] | false; break;
    case T::CriarComodo: ok = exige(o, "nome", s); break;
    case T::RenomearComodo: ok = exige(o, "comodo_id", s) && exige(o, "nome", s); break;
    case T::ApagarComodo: ok = exige(o, "comodo_id", s); break;
    case T::DefinirSensor: ok = exige(o, "comodo_id", s) && o["aparelho_id"].is<const char*>(); break;
    case T::DefinirSilencio:
      i.de = o["de"] | "";
      i.ate = o["ate"] | "";
      ok = o["ativo"].is<bool>() && minutos_do_dia(i.de) >= 0 && minutos_do_dia(i.ate) >= 0;
      i.ligado = o["ativo"] | false;
      break;
    case T::DefinirReserva: ok = exige(o, "painel_id", s) && o["reserva"].is<bool>(); i.ligado = o["reserva"] | false; break;
    case T::AplicarCena: ok = o["comodo_id"].is<const char*>() && achar(kCena, o["cena"], i.cena); break;
    case T::BuscarCidade: ok = exige(o, "nome", s); break;
    case T::EscolherCidade: ok = o["indice"].is<int>(); i.indice = o["indice"] | -1; break;
    case T::SalvarDeck: {
      Deck k;
      ok = ler(o["deck"].as<JsonObjectConst>(), k) && k.tipo == TipoDeck::Grade;
      i.deck = std::move(k);
      break;
    }
    case T::RemoverPainel: ok = exige(o, "painel_id", s); break;
    case T::ModoDiagnostico: ok = o["ativo"].is<bool>(); i.ligado = o["ativo"] | false; break;
    default: break;
  }
  return ok ? Erro::Nenhum : Erro::CampoInvalido;
}
Erro ler_intencao(const std::string& t, Intencao& i) {
  JsonDocument d;
  if (deserializeJson(d, t)) return Erro::JsonInvalido;
  return ler_intencao(d.as<JsonObjectConst>(), i);
}

std::string intencao_para_json(const Intencao& i) {
  using T = Intencao::Tipo;
  JsonDocument d;
  JsonObject o = d.to<JsonObject>();
  o["v"] = kVersaoContrato;
  o["tipo"] = nome(i.tipo);
  if (!i.aparelho_id.empty()) o["aparelho_id"] = i.aparelho_id;
  if (!i.codigo.empty()) o["codigo"] = i.codigo;
  if (!i.toque_id.empty()) o["toque_id"] = i.toque_id;
  if (!i.painel_id.empty()) o["painel_id"] = i.painel_id;
  por_opc(o, "comodo_id", i.comodo_id);
  por_opc(o, "nome", i.nome);
  por_opc(o, "icone", i.icone);
  por_opc(o, "principal", i.principal);
  por_opc(o, "oculto", i.oculto);
  por_opc(o, "fora_do_apagar_tudo", i.fora_do_apagar_tudo);
  por_opc(o, "pede_foto", i.pede_foto);
  por_opc(o, "brilho", i.brilho);
  por_opc(o, "volume", i.volume);
  por_opc(o, "repouso_s", i.repouso_s);
  por_opc(o, "fuso_min", i.fuso_min);
  por_opc(o, "reduzir_animacoes", i.reduzir_animacoes);
  por_opc(o, "transicoes_simples", i.transicoes_simples);
  por_opc(o, "noite", i.noite);
  if (i.valor) por_valor(o["valor"].to<JsonVariant>(), i.valor);
  if (i.alvo) por_valor(o["alvo"].to<JsonVariant>(), i.alvo);
  switch (i.tipo) {
    case T::AprenderCampainha: o["acao"] = i.comecar ? "comecar" : "cancelar"; break;
    case T::SalvarRegraToque: o["comparacao"] = nome(i.comparacao); break;
    case T::PermitirFoto: o["permitir"] = i.ligado; break;
    case T::DefinirSilencio: o["ativo"] = i.ligado; o["de"] = i.de; o["ate"] = i.ate; break;
    case T::DefinirReserva: o["reserva"] = i.ligado; break;
    case T::DefinirSensor: o["aparelho_id"] = i.aparelho_id; break;
    case T::AplicarCena: o["cena"] = kCena[(int)i.cena]; break;
    case T::EscolherCidade: o["indice"] = i.indice; break;
    case T::SalvarDeck: if (i.deck) por(o["deck"].to<JsonObject>(), *i.deck); break;
    case T::ModoDiagnostico: o["ativo"] = i.ligado; break;
    default: break;
  }
  std::string t;
  serializeJson(d, t);
  return t;
}
std::string resposta_json(Erro e) {
  if (e == Erro::Nenhum) return "{\"ok\":true}";
  return std::string("{\"ok\":false,\"erro\":\"") + nome(e) + "\"}";
}
}  // namespace casa
