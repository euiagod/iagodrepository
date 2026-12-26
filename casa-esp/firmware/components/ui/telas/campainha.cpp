// E5 e E6: alguém tocou, últimos toques, foto.
#include "../ui_interno.h"
namespace ui {
using namespace casa;
void tela_campainha(lv_obj_t* p, const ToqueUi& t) {
  texto(p, "Alguém tocou", 12, 6, 300, tema::grande());
  std::string d = txt::ha(t.ha_s);
  if (t.repeticoes > 1) d += " · " + std::to_string(t.repeticoes) + "x";
  texto(p, d, 312, 4, 160, tema::nome(), tema::kTextoFraco, LV_TEXT_ALIGN_RIGHT);
  if (t.teste) texto(p, "Teste", 312, 31, 160, tema::apoio(), tema::kLigado, LV_TEXT_ALIGN_RIGHT);
  desenhar_foto(p, 0, 56, t);
  std::string id = t.id;
  if (t.som)
    botao(p, 358, 60, 116, 124, "silenciar", "Silenciar", [id] { Intencao i = pedido(Intencao::Tipo::Silenciar); i.toque_id = id; mandar(i); }, true);
  else
    texto(p, "Sem som", 358, 112, 116, tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER);
  botao(p, 358, 192, 116, 124, "fechar", "Fechar", [id] { Intencao i = pedido(Intencao::Tipo::FecharToque); i.toque_id = id; mandar(i); }, true);
}
void tela_toques(lv_obj_t* p) {
  auto& e = est();
  topo(p, "Últimos toques");
  lv_obj_t* l = lista(p, tema::kTopo + 4);
  if (e.historico.empty()) paragrafo(l, "Nenhum toque desde que o painel foi ligado.");
  for (auto& t : e.historico) {
    std::string id = t.id, s = t.foto.estado == EstadoFoto::Pronta ? "Com foto" : "Sem foto";
    if (t.teste) s += " · Teste";
    if (t.repeticoes > 1) s += " · " + std::to_string(t.repeticoes) + "x";
    linha(l, "toque/" + id, t.quando_ms ? txt::dia_hora(t.quando_ms, e.hora_ms, e.painel_cfg.fuso_min) : txt::ha(t.ha_s), s, [id] { ir(T::Foto, id); }, tema::kSino);
  }
}
void tela_foto(lv_obj_t* p, const std::string& id) {
  auto& e = est();
  for (auto& t : e.historico)
    if (t.id == id) {
      topo(p, t.quando_ms ? txt::dia_hora(t.quando_ms, e.hora_ms, e.painel_cfg.fuso_min) : txt::ha(t.ha_s));
      desenhar_foto(p, 64, 56, t);
      return;
    }
  topo(p, "Últimos toques");
  texto(p, "Este toque já saiu da lista.", 40, 140, 400, tema::nome(), tema::kTexto, LV_TEXT_ALIGN_CENTER, 60);
}
}  // namespace ui
