// Quem está na tela, quando redesenhar, repouso e avisos rápidos.
// Prioridade: campainha > configuração > chave recusada > repouso > tela normal.
#include "ui.h"
#include <algorithm>
#include <map>
#include <ArduinoJson.h>
#include "medidor.h"
#include "ui_interno.h"

namespace ui {
using namespace casa;
namespace tema::mov {
namespace { bool g_reduzir = false, g_simples = false; }
void ajustar(bool r, bool s) { g_reduzir = r; g_simples = s; }
int duracao(int ms, Tipo t) { return g_reduzir || (g_simples && t == Tipo::TelaInteira) ? 0 : ms; }
}  // namespace tema::mov

namespace {
enum class Cena { Normal, Campainha, Portal, Chave, Repouso };
Ligacoes g_lig;
const EstadoUi* g_e = nullptr;
lv_obj_t *g_raiz = nullptr, *g_aviso = nullptr;
std::vector<Lugar> g_pilha{Lugar{}};
int g_deck = 0;
std::optional<Dialogo> g_dialogo;
bool g_refazer = true, g_repouso = false, g_acordando = false, g_chave_vista = false;
uint32_t g_rev = 0, g_aviso_ate = 0;
Cena g_cena = Cena::Normal;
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
Cena qual_cena() {
  auto& e = *g_e;
  if (e.campainha.toque) return Cena::Campainha;
  if (e.configuracao) return Cena::Portal;
  bool ruim = e.conexao.estado == EstadoConexao::ChaveInvalida || e.conexao.estado == EstadoConexao::RegiaoDesconhecida;
  if (!ruim) g_chave_vista = false;
  if (g_repouso) return Cena::Repouso;
  return ruim && !g_chave_vista ? Cena::Chave : Cena::Normal;
}
lv_obj_t* rolavel(lv_obj_t* o) {
  for (uint32_t i = 0; i < lv_obj_get_child_count(o); ++i) {
    lv_obj_t* f = lv_obj_get_child(o, i);
    if (lv_obj_is_scrollable(f)) return f;
  }
  return nullptr;
}
bool ocupado() {  // com o dedo na tela ou rolando, não troca nada debaixo dele
  for (lv_indev_t* i = lv_indev_get_next(nullptr); i; i = lv_indev_get_next(i))
    if (lv_indev_get_state(i) == LV_INDEV_STATE_PRESSED || lv_indev_get_scroll_obj(i)) return true;
  return false;
}
void montar() {
  if (!g_tela_id.empty())
    if (lv_obj_t* r = rolavel(g_raiz)) g_rolagem[g_tela_id] = lv_obj_get_scroll_y(r);
  lv_obj_clean(g_raiz);
  limpar_alvos();
  lv_obj_set_style_bg_color(g_raiz, cor(tema::kFundo), 0);
  auto& g = g_pilha.back();
  g_tela_id = std::string(nome_cena()) + "/" + g.a + "/" + g.b + (g.tela == T::Inicio ? std::to_string(g_deck) : "");
  switch (g_cena) {
    case Cena::Campainha: tela_campainha(g_raiz, *g_e->campainha.toque); return;
    case Cena::Portal: tela_portal(g_raiz); break;
    case Cena::Chave: tela_chave(g_raiz); break;
    case Cena::Repouso: tela_repouso(g_raiz); return;
    case Cena::Normal:
      switch (g.tela) {
        case T::Inicio: tela_inicio(g_raiz); break;
        case T::Comodo: tela_comodo(g_raiz, g.a); break;
        case T::Aparelho: tela_aparelho(g_raiz, g.a); break;
        case T::Toques: tela_toques(g_raiz); break;
        case T::Foto: tela_foto(g_raiz, g.a); break;
        default: tela_ajustes(g_raiz, g); break;
      }
  }
  if (lv_obj_t* r = rolavel(g_raiz)) {
    lv_obj_update_layout(g_raiz);
    lv_obj_scroll_to_y(r, std::min<int>(g_rolagem[g_tela_id], lv_obj_get_scroll_y(r) + std::max<int>(0, lv_obj_get_scroll_bottom(r))), LV_ANIM_OFF);
  }
  if (g_dialogo) {  // tudo de baixo sai: só o diálogo pode ser tocado
    lv_obj_clean(g_raiz);
    limpar_alvos();
    auto d = *g_dialogo;
    lv_obj_t* f = caixa(g_raiz, 20, 20, 440, 280);
    lv_obj_t* t = lv_label_create(f);
    lv_label_set_text(t, d.texto.c_str());
    lv_obj_set_width(t, 408);
    lv_obj_set_style_text_font(t, d.texto.size() > 90 ? tema::corpo() : tema::nome(), 0);
    lv_obj_set_style_text_color(t, cor(tema::kTexto), 0);
    lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(t, LV_ALIGN_CENTER, 0, -42);
    auto fim = [](Cb cb) { return [cb] { g_dialogo.reset(); g_refazer = true; if (cb) cb(); }; };
    botao(f, 16, 200, 196, tema::kAlvoPrincipal, "dialogo_nao", d.nao, fim(d.ao_nao), true);
    botao(f, 228, 200, 196, tema::kAlvoPrincipal, "dialogo_sim", d.sim, fim(d.ao_sim), true, tema::kLigado, tema::kSobreLigado);
  }
}
bool no_meio() {  // há algo pela metade: não descansar
  auto& e = *g_e;
  return e.portal || e.codigo_pareamento || (e.campainha.aprendizado && e.campainha.aprendizado->fase != FaseAprendizado::NadaChegou);
}
}  // namespace

const EstadoUi& est() { return *g_e; }
int deck() { return g_deck; }
void refazer() { g_refazer = true; }
void ir(T t, std::string a, std::string b) { g_pilha.push_back({t, std::move(a), std::move(b)}); g_rolagem.erase(std::string(nome_tela(t)) + "/" + g_pilha.back().a + "/" + g_pilha.back().b); refazer(); }
void voltar() { if (g_pilha.size() > 1) g_pilha.pop_back(); refazer(); }
void trocar_deck(int d) { g_deck = d; refazer(); }
void perguntar(Dialogo d) { g_dialogo = std::move(d); refazer(); }
Intencao pedido(Intencao::Tipo t) { Intencao i; i.tipo = t; return i; }
bool mandar(const Intencao& i) {
  Erro e = g_lig.executar(i);
  if (e != Erro::Nenhum) avisar(txt::erro(e));
  refazer();
  return e == Erro::Nenhum;
}
void definir(const std::string& ap, const std::string& c, Valor v) {
  Intencao i = pedido(Intencao::Tipo::Definir);
  i.aparelho_id = ap;
  i.codigo = c;
  i.valor = std::move(v);
  mandar(i);
}
std::shared_ptr<const Imagem> foto(const std::string& t) { return g_lig.foto(t); }
void avisar(const std::string& s) {
  if (g_aviso) lv_obj_delete(g_aviso);
  g_aviso = lv_label_create(lv_layer_top());
  lv_label_set_text(g_aviso, s.c_str());
  lv_obj_set_width(g_aviso, 400);
  lv_obj_set_style_text_font(g_aviso, tema::corpo(), 0);
  lv_obj_set_style_text_color(g_aviso, cor(tema::kFundo), 0);
  lv_obj_set_style_text_align(g_aviso, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_bg_color(g_aviso, cor(tema::kTexto), 0);
  lv_obj_set_style_bg_opa(g_aviso, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(g_aviso, tema::kRaioMenor, 0);
  lv_obj_set_style_pad_all(g_aviso, 10, 0);
  lv_obj_align(g_aviso, LV_ALIGN_TOP_MID, 0, 6);
  g_aviso_ate = lv_tick_get() + 3000;
}
void chave_agora_nao() { g_chave_vista = true; refazer(); }

void iniciar(Ligacoes l) {
  g_lig = std::move(l);
  lv_obj_t* s = lv_screen_active();
  lv_obj_set_style_bg_color(s, cor(tema::kFundo), 0);
  lv_obj_set_scrollable(s, false);
  g_raiz = caixa(s, 0, 0, tema::kL, tema::kA, tema::kFundo, 0);
  // Em repouso o primeiro toque só acorda: a tela embaixo só volta ao soltar.
  lv_obj_set_clickable(g_raiz, true);
  lv_obj_add_event_cb(g_raiz, [](lv_event_t* e) {
    if (g_cena != Cena::Repouso || lv_event_get_target(e) != g_raiz) return;
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) { g_acordando = true; g_lig.repouso(false); }
    if (lv_event_get_code(e) == LV_EVENT_RELEASED && g_acordando) { g_acordando = g_repouso = false; refazer(); }
  }, LV_EVENT_ALL, nullptr);
  texto(g_raiz, "Ligando…", 0, 145, tema::kL, tema::nome(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER);  // E0
  lv_display_add_event_cb(lv_display_get_default(), [](lv_event_t*) { medidor::inicio_desenho(); }, LV_EVENT_RENDER_START, nullptr);
}

void passo(const EstadoUi& e) {
  g_e = &e;
  if (g_aviso && (int32_t)(lv_tick_get() - g_aviso_ate) >= 0) { lv_obj_delete(g_aviso); g_aviso = nullptr; }
  if (g_deck >= (int)e.decks.size()) g_deck = 0;
  tema::mov::ajustar(e.painel_cfg.reduzir_animacoes, e.painel_cfg.transicoes_simples);
  if (e.campainha.toque || no_meio()) {
    lv_display_trigger_activity(nullptr);
    if (g_repouso) { g_repouso = g_acordando = false; g_lig.repouso(false); }
  }
  if (!g_repouso && !e.configuracao && lv_display_get_inactive_time(nullptr) >= (uint32_t)e.painel_cfg.repouso_s * 1000u) {
    g_repouso = true;
    g_dialogo.reset();
    g_pilha.assign(1, Lugar{});  // acorda no Início
    g_rolagem.clear();
    g_lig.repouso(true);
  }
  // Cidade digitada no portal: leva a pessoa até a escolha.
  if (e.clima.busca != g_busca) {
    if (g_busca == BuscaCidade::Nenhuma && e.papel != Papel::Secundario && g_pilha.back().tela != T::Clima && !g_repouso) ir(T::Clima);
    g_busca = e.clima.busca;
  }
  Cena c = qual_cena();
  bool trocou = c != g_cena;
  if (c == Cena::Campainha && trocou) g_dialogo.reset();
  if (!trocou && !g_refazer && e.rev == g_rev) return;
  if (ocupado() && !(trocou && c == Cena::Campainha)) return;  // a campainha não espera ninguém
  if (trocou && c == Cena::Campainha)
    for (lv_indev_t* i = lv_indev_get_next(nullptr); i; i = lv_indev_get_next(i)) lv_indev_wait_release(i);  // o dedo de antes não aperta "Fechar"
  g_cena = c;
  g_rev = e.rev;
  g_refazer = false;
  montar();
}

std::string tela_json() {
  std::string s = alvos_e_textos(g_raiz), d;
  std::string dk = g_e && !g_e->decks.empty() ? g_e->decks[g_deck].id : "";
  d = std::string("{\"tela\":\"") + nome_cena() + "\",\"deck\":\"" + dk + "\",\"dialogo\":" + (g_dialogo && g_cena != Cena::Campainha ? "true" : "false") + ",\"repouso\":" + (g_cena == Cena::Repouso ? "true" : "false") + ",\"aviso\":";
  JsonDocument j;
  if (g_aviso) j.set(lv_label_get_text(g_aviso)); 
  std::string a;
  serializeJson(j, a);
  return d + a + "," + s.substr(1);
}
}  // namespace ui
