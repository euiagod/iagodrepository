// Deck em grade. A posição dos blocos vem da configuração (EstadoUi::decks).
#include "../ui_interno.h"
namespace ui {
using namespace casa;
void tela_deck(lv_obj_t* p, const Deck& d, int y, int a) {
  auto& e = est();
  // Com um aviso no alto a grade não encolhe abaixo do dedo: rola.
  int g = 5, cl = (tema::kL - 2 * 8 + g) / d.colunas, ca = LV_MAX((a - 4 + g) / d.linhas, tema::kAlvoPrincipal + g);
  p = caixa(p, 0, y, tema::kL, a, tema::kFundo, 0);
  if (ca * d.linhas > a) {
    lv_obj_set_scrollable(p, true);
    lv_obj_set_clickable(p, true);
    lv_obj_set_scroll_dir(p, LV_DIR_VER);
  }
  y = 0;
  int n = 0;
  for (auto& b : blocos_visiveis(d, e.clima)) {
    int x = 8 + b.coluna * cl, yy = y + 2 + b.linha * ca, l = b.largura * cl - g, al = b.altura * ca - g;
    int lp = (int)lv_font_get_line_height(tema::apoio());
    std::string id = "bloco/" + std::to_string(b.coluna) + "-" + std::to_string(b.linha);
    ++n;
    auto duas = [&](const std::string& um, const std::string& dois, const char* ic) {
      lv_obj_t* o = caixa(p, x, yy, l, al);
      int tx = 10;
      if (ic && l >= 200) { lv_obj_align(simbolo(o, ic, 0, 0, tema::kTextoFraco), LV_ALIGN_LEFT_MID, 12, 0); tx = 52; }
      texto(o, um, tx, al / 2 - lp, l - tx - 6, tema::apoio());
      texto(o, dois, tx, al / 2, l - tx - 6, tema::apoio(), tema::kTextoFraco);
      return o;
    };
    switch (b.tipo) {
      case TipoBloco::Relogio: {
        lv_obj_t* o = caixa(p, x, yy, l, al);
        texto(o, txt::hora(e.hora_ms, e.painel_cfg.fuso_min), 0, (al - 45) / 2, l, l >= 130 ? tema::grande() : tema::nome(), tema::kTexto, LV_TEXT_ALIGN_CENTER);
        break;
      }
      case TipoBloco::Clima: {
        lv_obj_t* o = caixa(p, x, yy, l, al);
        simbolo(o, icone_ceu(e.clima.ceu, e.clima.dia), 8, 4, tema::kTextoFraco);
        texto(o, std::to_string(e.clima.graus) + "°", 48, 6, l - 52, tema::nome());
        texto(o, txt::ceu(e.clima.ceu, e.clima.dia), 8, al - lp - 2, l - 14, tema::apoio(), tema::kTextoFraco);
        break;
      }
      case TipoBloco::Conexao: {
        lv_obj_t* o;
        if (l >= 200) o = duas(txt::conexao(e), e.conexao.tempo_real ? "ao vivo" : "", tema::kWifi);
        else {  // estreito: o texto quebra em duas linhas
          o = caixa(p, x, yy, l, al);
          texto(o, e.conexao.conectando_avisos || e.conexao.estado == EstadoConexao::ConectandoWifi || e.conexao.estado == EstadoConexao::Validando ? "Aguarde…" : txt::conexao(e), 6, al / 2 - lp, l - 12, tema::apoio(), tema::kTexto, LV_TEXT_ALIGN_CENTER, 2 * lp);
        }
        alvo(o, id, [] { ir(T::Diagnostico); });
        break;
      }
      case TipoBloco::UltimaVisita: {
        bool ha = !e.historico.empty();
        lv_obj_t* o = duas("Última visita", ha ? txt::dia_hora(e.historico[0].quando_ms, e.hora_ms, e.painel_cfg.fuso_min) : "Nenhum toque", tema::kSino);
        alvo(o, id, [] { ir(T::Toques); }, true);
        break;
      }
      case TipoBloco::ApagarTudo: {
        std::string onde = "Casa toda";
        std::optional<std::string> c;
        if (!b.comodo_id.empty()) {
          c = b.comodo_id;
          onde = "Cômodo removido";
          for (auto& k : e.comodos) if (k.id == b.comodo_id) onde = k.nome;
        }
        alvo(duas("Apagar tudo", onde, tema::kEnergia), id, [c] { confirmar_apagar(c); }, true);
        break;
      }
      case TipoBloco::Aparelho: {
        const Aparelho* k = achar_aparelho(e.aparelhos, b.aparelho_id);
        std::string did = d.id, onde = std::to_string(b.coluna) + "-" + std::to_string(b.linha);
        if (!k) {
          lv_obj_t* o = caixa(p, x, yy, l, al);
          lv_obj_align(simbolo(o, tema::kMais, 0, 0, tema::kTextoFraco), LV_ALIGN_TOP_MID, 0, 6);
          texto(o, b.aparelho_id.empty() ? "Escolher" : "Não achei", 4, al - lp - 4, l - 8, tema::apoio(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER);
          alvo(o, id, [did, onde] { ir(T::EscolherBloco, did, onde); }, true);
          break;
        }
        const Controle* c = achar_controle(*k, b.codigo.empty() ? k->principal : b.codigo);
        cartao_controle(p, x, yy, l, al, *k, c, id);
        break;
      }
    }
  }
  if (!n) texto(p, "Este deck está vazio.", 40, y + 60, 400, tema::nome(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER);
}
}  // namespace ui
