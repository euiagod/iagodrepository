// E3 e E4: cômodo e aparelho.
#include <cstdlib>
#include "../ui_interno.h"
namespace ui {
using namespace casa;
void tela_comodo(lv_obj_t* p, const std::string& id) {
  auto& e = est();
  std::string n = "Outros";
  for (auto& c : e.comodos) if (c.id == id) n = c.nome;
  topo(p, n, 136);
  if (!id.empty()) botao(p, tema::kL - 138, 0, 130, tema::kTopo, "apagar_comodo", "Apagar tudo", [id] { confirmar_apagar(id); });
  int y = tema::kTopo + 4;
  y += faixa_aviso(p, y);
  auto v = do_comodo(id);
  if (v.empty()) {
    texto(p, "Nada aqui ainda. Escolha os aparelhos em Ajustes.", 40, 130, 400, tema::nome(), tema::kTexto, LV_TEXT_ALIGN_CENTER, 90);
    return;
  }
  lv_obj_t* area = caixa(p, 0, y, tema::kL, tema::kA - y, tema::kFundo, 0);
  lv_obj_set_scrollable(area, true);
  lv_obj_set_clickable(area, true);
  lv_obj_set_scroll_dir(area, LV_DIR_VER);
  lv_obj_set_style_pad_bottom(area, 8, 0);
  int i = 0;
  auto um = [&](const Aparelho& a, const Controle* c) {
    cartao_controle(area, 8 + (i % 2) * 236, 4 + (i / 2) * 104, 228, 96, a, c, "aparelho/" + a.id + (c ? "/" + c->codigo : ""));
    ++i;
  };
  for (auto* a : v) {
    auto cs = interruptores(*a);
    if (cs.empty()) um(*a, nullptr);
    for (auto* c : cs) um(*a, c);
  }
}

namespace { struct Dono { std::string a, c; }; }  // de quem é a barra
void tela_aparelho(lv_obj_t* p, const std::string& id) {
  const Aparelho* a = achar_aparelho(est().aparelhos, id);
  topo(p, a ? a->nome : "Aparelho");
  lv_obj_t* l = lista(p, tema::kTopo + 4);
  if (!a) return paragrafo(l, "Este aparelho não está mais na conta.");
  if (!a->online) paragrafo(l, "Sem sinal", tema::kProblema);
  else if (a->desatualizado) paragrafo(l, "Pode ter mudado", tema::kProblema);
  bool algum = false;
  std::string aid = a->id;
  for (auto& c : a->controles) {
    std::string cod = c.codigo, nome = txt::nome_controle(c);
    if (c.tipo == TipoControle::Liga) {
      algum = true;
      lv_obj_t* o = linha(l, "controle/" + cod, nome, txt::estado(*a, &c), [aid, cod] {
        const Aparelho* k = achar_aparelho(est().aparelhos, aid);
        const Controle* q = k ? achar_controle(*k, cod) : nullptr;
        if (q) alternar(*k, *q);
      });
      (void)o;
    } else if (c.tipo == TipoControle::Faixa) {
      algum = true;
      auto val = c.desejado ? c.desejado : c.confirmado;
      auto* n = val ? std::get_if<int64_t>(&*val) : nullptr;
      lv_obj_t* o = caixa(l, 0, 0, tema::kL - 2 * tema::kMargem, 96);
      texto(o, nome, 14, 10, 260, tema::corpo());
      std::string t = !n ? "—" : c.desejado ? "Ajustando…" : c.unidade.empty() || c.unidade == "%" ? std::to_string(para_pct(c, *n)) + "%" : valor_com_unidade(c, *n);
      if (c.fase == FaseComando::Falhou) t = "Não deu certo";
      if (c.fase == FaseComando::SemConfirmacao) t = "Não consegui confirmar";
      lv_obj_t* r = texto(o, t, 220, 10, 226, tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_RIGHT);
      lv_obj_t* s = lv_slider_create(o);
      lv_obj_set_size(s, 400, 24);
      lv_obj_set_pos(s, 30, 54);
      lv_obj_set_ext_click_area(s, 16);
      lv_slider_set_range(s, c.minimo > 0 ? 1 : 0, 100);
      lv_slider_set_value(s, n ? para_pct(c, *n) : 0, LV_ANIM_OFF);
      lv_obj_set_style_bg_color(s, cor(tema::kBorda), LV_PART_MAIN);
      lv_obj_set_style_bg_color(s, cor(tema::kLigado), LV_PART_INDICATOR);
      lv_obj_set_style_bg_color(s, cor(tema::kTexto), LV_PART_KNOB);
      alvo(s, "faixa/" + cod, nullptr, true);
      lv_obj_set_press_lock(s, true);
      lv_obj_add_event_cb(s, [](lv_event_t* e) {
        auto* s = (lv_obj_t*)lv_event_get_target(e);
        auto* d = (Dono*)lv_obj_get_user_data(s);
        const Aparelho* k = achar_aparelho(est().aparelhos, d->a);
        const Controle* q = k ? achar_controle(*k, d->c) : nullptr;
        int pct = (int)lv_slider_get_value(s);
        std::string t = !q || q->unidade.empty() || q->unidade == "%" ? std::to_string(pct) + "%" : valor_com_unidade(*q, de_pct(*q, pct));
        lv_label_set_text((lv_obj_t*)lv_event_get_user_data(e), t.c_str());
      }, LV_EVENT_VALUE_CHANGED, r);  // um envio só, ao soltar
      auto* d = new Dono{aid, cod};
      lv_obj_set_user_data(s, d);
      lv_obj_add_event_cb(s, [](lv_event_t* e) {
        auto* d = (Dono*)lv_event_get_user_data(e);
        if (lv_event_get_code(e) == LV_EVENT_DELETE) { delete d; return; }
        if (lv_event_get_code(e) != LV_EVENT_RELEASED) return;
        const Aparelho* k = achar_aparelho(est().aparelhos, d->a);
        const Controle* q = k ? achar_controle(*k, d->c) : nullptr;
        if (q) definir(d->a, d->c, Valor(de_pct(*q, (int)lv_slider_get_value((lv_obj_t*)lv_event_get_target(e)))));
      }, LV_EVENT_ALL, d);
    } else if (c.tipo == TipoControle::Opcao) {
      algum = true;
      auto val = c.desejado ? c.desejado : c.confirmado;
      auto* s = val ? std::get_if<std::string>(&*val) : nullptr;
      paragrafo(l, nome + (c.desejado ? " · Ajustando…" : c.fase == FaseComando::Falhou ? " · Não deu certo" : c.fase == FaseComando::SemConfirmacao ? " · Não consegui confirmar" : ""));
      lv_obj_t* f = caixa(l, 0, 0, tema::kL - 2 * tema::kMargem, 10, tema::kFundo, 0);
      lv_obj_set_height(f, LV_SIZE_CONTENT);
      lv_obj_set_flex_flow(f, LV_FLEX_FLOW_ROW_WRAP);
      lv_obj_set_style_pad_gap(f, tema::kEspaco, 0);
      for (auto& op : c.opcoes) {
        bool esta = s && *s == op;
        botao(f, 0, 0, 146, tema::kAlvo, "opcao/" + cod + "/" + op, (esta ? "· " : "") + txt::opcao(op), [aid, cod, op] { definir(aid, cod, Valor(op)); }, false,
              esta ? tema::kLigado : tema::kCartaoAlto, esta ? tema::kSobreLigado : tema::kTexto);
      }
    } else if (c.tipo == TipoControle::Cor) {
      auto agora = cor_atual(c);
      if (!agora) continue;  // formato desconhecido: não oferecer o que não sabemos mandar
      algum = true;
      paragrafo(l, nome + (c.desejado ? " · Ajustando…" : c.fase == FaseComando::Falhou ? " · Não deu certo" : c.fase == FaseComando::SemConfirmacao ? " · Não consegui confirmar" : ""));
      lv_obj_t* f = caixa(l, 0, 0, tema::kL - 2 * tema::kMargem, 10, tema::kFundo, 0);
      lv_obj_set_height(f, LV_SIZE_CONTENT);
      lv_obj_set_flex_flow(f, LV_FLEX_FLOW_ROW_WRAP);
      lv_obj_set_style_pad_gap(f, tema::kEspaco, 0);
      static const int hs[] = {0, 30, 55, 120, 180, 210, 270, 320};
      int brilho = LV_MAX(agora->v, 1);
      for (int h : hs) {
        lv_obj_t* o = caixa(f, 0, 0, 106, tema::kAlvo, 0);
        lv_obj_set_style_bg_color(o, lv_color_hsv_to_rgb((uint16_t)h, 85, 90), 0);
        if (std::abs(agora->h - h) <= 2) { lv_obj_set_style_border_width(o, 4, 0); lv_obj_set_style_border_color(o, cor(tema::kTexto), 0); }
        alvo(o, "cor/" + cod + "/" + std::to_string(h), [aid, cod, h, brilho] { definir(aid, cod, Valor(std::to_string(h) + ",100," + std::to_string(brilho))); });
      }
    } else if (c.confirmado) {
      std::string v;
      auto ls = leituras(*a);
      const Leitura* lt = nullptr;
      for (auto& x : ls) if (x.codigo == cod) lt = &x;
      if (lt) {
        algum = true;
        linha(l, "", nome + ": " + txt::leitura(*lt), txt::leitura_quando(*lt, est()), nullptr, lt->tipo == TipoLeitura::Temperatura ? tema::kTermometro : nullptr);
        continue;
      }
      if (auto* b = std::get_if<bool>(&*c.confirmado)) v = *b ? "Sim" : "Não";
      else if (auto* n = std::get_if<int64_t>(&*c.confirmado)) v = c.numerico ? valor_com_unidade(c, *n) : std::to_string(*n);
      else v = std::get<std::string>(*c.confirmado);
      linha(l, "", nome, v, nullptr);
    }
  }
  if (!algum) paragrafo(l, a->carregando ? "Buscando os controles…" : "Sem controle disponível");
}
}  // namespace ui
