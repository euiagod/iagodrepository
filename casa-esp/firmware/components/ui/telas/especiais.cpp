// E1, E8 e E9: configurar, chave recusada e repouso.
#include "../ui_interno.h"
namespace ui {
using namespace casa;
void tela_portal(lv_obj_t* p) {
  auto& e = est();
  const auto& d = tema::d();
  if (!e.portal) {
    simbolo(p, tema::kCasa, tema::kL / 2, 52, d.realce, tema::icone_grande());
    texto(p, "Vamos configurar", 20, 86, 440, tema::grande(), tema::kTexto, LV_TEXT_ALIGN_CENTER);
    texto(p, "O painel cria uma rede Wi-Fi só para isso e a desliga sozinho em 10 minutos.", 50, 144, 380, tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER, 54);
    botao(p, 110, 228, 260, 72, "abrir_portal", "Abrir configuração", [] { mandar(pedido(Intencao::Tipo::AbrirPortal)); }, true, d.cheio, d.sobre);
    if (tela_nova()) entrar_filhos(p, 0, 14);
    return;
  }
  auto& o = *e.portal;
  std::string s = txt::portal(e);
  if (o.passo == PassoPortal::Testando || o.passo == PassoPortal::Pronto) {
    bool pronto = o.passo == PassoPortal::Pronto;
    Visual v;
    v.fundo = tema::kFundo;
    v.ix = v.iy = 60;
    v.ir = 40;
    v.pendente = !pronto;
    v.circulo = pronto ? (int32_t)d.penumbra : (int32_t)tema::kCartao;
    lv_obj_t* c = carta(p, "andamento", 180, 56, 120, 120, v);
    simbolo(c, pronto ? tema::kCerto : tema::kWifi, 60, 60, pronto ? d.realce : tema::kTextoFraco, tema::icone_grande());
    texto(p, s, 40, 194, 400, tema::nome(), tema::kTexto, LV_TEXT_ALIGN_CENTER, 62);
    return;
  }
  texto(p, "Vamos configurar", 14, 10, 300, tema::nome());
  char b[24];
  snprintf(b, sizeof b, "%d:%02d", o.expira_s / 60, o.expira_s % 60);
  texto(p, b, 366, 10, 100, tema::nome(), tema::kTextoFraco, LV_TEXT_ALIGN_RIGHT);
  std::string w = "WIFI:T:WPA;S:" + o.rede + ";P:" + o.senha + ";;";  // rede do próprio painel, temporária
  bool novo;
  lv_obj_t* q = objeto(p, "qr/" + w, 14, 52, novo, lv_qrcode_create);
  if (novo) {
    lv_qrcode_set_size(q, 176);
    lv_qrcode_set_dark_color(q, lv_color_black());
    lv_qrcode_set_light_color(q, lv_color_white());
    lv_qrcode_set_quiet_zone(q, true);
    lv_qrcode_update(q, w.c_str(), (uint32_t)w.size());
  }
  int y = 50, x = 208, l = 262;
  if (!s.empty()) { texto(p, s, x, y, l, tema::apoio(), tema::kProblema, LV_TEXT_ALIGN_LEFT, 88); y += 92; }
  else { texto(p, "No celular, entre na rede", x, y, l, tema::apoio(), tema::kTextoFraco); y += 22; }
  texto(p, o.rede, x, y, l, tema::nome());
  texto(p, "com a senha", x, y + 34, l, tema::apoio(), tema::kTextoFraco);
  texto(p, o.senha, x, y + 56, l, tema::nome(), d.realce);
  if (s.empty()) texto(p, "A página abre sozinha. Se não abrir, digite 192.168.4.1", x, y + 98, l, tema::apoio(), tema::kTextoFraco, LV_TEXT_ALIGN_LEFT, 66);
  if (e.aparelhos.empty()) { simbolo(p, tema::kCadeado, 28, 276, tema::kTextoFraco, tema::icone_menor()); texto(p, "A chave fica só neste painel.", 48, 265, 270, tema::apoio(), tema::kTextoFraco); }
  botao(p, 326, 246, 146, tema::kAlvoPrincipal, "fechar_portal", "Cancelar", [] { mandar(pedido(Intencao::Tipo::FecharPortal)); }, true);
}
void tela_chave(lv_obj_t* p) {
  const auto& d = tema::d();
  bool regiao = est().conexao.estado == EstadoConexao::RegiaoDesconhecida;
  Visual v;
  v.fundo = tema::kFundo;
  v.ix = v.iy = v.ir = 40;
  v.circulo = 0x35201F;
  simbolo(carta(p, "cadeado", 200, 18, 80, 80, v), tema::kCadeado, 40, 40, tema::kProblema, tema::icone_grande());
  texto(p, regiao ? "Não reconheço a região desta chave." : "A chave da Tuya venceu ou foi cancelada.", 20, 112, 440, tema::nome(), tema::kTexto, LV_TEXT_ALIGN_CENTER, 60);
  texto(p, regiao ? "Nada foi enviado." : "Luzes e campainha não funcionam até você colocar outra.", 20, 176, 440, tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER, 52);
  int y = 240, a = 72;
  botao(p, 8, y, 150, a, "trocar_chave", "Trocar chave", [] { mandar(pedido(Intencao::Tipo::AbrirPortal)); }, true, d.cheio, d.sobre);
  if (!regiao) botao(p, 165, y, 150, a, "tentar_de_novo", "Tentar de novo", [] { mandar(pedido(Intencao::Tipo::TentarDeNovo)); }, true);
  botao(p, 322, y, 150, a, "agora_nao", "Agora não", chave_agora_nao, true, tema::kCartao);
  if (tela_nova()) entrar_filhos(p, 0, 14);
}
void tela_repouso(lv_obj_t* p) {
  auto& e = est();
  int f = e.painel_cfg.fuso_min;
  texto(p, txt::hora(e.hora_ms, f), 0, 84, tema::kL, tema::relogio(), 0xD9DCDF, LV_TEXT_ALIGN_CENTER);
  std::string s = txt::data(e.hora_ms, f);
  if (e.clima.valido) s += (s.empty() ? "" : "  ·  ") + std::to_string(e.clima.graus) + "° " + txt::ceu(e.clima.ceu, e.clima.dia);
  texto(p, s, 20, 196, 440, tema::nome(), 0x8B9097, LV_TEXT_ALIGN_CENTER);
  if (auto v = txt::visita_perdida(e); !v.empty()) texto(p, v, 20, 236, 440, tema::corpo(), 0xD9DCDF, LV_TEXT_ALIGN_CENTER);
  s.clear();
  if (e.conexao.estado == EstadoConexao::ChaveInvalida) s = "Chave da Tuya recusada";
  else if (e.conexao.estado != EstadoConexao::Pronto && !(e.conexao.estado == EstadoConexao::SemTempoReal && !e.conexao.desatualizado)) s = "Campainha sem aviso";
  else if (e.campainha.configurada && e.campainha.online == false) s = "Campainha sem sinal";
  if (!s.empty()) texto(p, s, 20, 270, 440, tema::corpo(), tema::kProblema, LV_TEXT_ALIGN_CENTER);
}
}  // namespace ui
