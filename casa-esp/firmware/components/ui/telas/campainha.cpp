// E5 e E6: alguém tocou, últimos toques, foto.
#include <algorithm>
#include "../ui_interno.h"
namespace ui {
using namespace casa;
namespace mov = tema::mov;
namespace {
Intencao do_toque(Intencao::Tipo t, const std::string& id) { Intencao i = pedido(t); i.toque_id = id; return i; }

// Anéis que saem do sino enquanto ele toca. É a única animação sem fim desta tela.
constexpr int kOnda = 184;
int g_fase = 0;
void desenhar_onda(lv_event_t* e) {
  lv_area_t r;
  lv_obj_get_coords((lv_obj_t*)lv_event_get_target(e), &r);
  for (int k = 0; k < 2; ++k) {
    int f = (g_fase + k * 128) & 255;
    lv_draw_arc_dsc_t d;
    lv_draw_arc_dsc_init(&d);
    d.center = {(r.x1 + r.x2 + 1) / 2, (r.y1 + r.y2 + 1) / 2};
    d.radius = (uint16_t)(52 + f * 38 / 256);
    d.width = 3;
    d.start_angle = 0;
    d.end_angle = 360;
    d.color = cor(misturar(tema::d().realce, tema::kFundo, 60 + f * 196 / 256));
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
lv_obj_t* botao_alto(lv_obj_t* p, int x, int y, int l, int a, const std::string& id, const char* ic, const std::string& s, Cb cb, int32_t fundo, uint32_t letra) {
  Visual v;
  v.fundo = fundo;
  lv_obj_t* o = carta(p, id, x, y, l, a, v);
  simbolo(o, ic, l / 2, a / 2 - 14, letra, tema::icone_grande());
  texto(o, s, 2, a / 2 + 18, l - 4, tema::apoio(), letra, LV_TEXT_ALIGN_CENTER);
  if (cb) alvo(o, id, std::move(cb), true);
  return o;
}
}  // namespace

void tela_campainha(lv_obj_t* p, const ToqueUi& t) {
  const auto& d = tema::d();
  std::string id = t.id, ha = txt::ha(t.ha_s);
  if (t.repeticoes > 1) ha += " · " + std::to_string(t.repeticoes) + "x";
  if (t.teste) ha += " · Teste";
  constexpr int kPalco = 384;
  bool com_foto = t.foto.estado == EstadoFoto::Pronta && desenhar_foto(p, 0, 0, kPalco, 288, t);
  if (com_foto) {
    texto(p, "Alguém tocou", 10, 289, 170, tema::nome());
    texto(p, ha, 184, 292, 194, tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_RIGHT);
  } else {
    int cx = kPalco / 2, cy = 96;
    onda(p, cx, cy, t.som);
    bool novo_toque = tela_nova();
    lv_obj_t* s = caixa(p, cx - 48, cy - 48, 96, 96, t.som ? d.cheio : tema::kCartaoAlto, 48, "sino");
    simbolo(s, t.som ? tema::kSinoToca : tema::kSino, 48, 48, t.som ? d.sobre : tema::kTexto, tema::icone_grande());
    texto(p, "Alguém tocou", 8, 184, kPalco - 16, tema::grande(), tema::kTexto, LV_TEXT_ALIGN_CENTER);
    texto(p, ha, 8, 232, kPalco - 16, tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER);
    bool espera = buscando(t.foto);
    std::string f = espera ? "Buscando foto…" : txt::sem_foto(t.foto.motivo);
    auto n = caber(f, kPalco - 44, 50, tema::corpo());
    texto(p, f, 22, 262, kPalco - 44, n.fonte, espera ? tema::kTextoFraco : tema::kTexto, LV_TEXT_ALIGN_CENTER, n.altura);
    if (novo_toque) entrar_filhos(p, 0, 18);
  }
  int x = kPalco + 4, l = tema::kL - x - 6, a = 150;
  if (t.som) botao_alto(p, x, 6, l, a, "silenciar", tema::kSinoMudo, "Silenciar", [id] { mandar(do_toque(Intencao::Tipo::Silenciar, id)); }, tema::kCartaoAlto, tema::kTexto);
  else botao_alto(p, x, 6, l, a, "mudo", tema::kSinoMudo, "Sem som", nullptr, tema::kFundo, tema::kTextoFraco);
  botao_alto(p, x, 6 + a + 8, l, a, "fechar", tema::kXis, "Fechar", [id] { mandar(do_toque(Intencao::Tipo::FecharToque, id)); }, tema::kCartaoAlto, tema::kTexto);
}
void tela_toques(lv_obj_t* p) {
  auto& e = est();
  topo(p, "Últimos toques");
  if (e.historico.empty()) return vazio(p, tema::kTopo, 230, tema::kSino, "Nenhum toque desde que o painel foi ligado.");
  lv_obj_t* l = lista(p, tema::kTopo + 4);
  for (auto& t : e.historico) {
    std::string id = t.id, s = t.foto.estado == EstadoFoto::Pronta ? "Com foto" : "Sem foto";
    if (t.teste) s += " · Teste";
    if (t.repeticoes > 1) s += " · " + std::to_string(t.repeticoes) + "x";
    linha(l, "toque/" + id, t.quando_ms ? txt::dia_hora(t.quando_ms, e.hora_ms, e.painel_cfg.fuso_min) : txt::ha(t.ha_s), s, [id] { ir(T::Foto, id); }, t.foto.estado == EstadoFoto::Pronta ? tema::kCamera : tema::kSino);
  }
  if (tela_nova()) entrar_filhos(l, 0, 14);
}
void tela_foto(lv_obj_t* p, const std::string& id) {
  auto& e = est();
  for (auto& t : e.historico)
    if (t.id == id) {
      topo(p, t.quando_ms ? txt::dia_hora(t.quando_ms, e.hora_ms, e.painel_cfg.fuso_min) : txt::ha(t.ha_s));
      if (t.foto.estado != EstadoFoto::Pronta || !desenhar_foto(p, 0, tema::kTopo, tema::kL, tema::kA - tema::kTopo, t))
        vazio(p, tema::kTopo, 230, buscando(t.foto) ? tema::kCamera : tema::kSemCamera, buscando(t.foto) ? "Buscando foto…" : txt::sem_foto(t.foto.motivo));
      return;
    }
  topo(p, "Últimos toques");
  vazio(p, tema::kTopo, 230, tema::kSemCamera, "Este toque já saiu da lista.");
}
}  // namespace ui
