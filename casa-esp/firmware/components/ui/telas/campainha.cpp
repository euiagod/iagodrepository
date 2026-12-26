// E5 e E6: alguém tocou, últimos toques, foto.
#include <algorithm>
#include "../ui_interno.h"
namespace ui {
using namespace casa;
namespace mov = tema::mov;
namespace {
Intencao do_toque(Intencao::Tipo t, const std::string& id) { Intencao i = pedido(t); i.toque_id = id; return i; }

// Anéis que saem do sino enquanto ele toca. É a única animação sem fim desta tela.
constexpr int kOnda = 172;
int g_fase = 0;
void desenhar_onda(lv_event_t* e) {
  lv_area_t r;
  lv_obj_get_coords((lv_obj_t*)lv_event_get_target(e), &r);
  for (int k = 0; k < 2; ++k) {
    int f = (g_fase + k * 128) & 255;
    lv_draw_arc_dsc_t d;
    lv_draw_arc_dsc_init(&d);
    d.center = {(r.x1 + r.x2 + 1) / 2, (r.y1 + r.y2 + 1) / 2};
    d.radius = (uint16_t)(46 + f * 38 / 256);
    d.width = 3;
    d.start_angle = 0;
    d.end_angle = 360;
    d.color = cor(misturar(tema::kLaranja, tema::kFundo, 60 + f * 196 / 256));
    lv_draw_arc(lv_event_get_layer(e), &d);
  }
}
void ex_onda(void* o, int32_t v) {
  v &= ~7;  // 32 passos por volta: cerca de 20 quadros por segundo, só na área do sino
  if (v == g_fase) return;
  g_fase = v;
  lv_obj_invalidate((lv_obj_t*)o);
}
void onda(lv_obj_t* p, int cx, int cy, bool viva) {
  if (!viva || mov::parado()) return;
  bool novo;
  lv_obj_t* o = objeto(p, "onda", cx - kOnda / 2, cy - kOnda / 2, novo, [](lv_obj_t* q) { lv_obj_t* k = lv_obj_create(q); lv_obj_remove_style_all(k); return k; });
  if (!novo) return;
  lv_obj_set_size(o, kOnda, kOnda);
  lv_obj_add_event_cb(o, desenhar_onda, LV_EVENT_DRAW_MAIN, nullptr);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, o);
  lv_anim_set_exec_cb(&a, ex_onda);
  lv_anim_set_values(&a, 0, 255);
  lv_anim_set_duration(&a, mov::kPulso);
  lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
  lv_anim_start(&a);
}
bool buscando(const FotoUi& f) { return f.estado == EstadoFoto::Pedindo || f.estado == EstadoFoto::Aguardando || f.estado == EstadoFoto::Baixando; }
}  // namespace

void tela_campainha(lv_obj_t* p, const ToqueUi& t) {
  std::string id = t.id, ha = txt::ha(t.ha_s);
  if (t.repeticoes > 1) ha += " · " + std::to_string(t.repeticoes) + "x";
  if (t.teste) ha += " · Teste";
  constexpr int kUtil = tema::kL - 2 * tema::kMargem;
  bool com_foto = t.foto.estado == EstadoFoto::Pronta && desenhar_foto(p, 0, 0, tema::kL, tema::kA, t);
  if (com_foto) {  // a foto ocupa tudo; o aviso fica por cima, como uma notificação
    lv_obj_t* f = carta(p, "faixa", tema::kMargem, tema::kMargem, kUtil, 60, Visual{});
    simbolo(caixa(f, 12, 10, 40, 40, t.som ? tema::kLaranja : tema::kBolha, 20, "sino"), t.som ? tema::kSinoToca : tema::kSino, 20, 20, tema::kBranco, tema::icone_menor());
    texto(f, "Alguém na porta", 64, 9, kUtil - 80, tema::titulo());
    texto(f, ha, 64, 33, kUtil - 80, tema::apoio(), tema::kTextoFraco);
  } else {
    int cx = tema::kL / 2, cy = 88;
    onda(p, cx, cy, t.som);
    bool novo_toque = tela_nova();
    simbolo(caixa(p, cx - 42, cy - 42, 84, 84, t.som ? tema::kLaranja : tema::kCartaoAlto, 42, "sino"), t.som ? tema::kSinoToca : tema::kSino, 42, 42, tema::kBranco, tema::icone_grande());
    texto(p, "Alguém na porta", 20, 150, 440, tema::grande(), tema::kTexto, LV_TEXT_ALIGN_CENTER);
    bool espera = buscando(t.foto);
    texto(p, ha, 20, 186, 440, tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER);
    std::string f = espera ? "Buscando foto…" : txt::sem_foto(t.foto.motivo);
    auto n = caber(f, 440, 36, tema::nome());
    texto(p, f, 20, 214, 440, n.fonte, espera ? tema::kTextoFraco : tema::kTexto, LV_TEXT_ALIGN_CENTER, n.altura);
    if (novo_toque) entrar_filhos(p, 0, 18);
  }
  constexpr int l = (kUtil - tema::kEspaco) / 2, a = tema::kAlvoPrincipal, y = tema::kA - 10 - a;
  if (t.som) botao(p, tema::kMargem, y, l, a, "silenciar", "Silenciar", [id] { mandar(do_toque(Intencao::Tipo::Silenciar, id)); }, true, tema::kCartaoAlto, tema::kTexto, tema::kSinoMudo);
  else {
    lv_obj_t* o = caixa(p, tema::kMargem, y, l, a, tema::kCartao, 28, "mudo");
    simbolo(o, tema::kSinoMudo, l / 2 - 42, a / 2, tema::kTextoFraco, tema::icone_menor());
    texto(o, "Sem som", l / 2 - 20, a / 2 - 10, 90, tema::nome(), tema::kTextoFraco);
  }
  botao(p, tema::kMargem + l + tema::kEspaco, y, l, a, "fechar", "Fechar", [id] { mandar(do_toque(Intencao::Tipo::FecharToque, id)); }, true, tema::kAcao, tema::kBranco);
}
void tela_toques(lv_obj_t* p) {
  auto& e = est();
  cabecalho(p, "Porta");
  barra(p);
  int y = tema::kTopo, usado = faixa_aviso(p, y);
  if (usado) y += usado + tema::kEspaco;
  if (e.historico.empty()) return vazio(p, y, tema::kFimMiolo - y, tema::kSino, "Nenhum toque desde que o painel foi ligado.");
  lv_obj_t* l = lista(p, y, tema::kFimMiolo - y);
  for (auto& t : e.historico) {
    std::string id = t.id, s = t.foto.estado == EstadoFoto::Pronta ? "Com foto" : "Sem foto";
    if (t.teste) s += " · Teste";
    if (t.repeticoes > 1) s += " · " + std::to_string(t.repeticoes) + "x";
    linha(l, "toque/" + id, t.quando_ms ? txt::dia_hora(t.quando_ms, e.hora_ms, e.painel_cfg.fuso_min) : txt::ha(t.ha_s), s, [id] { ir(T::Foto, id); }, t.foto.estado == EstadoFoto::Pronta ? tema::kCamera : tema::kSino);
  }
  agrupar(l);
  if (tela_nova()) entrar_filhos(l, 0, 14);
}
void tela_foto(lv_obj_t* p, const std::string& id) {
  auto& e = est();
  for (auto& t : e.historico)
    if (t.id == id) {
      topo(p, t.quando_ms ? txt::dia_hora(t.quando_ms, e.hora_ms, e.painel_cfg.fuso_min) : txt::ha(t.ha_s));
      if (t.foto.estado != EstadoFoto::Pronta || !desenhar_foto(p, 0, tema::kTopo, tema::kL, tema::kA - tema::kTopo, t))
        vazio(p, tema::kTopo, 236, buscando(t.foto) ? tema::kCamera : tema::kSemCamera, buscando(t.foto) ? "Buscando foto…" : txt::sem_foto(t.foto.motivo));
      return;
    }
  topo(p, "Toque");
  vazio(p, tema::kTopo, 236, tema::kSemCamera, "Este toque já saiu da lista.");
}
}  // namespace ui
