// E7 e tudo que fica dentro dela. Sem teclado: nomes saem de uma lista pronta;
// o que precisa ser digitado (chave, Wi-Fi, cidade, nome do painel) vai pelo portal.
#include <algorithm>
#include <cstdlib>
#include "../ui_interno.h"
#include "medidor.h"
namespace ui {
using namespace casa;
using I = Intencao::Tipo;
namespace {
void simples(I t) { mandar(pedido(t)); }
bool principal_so() { return est().papel != Papel::Secundario; }

void menu(lv_obj_t* l) {
  linha(l, "ajuste/wifi", "Wi-Fi e chave", txt::conexao(est()), [] {
    perguntar({"Abrir a configuração? Luzes e campainha param enquanto ela estiver sendo testada.", "Abrir", "Cancelar", [] { simples(I::AbrirPortal); }, nullptr});
  }, tema::kWifi);
  linha(l, "ajuste/casa", "Aparelhos e cômodos", "", [] { ir(T::Casa); }, tema::kLampada);
  linha(l, "ajuste/campainha", "Campainha", est().campainha.configurada ? "Configurada" : "Não configurada", [] { ir(T::Campainha); }, tema::kSino);
  linha(l, "ajuste/decks", "O que aparece no Painel", "", [] { ir(T::Decks); }, tema::kGrade);
  auto& c = est().clima;
  linha(l, "ajuste/clima", "Clima", c.busca == BuscaCidade::Escolher ? "Escolha a cidade" : c.configurado ? c.cidade : "Desligado", [] { ir(T::Clima); }, tema::kSol);
  linha(l, "ajuste/painel", "Este painel", est().painel_nome, [] { ir(T::EstePainel); }, tema::kPainel);
  linha(l, "ajuste/outros", "Outros painéis", "", [] { ir(T::OutrosPaineis); }, tema::kControles);
  linha(l, "ajuste/diagnostico", "Diagnóstico", "", [] { ir(T::Diagnostico); }, tema::kFerramenta);
}

void da_casa(lv_obj_t* l) {
  auto& e = est();
  linha(l, "novo_comodo", "Novo cômodo", "", [] { ir(T::NovoComodo); }, tema::kMais);
  linha(l, "atualizar", "Procurar aparelhos novos", "", [] { Intencao i = pedido(I::AtualizarAparelhos); if (mandar(i)) avisar("Buscando aparelhos…"); }, tema::kAtualizar);
  for (auto& c : e.comodos) {
    std::string id = c.id;
    linha(l, "comodo_cfg/" + id, c.nome, "Cômodo", [id] { ir(T::ComodoCfg, id); }, icone_comodo(c.nome));
  }
  for (auto& a : e.aparelhos) {
    std::string id = a.id, onde = "Sem cômodo";
    for (auto& c : e.comodos) if (c.id == a.comodo_id) onde = c.nome;
    if (a.oculto) onde += " · Escondido";
    linha(l, "organizar/" + id, a.nome, onde, [id] { ir(T::Organizar, id); }, icone_de(a.icone));
  }
}
void comodo_cfg(lv_obj_t* l, const std::string& id) {
  auto& e = est();
  const ComodoUi* c = nullptr;
  for (auto& x : e.comodos) if (x.id == id) c = &x;
  if (!c) return paragrafo(l, "Este cômodo não existe mais.");
  paragrafo(l, e.aparelhos.empty() ? "Nenhum aparelho na conta ainda." : "Aparelhos deste cômodo");
  for (auto& a : e.aparelhos) {
    if (a.id == e.campainha.aparelho_id) continue;
    std::string aid = a.id, onde;
    bool aqui = a.comodo_id == id;
    for (auto& k : e.comodos) if (!aqui && k.id == a.comodo_id) onde = "Está em " + k.nome;
    linha_liga(l, "aqui/" + aid, a.nome, aqui, [aid, id, aqui] { Intencao i = pedido(I::Organizar); i.aparelho_id = aid; i.comodo_id = aqui ? "" : id; mandar(i); }, onde, icone_do_aparelho(a));
  }
  auto usar = [id](std::string s) { return [id, s] { Intencao i = pedido(I::DefinirSensor); i.comodo_id = id; i.aparelho_id = s; mandar(i); }; };
  if (std::any_of(e.aparelhos.begin(), e.aparelhos.end(), [](auto& a) { return eh_sensor(a); })) {
    paragrafo(l, "Temperatura deste cômodo");
    linha_escolha(l, "sensor/", "Não mostrar", c->sensor_id.empty(), usar(""));
    for (auto& a : e.aparelhos)
      if (eh_sensor(a)) linha_escolha(l, "sensor/" + a.id, a.nome, c->sensor_id == a.id, usar(a.id), nullptr, txt::estado(a, nullptr));
  } else {
    paragrafo(l, "Para mostrar a temperatura, é preciso um sensor na conta da Tuya. Não encontrei nenhum.");
  }
  std::string nome = c->nome;
  linha(l, "apagar_este_comodo", "Excluir este cômodo", "", [id, nome] {
    perguntar({"Excluir o cômodo " + nome + "? Os aparelhos dele ficam sem cômodo.", "Excluir", "Cancelar", [id] { Intencao i = pedido(I::ApagarComodo); i.comodo_id = id; if (mandar(i)) voltar(); }, nullptr, true});
  }, tema::kXis, true);
}
void novo_comodo(lv_obj_t* l) {
  static const char* const ns[] = {"Sala", "Cozinha", "Quarto", "Escritório", "Banheiro", "Varanda", "Corredor", "Garagem", "Área de serviço", "Quintal", "Suíte", "Quarto 2", "Entrada", "Sala de jantar"};
  for (auto* n : ns) {
    if (std::any_of(est().comodos.begin(), est().comodos.end(), [&](auto& c) { return c.nome == n; })) continue;
    std::string s = n;
    linha(l, "nome/" + s, s, "", [s] { Intencao i = pedido(I::CriarComodo); i.nome = s; if (mandar(i)) voltar(); }, icone_comodo(s));
  }
}
void organizar(lv_obj_t* l, const std::string& id) {
  auto& e = est();
  const Aparelho* a = achar_aparelho(e.aparelhos, id);
  if (!a) return paragrafo(l, "Este aparelho não está mais na conta.");
  auto com = [id](auto f) { return [id, f] { Intencao i = pedido(I::Organizar); i.aparelho_id = id; f(i); mandar(i); }; };
  paragrafo(l, "Cômodo");
  linha_escolha(l, "em/", "Sem cômodo", a->comodo_id.empty(), com([](Intencao& i) { i.comodo_id = ""; }));
  for (auto& c : e.comodos) {
    std::string k = c.id;
    linha_escolha(l, "em/" + k, c.nome, a->comodo_id == k, com([k](Intencao& i) { i.comodo_id = k; }), icone_comodo(c.nome));
  }
  bool oc = a->oculto, fo = a->fora_do_apagar_tudo;
  linha_liga(l, "oculto", "Esconder dos cômodos", oc, com([oc](Intencao& i) { i.oculto = !oc; }));
  linha_liga(l, "fora", "Não incluir em Apagar tudo", fo, com([fo](Intencao& i) { i.fora_do_apagar_tudo = !fo; }));
  paragrafo(l, "Ícone");
  struct { const char *id, *n; } ics[] = {{"lampada", "Lâmpada"}, {"tomada", "Tomada"}, {"ar", "Ar-condicionado"}, {"outro", "Outro"}};
  for (auto& k : ics) { std::string s = k.id; linha_escolha(l, "icone/" + s, k.n, a->icone == s, com([s](Intencao& i) { i.icone = s; }), icone_de(s)); }
  auto cs = std::count_if(a->controles.begin(), a->controles.end(), [](auto& c) { return c.tipo == TipoControle::Liga; });
  if (cs > 1) {
    paragrafo(l, "Controle do cartão");
    for (auto& c : a->controles)
      if (c.tipo == TipoControle::Liga) { std::string s = c.codigo; linha_escolha(l, "principal/" + s, txt::nome_controle(c), a->principal == s, com([s](Intencao& i) { i.principal = s; })); }
  }
}

void campainha(lv_obj_t* l) {
  auto& e = est();
  auto& c = e.campainha;
  if (c.aprendizado) {
    auto& a = *c.aprendizado;
    switch (a.fase) {
      case FaseAprendizado::Silencio: paragrafo(l, "Espere um pouco sem mexer em nada…", tema::kTexto); break;
      case FaseAprendizado::Aperte: paragrafo(l, "Aperte a campainha agora (" + std::to_string(a.passo) + " de " + std::to_string(a.total) + ").", tema::kTexto); break;
      case FaseAprendizado::NadaChegou:
        paragrafo(l, "Nenhum aviso chegou. Confira se ela avisa no aplicativo da campainha e tente de novo.", tema::kProblema);
        linha(l, "aprender", "Tentar de novo", "", [] { Intencao i = pedido(I::AprenderCampainha); mandar(i); }, tema::kSino);
        break;
      case FaseAprendizado::Escolher:
        paragrafo(l, "Qual destes é o toque?", tema::kTexto);
        for (auto& k : a.candidatos) {
          const Aparelho* ap = achar_aparelho(e.aparelhos, k.aparelho_id);
          linha(l, "candidato/" + k.aparelho_id + "/" + k.codigo, ap ? ap->nome : "Aparelho desconhecido", k.codigo + " · " + std::to_string(k.vezes) + (k.vezes == 1 ? " vez" : " vezes"), [k] {
            Intencao i = pedido(I::SalvarRegraToque);
            i.aparelho_id = k.aparelho_id; i.codigo = k.codigo; i.comparacao = k.comparacao;
            if (mandar(i)) avisar("Pronto. Toque de novo para conferir.");
          }, tema::kSino);
        }
        break;
    }
    linha(l, "aprender_cancelar", "Cancelar", "", [] { Intencao i = pedido(I::AprenderCampainha); i.comecar = false; mandar(i); }, tema::kXis);
    return;
  }
  const Aparelho* ap = achar_aparelho(e.aparelhos, c.aparelho_id);
  linha(l, "escolher", "Qual é a campainha", ap ? ap->nome : "Não escolhida", [] { ir(T::EscolherCampainha); }, tema::kSino);
  linha(l, "aprender", c.configurada ? "Ensinar o toque de novo" : "Ensinar o toque", "Você vai apertar a campainha 3 vezes", [] { Intencao i = pedido(I::AprenderCampainha); mandar(i); }, tema::kHistorico);
  linha(l, "testar", "Testar campainha", "", [] { simples(I::TestarCampainha); }, tema::kSino);
  bool f = c.foto_permitida.value_or(false);
  linha_liga(l, "foto", "Mostrar foto de quem toca", f, [f] {
    auto resp = [](bool sim) { return [sim] { Intencao i = pedido(I::PermitirFoto); i.ligado = sim; mandar(i); }; };
    if (f) return resp(false)();
    perguntar({"Para mostrar quem tocou, a campainha tira uma foto e envia para a nuvem da Tuya. O painel baixa a foto e não a guarda depois de desligado. Permitir?", "Permitir", "Não permitir", resp(true), resp(false)});
  });
}
void escolher_campainha(lv_obj_t* l) {
  for (auto& a : est().aparelhos) {
    std::string id = a.id;
    bool esta = est().campainha.aparelho_id == id;
    linha_escolha(l, "campainha/" + id, a.nome, esta, [id] { ui::escolher_campainha(id); }, esta ? tema::kSino : icone_do_aparelho(a));
  }
}

void este_painel(lv_obj_t* l) {
  auto& e = est();
  auto& c = e.painel_cfg;
  auto com = [](auto f) { return [f] { Intencao i = pedido(I::ConfigurarPainel); f(i); mandar(i); }; };
  int b = c.brilho, v = c.volume;
  linha_ajuste(l, "brilho", "Brilho", std::to_string(b) + "%", com([b](Intencao& i) { i.brilho = b - 10; }), com([b](Intencao& i) { i.brilho = b + 10; }));
  linha_ajuste(l, "volume", "Volume", std::to_string(v) + "%", com([v](Intencao& i) { i.volume = v - 10; }), com([v](Intencao& i) { i.volume = v + 10; }));
  static const int rs[] = {15, 30, 60, 120, 300, 600};
  int k = 0;
  while (k < 5 && rs[k] < c.repouso_s) ++k;
  linha_ajuste(l, "repouso", "Descansar após", rs[k] < 60 ? std::to_string(rs[k]) + " s" : std::to_string(rs[k] / 60) + " min", com([k](Intencao& i) { i.repouso_s = rs[std::max(0, k - 1)]; }),
               com([k](Intencao& i) { i.repouso_s = rs[std::min(5, k + 1)]; }));
  std::string onde = "Nenhum";
  size_t n = e.comodos.size(), pos = 0;
  for (size_t i = 0; i < n; ++i) if (e.comodos[i].id == e.painel_comodo_id) { onde = e.comodos[i].nome; pos = i + 1; }
  std::string prox = pos < n ? e.comodos[pos].id : "";
  linha(l, "fica_em", "Este painel fica em", onde + " · tocar para mudar", com([prox](Intencao& i) { i.comodo_id = prox; }), tema::kCasa);
  auto s = c.silencio;
  auto sil = [s](int de, int ate, bool lig) {
    return [s, de, ate, lig] {
      auto soma = [](const std::string& h, int d) { int m = ((atoi(h.c_str()) + d) % 24 + 24) % 24; char b[24]; snprintf(b, sizeof b, "%02d:%s", m, h.substr(3).c_str()); return std::string(b); };
      Intencao i = pedido(I::DefinirSilencio);
      i.ligado = lig; i.de = soma(s.de, de); i.ate = soma(s.ate, ate);
      mandar(i);
    };
  };
  linha_liga(l, "silencio", "Horário silencioso", s.ativo, sil(0, 0, !s.ativo));
  if (s.ativo) {
    linha_ajuste(l, "silencio_de", "Das", s.de, sil(-1, 0, true), sil(1, 0, true));
    linha_ajuste(l, "silencio_ate", "Até", s.ate, sil(0, -1, true), sil(0, 1, true));
  }
  int f = c.fuso_min;
  char fb[32];
  snprintf(fb, sizeof fb, "%+d:%02d", f / 60, std::abs(f) % 60);
  linha_ajuste(l, "fuso", "Fuso horário", fb, com([f](Intencao& i) { i.fuso_min = f - 60; }), com([f](Intencao& i) { i.fuso_min = f + 60; }));
  bool r = c.reduzir_animacoes, t = c.transicoes_simples, pf = c.pede_foto;
  bool no = c.noite;
  linha_liga(l, "noite", "Mais escuro à noite", no, com([no](Intencao& i) { i.noite = !no; }), "Das 20h às 6h, o que está ligado brilha menos");
  linha_liga(l, "reduzir", "Reduzir animações", r, com([r](Intencao& i) { i.reduzir_animacoes = !r; }));
  linha_liga(l, "simples", "Transições simples", t, com([t](Intencao& i) { i.transicoes_simples = !t; }));
  if (e.papel == Papel::Sozinho) linha_liga(l, "pede_foto", "Este painel busca a foto", pf, com([pf](Intencao& i) { i.pede_foto = !pf; }));
  linha(l, "apagar_config", "Restaurar painel", "Apaga Wi-Fi, chave e cômodos dele", [] {
    perguntar({"Restaurar este painel? Wi-Fi, chave e cômodos são apagados e ele volta ao começo. Depois, cancele a chave também na página da Tuya.", "Restaurar", "Cancelar", [] { simples(I::ApagarConfiguracao); }, nullptr, true});
  }, tema::kAtencao, true);
}

void outros(lv_obj_t* l) {
  auto& e = est();
  if (!principal_so()) {
    paragrafo(l, e.assumiu ? "Este painel é o reserva e está no lugar do principal." : "Este painel recebe tudo do painel principal.");
    paragrafo(l, "Para incluir ou remover painéis, use o principal.");
    return;
  }
  if (e.codigo_pareamento) {
    std::string c = *e.codigo_pareamento, s;
    for (size_t i = 0; i < c.size(); ++i) { if (i && i % 4 == 0) s += "-"; s += c[i]; }
    paragrafo(l, "No celular, na página de configuração do outro painel, digite este código:", tema::kTexto);
    int& y = fluxo(l);
    lv_obj_t* o = caixa(l, tema::kMargem, y, tema::kL - 2 * tema::kMargem, 72, tema::kCartao, tema::kRaioMenor, "codigo");
    texto(o, s, 0, 18, tema::kL - 2 * tema::kMargem, tema::grande(), tema::kLaranja, LV_TEXT_ALIGN_CENTER);
    y += 80;
    paragrafo(l, "Vale por 10 minutos e para um painel só.");
  } else {
    linha(l, "codigo", "Incluir outro painel", "", [] { simples(I::MostrarCodigoPareamento); }, tema::kMais);
  }
  if (e.outros_paineis.empty()) return;
  if (std::none_of(e.outros_paineis.begin(), e.outros_paineis.end(), [](auto& x) { return x.reserva; }))
    paragrafo(l, "Se este painel desligar, os outros param. Escolha um reserva.");
  for (auto& x : e.outros_paineis) {
    std::string id = x.id, nome = x.nome;
    bool r = x.reserva;
    paragrafo(l, nome + (x.ligado ? " · Ligado" : " · Desligado"), tema::kTexto);
    linha_liga(l, "reserva/" + id, "Reserva", r, [id, r] {
      auto vai = [id, r] { Intencao i = pedido(I::DefinirReserva); i.painel_id = id; i.ligado = !r; mandar(i); };
      if (r) return vai();
      perguntar({"O reserva guarda uma cópia da chave da Tuya para assumir se este desligar. Permitir?", "Permitir", "Cancelar", vai, nullptr});
    });
    linha(l, "remover/" + id, "Remover painel", "", [id, nome] {
      perguntar({"Remover " + nome + "?", "Remover", "Cancelar", [id] { Intencao i = pedido(I::RemoverPainel); i.painel_id = id; mandar(i); }, nullptr, true});
    }, tema::kXis, true);
  }
}

void diagnostico(lv_obj_t* l) {
  auto& e = est();
  auto par = [&](const char* a, const std::string& b) { linha(l, "", a, b, nullptr); };
  par("Conexão", txt::conexao(e) + (e.conexao.tempo_real ? " · avisos ao vivo" : " · sem avisos ao vivo"));
  linha(l, "tentar_de_novo", "Tentar conectar agora", "", [] { simples(I::TentarDeNovo); }, tema::kWifi);
  if (!e.conexao.regiao.empty()) par("Região da chave", e.conexao.regiao);
  par("Pedidos à Tuya hoje", std::to_string(e.conexao.pedidos_hoje));
  par("Avisos recebidos", std::to_string(e.diagnostico.eventos) + " · " + std::to_string(e.diagnostico.desconhecidos) + " desconhecidos");
  par("Mensagens recusadas", std::to_string(e.diagnostico.descartados));
  par("Último erro", e.diagnostico.ultimo_erro.empty() ? "Nenhum" : e.diagnostico.ultimo_erro);
  auto& m = medidor::ver();
  par("Tela: desenho por quadro", m.quadros ? std::to_string(m.desenho_us / m.quadros / 1000) + " ms · pior " + std::to_string(m.desenho_max_us / 1000) + " ms" : "—");
  bool a = e.diagnostico.ativo;
  linha_liga(l, "diagnostico", "Registrar valores por 10 min", a, [a] { Intencao i = pedido(I::ModoDiagnostico); i.ligado = !a; mandar(i); });
}

void clima(lv_obj_t* l) {
  auto& c = est().clima;
  if (c.busca == BuscaCidade::Buscando) paragrafo(l, "Procurando a cidade…", tema::kTexto);
  if (c.busca == BuscaCidade::NadaEncontrado) paragrafo(l, "Não achei essa cidade. Confira o nome.", tema::kProblema);
  if (c.busca == BuscaCidade::Falhou) paragrafo(l, "A busca falhou. Tente de novo mais tarde.", tema::kProblema);
  if (c.busca == BuscaCidade::Escolher) paragrafo(l, "Qual é a sua cidade?", tema::kTexto);
  for (size_t k = 0; k < c.cidades.size(); ++k)
    linha(l, "cidade/" + std::to_string(k), c.cidades[k].nome, c.cidades[k].regiao, [k] { Intencao i = pedido(I::EscolherCidade); i.indice = (int)k; mandar(i); }, tema::kSol);
  if (c.configurado) {
    linha(l, "", c.cidade, c.valido ? std::to_string(c.graus) + "° " + txt::ceu(c.ceu, c.dia) : "Sem dado recente", nullptr, tema::kSol);
    linha(l, "sem_clima", "Não mostrar o clima", "", [] { Intencao i = pedido(I::EscolherCidade); i.indice = -1; mandar(i); }, tema::kXis);
  }
  linha(l, "digitar_cidade", c.configurado ? "Trocar a cidade" : "Digitar a cidade", "Pelo celular, na página de configuração", [] {
    perguntar({"Abrir a configuração? Luzes e campainha param enquanto ela estiver sendo testada.", "Abrir", "Cancelar", [] { simples(I::AbrirPortal); }, nullptr});
  }, tema::kMais);
  paragrafo(l, "Dados de Open-Meteo.com, licença CC BY 4.0.");
}

std::string nome_bloco(const Bloco& b) {
  switch (b.tipo) {
    case TipoBloco::Relogio: return "Relógio";
    case TipoBloco::Clima: return "Clima";
    case TipoBloco::Conexao: return "Conexão";
    case TipoBloco::UltimaVisita: return "Última visita";
    case TipoBloco::ApagarTudo: return "Apagar tudo";
    case TipoBloco::Aparelho: break;
  }
  const Aparelho* a = achar_aparelho(est().aparelhos, b.aparelho_id);
  return a ? a->nome : b.aparelho_id.empty() ? "Lugar livre" : "Aparelho não encontrado";
}
void decks(lv_obj_t* l) {
  for (auto& d : est().decks) {
    if (d.tipo != TipoDeck::Grade) continue;
    paragrafo(l, d.nome + " · " + std::to_string(d.colunas) + " por " + std::to_string(d.linhas), tema::kTexto);
    for (auto& b : d.blocos) {
      std::string did = d.id, onde = std::to_string(b.coluna) + "-" + std::to_string(b.linha);
      std::string pos = "Coluna " + std::to_string(b.coluna + 1) + ", linha " + std::to_string(b.linha + 1);
      Cb cb = nullptr;
      if (b.tipo == TipoBloco::Aparelho || b.tipo == TipoBloco::ApagarTudo) cb = [did, onde] { ir(T::EscolherBloco, did, onde); };
      linha(l, cb ? "bloco_cfg/" + did + "/" + onde : "", nome_bloco(b), pos, cb);
    }
  }
}
void escolher_bloco(lv_obj_t* l, const std::string& did, const std::string& onde) {
  const Deck* d = nullptr;
  for (auto& x : est().decks) if (x.id == did) d = &x;
  const Bloco* b = nullptr;
  if (d) for (auto& x : d->blocos) if (std::to_string(x.coluna) + "-" + std::to_string(x.linha) == onde) b = &x;
  if (!b) return paragrafo(l, "Este bloco não existe mais.");
  size_t k = (size_t)(b - d->blocos.data());
  Deck novo = *d;
  auto salvar = [novo, k](auto f) { return [novo, k, f] { Intencao i = pedido(I::SalvarDeck); i.deck = novo; f(i.deck->blocos[k]); if (mandar(i)) voltar(); }; };
  if (b->tipo == TipoBloco::ApagarTudo) {
    linha(l, "bloco_comodo/", "Casa toda", "", salvar([](Bloco& x) { x.comodo_id.clear(); }));
    for (auto& c : est().comodos) { std::string id = c.id; linha(l, "bloco_comodo/" + id, c.nome, "", salvar([id](Bloco& x) { x.comodo_id = id; })); }
    return;
  }
  linha(l, "bloco_aparelho/", "Deixar livre", "", salvar([](Bloco& x) { x.aparelho_id.clear(); x.codigo.clear(); }), tema::kXis);
  for (auto& a : est().aparelhos) {
    auto cs = interruptores(a);
    if (cs.empty() && eh_sensor(a)) {
      std::string id = a.id;
      linha(l, "bloco_aparelho/" + id, a.nome, txt::estado(a, nullptr), salvar([id](Bloco& x) { x.aparelho_id = id; x.codigo.clear(); }), icone_do_aparelho(a));
    }
    for (auto* c : cs) {
      std::string id = a.id, cod = cs.size() > 1 ? c->codigo : "";
      linha(l, "bloco_aparelho/" + id + "/" + c->codigo, a.nome, cs.size() > 1 ? txt::nome_controle(*c) : "", salvar([id, cod](Bloco& x) { x.aparelho_id = id; x.codigo = cod; }), icone_do_aparelho(a));
    }
  }
}
}  // namespace

std::string titulo_de(const Lugar& g) {
  std::string t;
  switch (g.tela) {
    case T::Casa: t = "Aparelhos e cômodos"; break;
    case T::ComodoCfg: { t = "Cômodo"; for (auto& c : est().comodos) if (c.id == g.a) t = c.nome; break; }
    case T::NovoComodo: t = "Novo cômodo"; break;
    case T::Organizar: { auto* a = achar_aparelho(est().aparelhos, g.a); t = a ? a->nome : "Aparelho"; break; }
    case T::Campainha: t = "Campainha"; break;
    case T::EscolherCampainha: t = "Qual é a campainha"; break;
    case T::EstePainel: t = "Este painel"; break;
    case T::OutrosPaineis: t = "Outros painéis"; break;
    case T::Diagnostico: t = "Diagnóstico"; break;
    case T::Clima: t = "Clima"; break;
    case T::Decks: t = "O que aparece no Painel"; break;
    case T::EscolherBloco: t = "O que fica aqui"; break;
    default: t = "Ajustes"; break;
  }
  return t;
}
void tela_ajustes(lv_obj_t* p, const Lugar& g) {
  int y = tema::kTopo, a = 0;
  if (g.tela == T::Ajustes) { cabecalho(p, "Ajustes"); barra(p); a = tema::kFimMiolo - y; }
  else topo(p, titulo_de(g));
  lv_obj_t* l = lista(p, y, a);
  switch (g.tela) {
    case T::Casa: da_casa(l); break;
    case T::ComodoCfg: comodo_cfg(l, g.a); break;
    case T::NovoComodo: novo_comodo(l); break;
    case T::Organizar: organizar(l, g.a); break;
    case T::Campainha: campainha(l); break;
    case T::EscolherCampainha: escolher_campainha(l); break;
    case T::EstePainel: este_painel(l); break;
    case T::OutrosPaineis: outros(l); break;
    case T::Diagnostico: diagnostico(l); break;
    case T::Clima: clima(l); break;
    case T::Decks: decks(l); break;
    case T::EscolherBloco: escolher_bloco(l, g.a, g.b); break;
    default: menu(l); break;
  }
  agrupar(l);
  if (tela_nova()) entrar_filhos(l, 0, 14);
}
}  // namespace ui
