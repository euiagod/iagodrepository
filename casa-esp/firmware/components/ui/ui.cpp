// Quem está na tela, as passagens de uma para outra, repouso, diálogo e avisos rápidos.
// Prioridade: campainha > configuração > chave recusada > repouso > tela normal.
//
// Uma mudança de estado só ATUALIZA a tela que já está lá (arvore.h). Objetos
// novos só nascem quando a tela é outra.
#include "ui.h"
#include <algorithm>
#include <map>
#include <ArduinoJson.h>
#include "dedo.h"
#include "medidor.h"
#include "ui_interno.h"

namespace ui {
using namespace casa;
namespace tema {
int g_noite = 0;
namespace mov {
namespace { bool g_reduzir = false, g_simples = false; }
void ajustar(bool r, bool s) { g_reduzir = r; g_simples = s; }
bool parado() { return g_reduzir; }
int duracao(int ms, Tipo t) { return g_reduzir || (g_simples && t == Tipo::TelaInteira) ? 0 : ms; }
int32_t suave(const lv_anim_t* a) {  // cúbica: 1 − (1 − t)³
  int64_t f = 1024 - lv_map(a->act_time, 0, a->duration, 0, 1024);
  int64_t p = 1024 - (f * f * f >> 20);
  return a->start_value + (int32_t)((a->end_value - a->start_value) * p / 1024);
}
}  // namespace mov
}  // namespace tema
namespace mov = tema::mov;

namespace {
enum class Cena { Normal, Campainha, Portal, Chave, Repouso };
// Uma tela montada. A janela recorta o corpo: é ela que cresce e encolhe.
struct Palco { lv_obj_t *janela = nullptr, *corpo = nullptr; lv_area_t de = {0, 0, 0, 0}; uint32_t tom = tema::kCartao; };
constexpr lv_area_t kTudo = {0, 0, tema::kL - 1, tema::kA - 1};
constexpr lv_area_t kDoSino = {240, 260, 353, 311};  // para onde a campainha se recolhe

Ligacoes g_lig;
const EstadoUi* g_e = nullptr;
lv_obj_t *g_raiz = nullptr, *g_aviso = nullptr, *g_dial = nullptr;
Palco g_palco, g_saindo;
std::vector<Lugar> g_pilha{Lugar{}};
int g_deck = 0, g_parte = 0;
std::optional<Dialogo> g_dialogo;
std::string g_aviso_texto;
bool g_refazer = true, g_repouso = false, g_acordando = false, g_chave_vista = false, g_nova = false, g_aba = false;
enum class Sono { Nao, Indo, Foi } g_sono = Sono::Nao;
uint32_t g_rev = 0, g_aviso_ate = 0;
Cena g_cena = Cena::Normal;
size_t g_fundura = 0;                     // tamanho da pilha na última montagem
std::string g_tela_id;                    // para guardar a rolagem de cada tela
std::map<std::string, int> g_rolagem;
BuscaCidade g_busca = BuscaCidade::Nenhuma;

const char* nome_tela(T t) {
  static const char* const n[] = {"inicio", "comodo", "aparelho", "toques", "foto", "ajustes", "casa", "organizar", "novo_comodo", "ajuste_campainha", "escolher_campainha",
                                  "este_painel", "outros_paineis", "diagnostico", "clima", "decks", "escolher_bloco", "comodo_cfg"};
  return n[(int)t];
}
const char* nome_cena() {
  switch (g_cena) {
    case Cena::Campainha: return "campainha";
    case Cena::Portal: return "configurar";
    case Cena::Chave: return "chave";
    case Cena::Repouso: return "repouso";
    default: return nome_tela(g_pilha.back().tela);
  }
}
std::string id_tela() {
  auto& g = g_pilha.back();
  return g_cena == Cena::Normal ? std::string(nome_tela(g.tela)) + "/" + g.a + "/" + g.b : nome_cena();
}
Cena qual_cena() {
  auto& e = *g_e;
  if (e.campainha.toque) return Cena::Campainha;
  if (e.configuracao) return Cena::Portal;
  bool ruim = e.conexao.estado == EstadoConexao::ChaveInvalida || e.conexao.estado == EstadoConexao::RegiaoDesconhecida;
  if (!ruim) g_chave_vista = false;
  if (g_repouso) return Cena::Repouso;
  return ruim && !g_chave_vista ? Cena::Chave : Cena::Normal;
}
lv_obj_t* rolavel(lv_obj_t* o) {  // a lista da tela
  for (uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) {
    lv_obj_t* f = lv_obj_get_child(o, i);
    if (lv_obj_is_scrollable(f) && lv_obj_get_scroll_dir(f) == LV_DIR_VER) return f;
  }
  return nullptr;
}
bool deslizando(lv_obj_t* o) {  // rolagem que a LVGL está terminando sozinha
  if (lv_obj_is_scrollable(o) && lv_anim_get(o, nullptr)) return true;
  for (uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) if (deslizando(lv_obj_get_child(o, i))) return true;
  return false;
}
bool rolando() {
  if (g_palco.corpo && deslizando(g_palco.corpo)) return true;
  for (lv_indev_t* i = lv_indev_get_next(nullptr); i; i = lv_indev_get_next(i))
    if (lv_indev_get_scroll_obj(i)) return true;
  return false;
}

// ------------------------------------------------------------------ passagens
void apagar_no_fim(lv_anim_t* a) { lv_obj_delete_async((lv_obj_t*)a->var); }
void ex_nevoa(void* o, int32_t v) { enevoar((lv_obj_t*)o, v); }
void ex_sobe(void* o, int32_t v) { deslocar((lv_obj_t*)o, 0, v); }
void recortar(const Palco& p, int v) {  // 0 = do tamanho de origem, 256 = tela inteira
  auto m = [v](int a, int b) { return a + (b - a) * v / 256; };
  lv_area_t r = {m(p.de.x1, 0), m(p.de.y1, 0), m(p.de.x2, kTudo.x2), m(p.de.y2, kTudo.y2)};
  lv_obj_set_pos(p.janela, r.x1, r.y1);
  lv_obj_set_size(p.janela, r.x2 - r.x1 + 1, r.y2 - r.y1 + 1);
  lv_obj_set_pos(p.corpo, -r.x1, -r.y1);
  lv_obj_set_style_radius(p.janela, m(tema::kRaio, 0), 0);
  // No começo é só o cartão crescendo; o conteúdo aparece quando já há lugar para ele.
  uint32_t f = arredondar(misturar(p.tom, tema::kFundo, std::min(v * 2, 256)));  // sai da cor do cartão tocado
  lv_obj_set_style_bg_color(p.janela, cor(f), 0);
  nevoa_para(f);  // os cartões leem esta cor na hora de desenhar
  enevoar(p.corpo, std::clamp((v - 96) * 256 / 160, 0, 256));
}
void ex_abrir(void* o, int32_t v) { if (o == g_palco.janela) recortar(g_palco, v); }
void ex_fechar(void* o, int32_t v) { if (o == g_saindo.janela) recortar(g_saindo, v); }
void soltar_saindo() {  // uma passagem nova termina a anterior na hora
  nevoa_para(tema::kFundo);
  if (g_saindo.janela) lv_obj_delete(g_saindo.janela);
  g_saindo = {};
}
Palco palco_novo(int32_t fundo) {
  Palco p;
  p.janela = raiz_nova(g_raiz, 0, 0, tema::kL, tema::kA, fundo);
  p.corpo = raiz_nova(p.janela, 0, 0, tema::kL, tema::kA, -1);
  return p;
}
void guardar_rolagem() {
  if (!g_palco.corpo || g_tela_id.empty()) return;
  if (lv_obj_t* r = rolavel(g_palco.corpo)) g_rolagem[g_tela_id] = lv_obj_get_scroll_y(r);
}
void preencher(lv_obj_t* p) {
  auto& g = g_pilha.back();
  comecar(p);
  switch (g_cena) {
    case Cena::Campainha: tela_campainha(p, *g_e->campainha.toque); break;
    case Cena::Portal: tela_portal(p); break;
    case Cena::Chave: tela_chave(p); break;
    case Cena::Repouso: tela_repouso(p); break;
    case Cena::Normal:
      switch (g.tela) {
        case T::Inicio: tela_inicio(p); break;
        case T::Comodo: tela_comodo(p, g.a); break;
        case T::Aparelho: tela_aparelho(p, g.a, g.b); break;
        case T::Toques: tela_toques(p); break;
        case T::Foto: tela_foto(p, g.a); break;
        default: tela_ajustes(p, g); break;
      }
  }
  terminar(p);
}
void dialogo() {
  bool quer = g_dialogo && g_cena == Cena::Normal;
  if (!quer) {
    if (!g_dial) return;
    proibir(g_dial);
    lv_obj_t* f = lv_obj_get_child(g_dial, 0);
    animar(f, ex_sobe, 0, tema::kA, mov::kDialogo, mov::sair());
    animar(g_dial, ex_nevoa, 256, 256, mov::kDialogo, mov::direto(), 0, apagar_no_fim);
    g_dial = nullptr;
    dedo::guardar(mov::kGuarda);
    if (g_sono == Sono::Nao) animar(g_palco.corpo, ex_nevoa, 100, 256, mov::kDialogo);
    return;
  }
  bool novo = !g_dial;
  if (novo) {
    g_dial = raiz_nova(g_raiz, 0, 0, tema::kL, tema::kA, -1);
    dedo::guardar(mov::kGuarda);
    lv_obj_set_clickable(g_dial, true);  // nada de baixo pode ser tocado
    animar(g_palco.corpo, ex_nevoa, 256, 100, mov::kDialogo);
  }
  auto d = *g_dialogo;
  comecar(g_dial);
  constexpr int kLd = 420, util = kLd - 48, kResto = 24 + 20 + tema::kAlvoPrincipal + 16;
  auto n = caber_inteiro(d.texto, util, tema::kA - 8 - kResto);
  int a = n.altura + kResto;
  Visual v;
  v.fundo = tema::kCartaoAlto;
  v.raio = 28;
  lv_obj_t* f = carta(g_dial, "dialogo", (tema::kL - kLd) / 2, (tema::kA - a) / 2, kLd, a, v);
  texto(f, d.texto, 24, 24, util, n.fonte, tema::kTexto, LV_TEXT_ALIGN_CENTER, n.altura);
  auto fim = [](Cb cb) { return [cb] { g_dialogo.reset(); g_refazer = true; if (cb) cb(); }; };
  constexpr int kLb = (kLd - 32 - tema::kEspaco) / 2, kAb = tema::kAlvoPrincipal;
  botao(f, 16, a - 16 - kAb, kLb, kAb, "dialogo_nao", d.nao, fim(d.ao_nao), true, 0x48484A);
  botao(f, 16 + kLb + tema::kEspaco, a - 16 - kAb, kLb, kAb, "dialogo_sim", d.sim, fim(d.ao_sim), true, d.perigo ? tema::kPerigo : tema::kAcao, tema::kBranco);
  terminar(g_dial);
  if (novo) animar(f, ex_sobe, 90, 0, mov::kDialogo);
}
void montar() {
  std::string id = id_tela();
  bool abre = false, fecha = false;
  g_nova = id != g_tela_id || !g_palco.corpo;
  if (g_nova) {
    guardar_rolagem();
    soltar_saindo();
    bool de_dormir = g_tela_id == "repouso", da_campainha = g_tela_id == "campainha";
    Palco antes = g_palco;
    if (antes.janela) {  // terminava de abrir? fica inteira já
      lv_anim_delete(antes.janela, ex_abrir);
      recortar(antes, 256);
      proibir(antes.janela);
    }
    bool normal = g_cena == Cena::Normal;
    bool avancou = normal && !g_aba && g_pilha.size() > g_fundura;
    dedo::guardar(g_cena == Cena::Campainha ? mov::kGuardaCampainha : mov::kGuarda, avancou ? "voltar" : nullptr);
    abre = antes.janela && ((avancou && !da_campainha) || g_cena == Cena::Campainha) && !de_dormir;
    fecha = antes.janela && normal && !de_dormir && (da_campainha || (!g_aba && g_pilha.size() < g_fundura));
    if (g_cena != Cena::Repouso) nevoa_para(tema::kFundo);
    g_palco = palco_novo(g_cena == Cena::Repouso ? tema::kPreto : tema::kFundo);
    g_tela_id = id;
    g_nova = !fecha && !de_dormir;
    preencher(g_palco.corpo);
    if (g_dial) lv_obj_move_foreground(g_dial);
    if (lv_obj_t* r = rolavel(g_palco.corpo)) {
      lv_obj_update_layout(g_raiz);
      lv_obj_scroll_to_y(r, std::min<int>(g_rolagem[g_tela_id], lv_obj_get_scroll_y(r) + std::max<int>(0, lv_obj_get_scroll_bottom(r))), LV_ANIM_OFF);
    }
    if (abre) {
      auto& o = g_pilha.back().origem;
      bool centro = g_cena == Cena::Campainha || o.area.x2 < o.area.x1;
      g_palco.de = centro ? lv_area_t{92, 0, 291, 199} : o.area;
      g_palco.tom = centro ? tema::kCartao : o.tom;
      g_saindo = antes;
      animar(g_palco.janela, ex_abrir, 0, 256, mov::duracao(g_cena == Cena::Campainha ? mov::kCampainha : mov::kAbrir, mov::Tipo::TelaInteira), mov::suave, 0,
             [](lv_anim_t*) { if (g_saindo.janela) lv_obj_delete_async(g_saindo.janela); g_saindo = {}; });
    } else if (fecha) {
      lv_obj_move_to_index(g_palco.janela, 0);
      g_saindo = antes;
      if (da_campainha) g_saindo.de = kDoSino;
      int ms = mov::duracao(mov::kFechar, mov::Tipo::TelaInteira);
      if (g_saindo.de.x2 <= g_saindo.de.x1) ms = 0;
      animar(g_saindo.janela, ex_fechar, 256, 0, ms, mov::suave, 0, [](lv_anim_t* a) { lv_obj_delete_async((lv_obj_t*)a->var); g_saindo = {}; nevoa_para(tema::kFundo); });
    } else {
      if (antes.janela) lv_obj_delete(antes.janela);
      if (g_cena == Cena::Repouso) animar(g_palco.corpo, ex_nevoa, 0, 256, mov::kDormir / 2);
      else animar(g_palco.corpo, ex_nevoa, de_dormir ? 60 : 0, 256, de_dormir ? mov::kAcordar : mov::duracao(mov::kEntrada, mov::Tipo::TelaInteira));
    }
  } else {
    preencher(g_palco.corpo);
  }
  g_nova = g_aba = false;
  g_fundura = g_pilha.size();
  dialogo();
}
bool no_meio() {  // há algo pela metade: não descansar
  auto& e = *g_e;
  return e.portal || e.codigo_pareamento || (e.campainha.aprendizado && e.campainha.aprendizado->fase != FaseAprendizado::NadaChegou);
}
void despertar() {  // desistiu de dormir no meio do caminho
  if (g_sono == Sono::Nao) return;
  g_sono = Sono::Nao;
  if (!g_palco.corpo || g_repouso) return;
  nevoa_para(tema::kFundo);
  animar(g_palco.corpo, ex_nevoa, 120, 256, mov::kAcordar);
}
}  // namespace

const EstadoUi& est() { return *g_e; }
int deck() { return g_deck; }
const Lugar& lugar() { return g_pilha.back(); }
bool lugar_visivel() { return g_cena == Cena::Normal; }
bool tela_nova() { return g_nova; }  // voltando não conta: a tela já estava lá
int pagina_atual() {
  auto ps = paginas();
  int melhor = 0;
  for (int i = 0; i < (int)ps.size(); ++i) if (ps[i].deck == g_deck && ps[i].parte <= g_parte) melhor = i;
  return melhor;
}
void por_pagina_atual(int i) {
  auto ps = paginas();
  if (i < 0 || i >= (int)ps.size()) return;
  g_deck = ps[i].deck;
  g_parte = ps[i].parte;
  refazer();
}
void refazer() { g_refazer = true; }
void ir(T t, std::string a, std::string b) {
  Lugar l;
  l.tela = t;
  l.a = std::move(a);
  l.b = std::move(b);
  l.origem = origem_tocada();
  if (t == T::Toques || t == T::Foto) ver_visitas();
  g_rolagem.erase(std::string(nome_tela(t)) + "/" + l.a + "/" + l.b);
  g_pilha.push_back(std::move(l));
  refazer();
}
void voltar() { if (g_pilha.size() > 1) g_pilha.pop_back(); refazer(); }
void aba(T t) {
  g_pilha.assign(1, Lugar{});
  if (t != T::Inicio) ir(t);
  g_pilha.back().origem = {};
  g_aba = true;
}
void aba_deck(int k) {
  if (g_pilha.back().tela != T::Inicio) aba(T::Inicio);
  por_pagina_atual(k);
}
std::string nome_anterior() {
  if (g_pilha.size() < 2) return "";
  auto& g = g_pilha[g_pilha.size() - 2];
  switch (g.tela) {
    case T::Inicio: return g_deck < (int)g_e->decks.size() ? g_e->decks[g_deck].nome : "Casa";
    case T::Toques: return "Porta";
    case T::Comodo:
      for (auto& c : g_e->comodos) if (c.id == g.a) return c.nome;
      return g_e->comodos.empty() ? "Aparelhos" : "Outros";
    case T::Aparelho: return "Luz";
    case T::Casa: return "Aparelhos";
    case T::Decks: return "Painel";
    default: return titulo_de(g);
  }
}
void perguntar(Dialogo d) { g_dialogo = std::move(d); refazer(); }
Intencao pedido(Intencao::Tipo t) { Intencao i; i.tipo = t; return i; }
bool mandar(const Intencao& i) {
  Erro e = g_lig.executar(i);
  if (e != Erro::Nenhum) avisar(txt::erro(e));
  refazer();
  return e == Erro::Nenhum;
}
std::shared_ptr<const Imagem> foto(const std::string& t) { return g_lig.foto(t); }
void avisar(const std::string& s) {
  bool havia = g_aviso;
  if (g_aviso) lv_obj_delete(g_aviso);
  auto n = caber(s, 392, 44, tema::nome());
  lv_point_t t;
  lv_text_get_size(&t, s.c_str(), n.fonte, 0, 0, 392, LV_TEXT_FLAG_NONE);
  int l = std::max<int>(t.x + 48, 160), a = n.altura + 28;
  g_aviso = raiz_nova(lv_layer_top(), (tema::kL - l) / 2, 8, l, a, -1);
  Visual v;
  v.fundo = tema::kCartaoAlto;
  v.raio = 26;
  comecar(g_aviso);
  texto(carta(g_aviso, "aviso", 0, 0, l, a, v), s, 22, 14, l - 44, n.fonte, tema::kTexto, LV_TEXT_ALIGN_CENTER, n.altura);
  terminar(g_aviso);
  g_aviso_texto = s;
  g_aviso_ate = lv_tick_get() + 3000;
  if (!havia) animar(g_aviso, ex_sobe, -a - 10, 0, mov::kFaixa);
}
void chave_agora_nao() { g_chave_vista = true; refazer(); }
void mostrar_chave() { g_chave_vista = false; refazer(); }

void iniciar(Ligacoes l) {
  g_lig = std::move(l);
  lv_obj_t* s = lv_screen_active();
  lv_obj_set_style_bg_color(s, cor(tema::kFundo), 0);
  lv_obj_set_scrollable(s, false);
  g_raiz = raiz_nova(s, 0, 0, tema::kL, tema::kA, tema::kFundo);
  // Em repouso o primeiro toque só acorda: a tela embaixo só volta ao soltar.
  lv_obj_set_clickable(g_raiz, true);
  lv_obj_add_event_cb(g_raiz, [](lv_event_t* e) {
    if (g_cena != Cena::Repouso || lv_event_get_target(e) != g_raiz) return;
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) { g_acordando = true; g_lig.repouso(false); }
    if (lv_event_get_code(e) == LV_EVENT_RELEASED && g_acordando) { g_acordando = g_repouso = false; g_sono = Sono::Nao; refazer(); }
  }, LV_EVENT_ALL, nullptr);
  g_palco = palco_novo(tema::kFundo);
  comecar(g_palco.corpo);
  texto(g_palco.corpo, "Ligando…", 0, 145, tema::kL, tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER);  // E0
  terminar(g_palco.corpo);
  lv_display_add_event_cb(lv_display_get_default(), [](lv_event_t*) { medidor::inicio_desenho(); }, LV_EVENT_RENDER_START, nullptr);
}

void passo(const EstadoUi& e) {
  g_e = &e;
  if (g_aviso && (int32_t)(lv_tick_get() - g_aviso_ate) >= 0) {
    animar(g_aviso, ex_sobe, 0, -90, mov::kFaixa, mov::sair(), 0, apagar_no_fim);
    g_aviso = nullptr;
  }
  if (g_deck >= (int)e.decks.size()) g_deck = g_parte = 0;
  mov::ajustar(e.painel_cfg.reduzir_animacoes, e.painel_cfg.transicoes_simples);
  if (int n = de_noite(e.painel_cfg, e.hora_ms); tema::g_noite != n) {
    tema::g_noite = n;
    lv_obj_invalidate(g_raiz);
    refazer();
  }
  if (e.campainha.toque || no_meio()) {
    lv_display_trigger_activity(nullptr);
    despertar();
    if (g_repouso) { g_repouso = g_acordando = false; g_sono = Sono::Nao; g_lig.repouso(false); }
  }
  bool descansar = !e.configuracao && lv_display_get_inactive_time(nullptr) >= (uint32_t)e.painel_cfg.repouso_s * 1000u;
  if (!g_repouso && descansar && g_sono == Sono::Nao && g_palco.corpo) {
    g_sono = Sono::Indo;
    g_dialogo.reset();
    dialogo();
    nevoa_para(tema::kPreto);
    animar(g_palco.corpo, ex_nevoa, 256, 0, mov::kDormir / 2, mov::direto(), 0, [](lv_anim_t*) { if (g_sono == Sono::Indo) g_sono = Sono::Foi; });
  } else if (!g_repouso && !descansar && g_sono != Sono::Nao) {
    despertar();
  }
  if (g_sono == Sono::Foi && !g_repouso) {
    g_repouso = true;
    g_pilha.assign(1, Lugar{});  // acorda no Início
    g_rolagem.clear();
    g_lig.repouso(true);
  }
  // Cidade digitada no portal: leva a pessoa até a escolha.
  if (e.clima.busca != g_busca) {
    if (g_busca == BuscaCidade::Nenhuma && e.papel != Papel::Secundario && g_pilha.back().tela != T::Clima && !g_repouso) ir(T::Clima);
    g_busca = e.clima.busca;
  }
  if (e.rev != g_rev) acompanhar(e);
  Cena c = qual_cena();
  bool trocou = c != g_cena;
  if (!trocou && !g_refazer && e.rev == g_rev) return;
  if (trocou && c == Cena::Campainha) {
    g_dialogo.reset();
    dedo::largar();  // o dedo de antes não aperta "Fechar"
  } else if (trocou && dedo::na_tela()) {
    return;  // outra tela não aparece debaixo do dedo
  }
  g_cena = c;
  g_rev = e.rev;
  g_refazer = false;
  montar();
}

std::string tela_json() {
  lv_obj_update_layout(g_raiz);
  std::string s = alvos_e_textos(g_dial ? g_dial : g_palco.corpo);
  std::string dk = g_e && !g_e->decks.empty() ? g_e->decks[g_deck].id : "";
  JsonDocument j;
  if (g_aviso) j.set(g_aviso_texto);
  std::string a;
  serializeJson(j, a);
  return std::string("{\"tela\":\"") + nome_cena() + "\",\"deck\":\"" + dk + "\",\"dialogo\":" + (g_dial ? "true" : "false") + ",\"repouso\":" + (g_cena == Cena::Repouso ? "true" : "false") +
         ",\"animando\":" + (transicoes() || rolando() || g_sono == Sono::Indo ? "true" : "false") + ",\"guarda\":" + (dedo::em_guarda() ? "true" : "false") + ",\"aviso\":" + a + "," + s.substr(1);
}
}  // namespace ui
