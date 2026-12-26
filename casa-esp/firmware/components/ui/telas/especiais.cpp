// E1, E8 e E9: configurar, chave recusada e repouso.
#include "../ui_interno.h"
namespace ui {
using namespace casa;
void tela_portal(lv_obj_t* p) {
  auto& e = est();
  if (!e.portal) {
    texto(p, "Vamos configurar", 20, 40, 440, tema::grande(), tema::kTexto, LV_TEXT_ALIGN_CENTER);
    texto(p, "O painel cria uma rede Wi-Fi só para isso e a desliga sozinho em 10 minutos.", 40, 110, 400, tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER, 80);
    botao(p, 120, 220, 240, 72, "abrir_portal", "Abrir configuração", [] { mandar(pedido(Intencao::Tipo::AbrirPortal)); }, true);
    return;
  }
  auto& o = *e.portal;
  std::string s = txt::portal(e);
  if (o.passo == PassoPortal::Testando || o.passo == PassoPortal::Pronto) {
    texto(p, s, 40, 110, 400, tema::nome(), tema::kTexto, LV_TEXT_ALIGN_CENTER, 100);
    return;
  }
  texto(p, "Vamos configurar", 12, 8, 300, tema::nome());
  char b[24];
  snprintf(b, sizeof b, "%d:%02d", o.expira_s / 60, o.expira_s % 60);
  texto(p, b, 390, 8, 78, tema::nome(), tema::kTextoFraco, LV_TEXT_ALIGN_RIGHT);
  lv_obj_t* q = lv_qrcode_create(p);
  lv_qrcode_set_size(q, 170);
  lv_qrcode_set_dark_color(q, lv_color_black());
  lv_qrcode_set_light_color(q, lv_color_white());
  lv_qrcode_set_quiet_zone(q, true);
  std::string w = "WIFI:T:WPA;S:" + o.rede + ";P:" + o.senha + ";;";  // rede do próprio painel, temporária
  lv_qrcode_update(q, w.c_str(), (uint32_t)w.size());
  lv_obj_set_pos(q, 12, 46);
  int y = 46;
  if (!s.empty()) { texto(p, s, 196, y, 276, tema::apoio(), tema::kProblema, LV_TEXT_ALIGN_LEFT, 88); y += 90; }
  else { texto(p, "No celular, entre na rede", 196, y, 276, tema::corpo()); y += 26; }
  texto(p, o.rede, 196, y, 276, tema::nome(), tema::kLigado);
  texto(p, "com a senha", 196, y + 30, 276, tema::corpo());
  texto(p, o.senha, 196, y + 54, 276, tema::nome(), tema::kLigado);
  if (s.empty()) texto(p, "A página abre sozinha. Se não abrir, digite 192.168.4.1", 196, y + 90, 276, tema::apoio(), tema::kTextoFraco, LV_TEXT_ALIGN_LEFT, 66);
  if (e.aparelhos.empty()) texto(p, "A chave fica só neste painel.", 12, 262, 300, tema::apoio(), tema::kTextoFraco);
  botao(p, 330, 252, 142, tema::kAlvoPrincipal, "fechar_portal", "Cancelar", [] { mandar(pedido(Intencao::Tipo::FecharPortal)); }, true);
}
void tela_chave(lv_obj_t* p) {
  bool regiao = est().conexao.estado == EstadoConexao::RegiaoDesconhecida;
  lv_obj_align(simbolo(p, tema::kCadeado, 0, 0, tema::kProblema, tema::icone_grande()), LV_ALIGN_TOP_MID, 0, 16);
  texto(p, regiao ? "Não reconheço a região desta chave. Nada foi enviado." : "A chave da Tuya venceu ou foi cancelada. Luzes e campainha não funcionam até você colocar outra.",
        30, 76, 420, tema::nome(), tema::kTexto, LV_TEXT_ALIGN_CENTER, 120);
  botao(p, 10, 236, 148, 72, "trocar_chave", "Trocar chave", [] { mandar(pedido(Intencao::Tipo::AbrirPortal)); }, true, tema::kLigado, tema::kSobreLigado);
  if (!regiao) botao(p, 166, 236, 148, 72, "tentar_de_novo", "Tentar de novo", [] { mandar(pedido(Intencao::Tipo::TentarDeNovo)); }, true);
  botao(p, 322, 236, 148, 72, "agora_nao", "Agora não", chave_agora_nao, true);
}
void tela_repouso(lv_obj_t* p) {
  auto& e = est();
  lv_obj_set_style_bg_color(p, lv_color_black(), 0);
  texto(p, txt::hora(e.hora_ms, e.painel_cfg.fuso_min), 0, 100, tema::kL, tema::relogio(), tema::kTexto, LV_TEXT_ALIGN_CENTER);
  if (e.clima.valido) texto(p, std::to_string(e.clima.graus) + "° " + txt::ceu(e.clima.ceu, e.clima.dia), 40, 190, 400, tema::nome(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER);
  std::string s;
  if (e.conexao.estado == EstadoConexao::ChaveInvalida) s = "Chave da Tuya recusada";
  else if (e.conexao.estado != EstadoConexao::Pronto && !(e.conexao.estado == EstadoConexao::SemTempoReal && !e.conexao.desatualizado)) s = "Campainha sem aviso";
  else if (e.campainha.configurada && e.campainha.online == false) s = "Campainha sem sinal";
  if (!s.empty()) texto(p, s, 20, 262, 440, tema::nome(), tema::kProblema, LV_TEXT_ALIGN_CENTER);
}
}  // namespace ui
