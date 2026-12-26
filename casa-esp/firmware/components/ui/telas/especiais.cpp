// E1, E8 e E9: configurar, chave recusada e repouso.
#include "../ui_interno.h"
namespace ui {
using namespace casa;
void tela_portal(lv_obj_t* p) {
  auto& e = est();
  if (!e.portal) {
    simbolo(caixa(p, tema::kL / 2 - 36, 26, 72, 72, tema::kAzul, 18, "casa"), tema::kCasa, 36, 36, tema::kBranco, tema::icone_grande());
    texto(p, "Vamos configurar", 20, 112, 440, tema::grande(), tema::kTexto, LV_TEXT_ALIGN_CENTER);
    texto(p, "O painel cria uma rede Wi-Fi só para isso e a desliga sozinho em 10 minutos.", 50, 154, 380, tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER, 54);
    botao(p, 100, 232, 280, 64, "abrir_portal", "Abrir configuração", [] { mandar(pedido(Intencao::Tipo::AbrirPortal)); }, true, tema::kAcao, tema::kBranco);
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
    v.circulo = pronto ? (int32_t)tema::kVerde : (int32_t)tema::kCartaoAlto;
    lv_obj_t* c = carta(p, "andamento", 180, 56, 120, 120, v);
    simbolo(c, pronto ? tema::kCerto : tema::kWifi, 60, 60, tema::kBranco, tema::icone_grande());
    texto(p, s, 40, 194, 400, tema::corpo(), tema::kTexto, LV_TEXT_ALIGN_CENTER, 62);
    return;
  }
  texto(p, "Vamos configurar", 16, 10, 330, tema::grande());
  char b[24];
  snprintf(b, sizeof b, "%d:%02d", o.expira_s / 60, o.expira_s % 60);
  if (o.expira_s > 0) texto(p, b, 364, 17, 100, tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_RIGHT);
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
  int y = 54, x = 206, l = 262;
  if (!s.empty()) {
    texto(p, s, x + 4, y, l - 8, tema::apoio(), tema::kProblema, LV_TEXT_ALIGN_LEFT, 54);
    y += 60;
  } else { texto(p, "No celular, entre nesta rede:", x + 4, y + 2, l, tema::apoio(), tema::kTextoFraco); y += 26; }
  lv_obj_t* c = caixa(p, x, y, l, 104, tema::kCartao, tema::kRaioMenor, "rede");
  texto(c, "Rede", 14, 9, 80, tema::apoio(), tema::kTextoFraco);
  texto(c, o.rede, 14, 26, l - 28, tema::titulo());
  texto(c, "Senha", 14, 56, 80, tema::apoio(), tema::kTextoFraco);
  texto(c, o.senha, 14, 73, l - 28, tema::titulo(), tema::kLaranja);
  y += 112;
  if (s.empty()) texto(p, "A página abre sozinha. Se não abrir, digite 192.168.4.1", x + 4, y, l - 8, tema::apoio(), tema::kTextoFraco, LV_TEXT_ALIGN_LEFT, 36);
  if (e.aparelhos.empty()) { simbolo(p, tema::kCadeado, 28, 276, tema::kTextoFraco, tema::icone_menor()); texto(p, "A chave fica só neste painel.", 46, 268, 270, tema::apoio(), tema::kTextoFraco); }
  botao(p, 326, 248, 142, tema::kAlvoPrincipal - 4, "fechar_portal", "Cancelar", [] { mandar(pedido(Intencao::Tipo::FecharPortal)); });
}
void tela_chave(lv_obj_t* p) {
  bool regiao = est().conexao.estado == EstadoConexao::RegiaoDesconhecida;
  Visual v;
  v.fundo = tema::kFundo;
  v.ix = v.iy = v.ir = 40;
  v.circulo = tema::kVermelho;
  simbolo(carta(p, "cadeado", 200, 18, 80, 80, v), tema::kCadeado, 40, 40, tema::kBranco, tema::icone_grande());
  texto(p, regiao ? "Não reconheço a região desta chave." : "A chave da Tuya venceu ou foi cancelada.", 20, 114, 440, tema::titulo(), tema::kTexto, LV_TEXT_ALIGN_CENTER, 44);
  texto(p, regiao ? "Nada foi enviado." : "Luzes e campainha não funcionam até você colocar outra.", 30, 148, 420, tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER, 52);
  int y = 236, a = 64;
  botao(p, 12, y, 146, a, "trocar_chave", "Trocar chave", [] { mandar(pedido(Intencao::Tipo::AbrirPortal)); }, true, tema::kAcao, tema::kBranco);
  if (!regiao) botao(p, 167, y, 146, a, "tentar_de_novo", "Tentar de novo", [] { mandar(pedido(Intencao::Tipo::TentarDeNovo)); }, true);
  botao(p, 322, y, 146, a, "agora_nao", "Agora não", chave_agora_nao, true);
  if (tela_nova()) entrar_filhos(p, 0, 14);
}
void tela_repouso(lv_obj_t* p) {
  auto& e = est();
  int f = e.painel_cfg.fuso_min;
  struct Nota { const char* ic; uint32_t c; std::string um, dois; };
  std::vector<Nota> ns;
  const ToqueUi* t = nullptr;
  if (int n = visitas_perdidas(&t)) {
    std::string q = t->quando_ms > 0 ? txt::dia_hora(t->quando_ms, e.hora_ms, f) : txt::ha(t->ha_s);
    if (q.compare(0, 6, "Hoje, ") == 0) q = "às " + q.substr(6);
    ns.push_back({tema::kSino, tema::kLaranja, n == 1 ? "Alguém tocou" : std::to_string(n) + " visitas", n == 1 ? q : "Última " + q});
  }
  std::string s, r;
  if (e.conexao.estado == EstadoConexao::ChaveInvalida) { s = "Chave da Tuya recusada"; r = "Toque para resolver"; }
  else if (e.conexao.estado != EstadoConexao::Pronto && !(e.conexao.estado == EstadoConexao::SemTempoReal && !e.conexao.desatualizado)) { s = "Campainha sem aviso"; r = txt::conexao(e); }
  else if (e.campainha.configurada && e.campainha.online == false) { s = "Campainha sem sinal"; r = "Confira a bateria"; }
  if (!s.empty()) ns.push_back({tema::kAtencao, tema::kVermelho, s, r});
  int y = ns.empty() ? 80 : ns.size() == 1 ? 48 : 20;
  s = txt::data_longa(e.hora_ms, f);
  if (e.clima.valido) s += (s.empty() ? "" : "  ·  ") + std::to_string(e.clima.graus) + "°";
  texto(p, s, 20, y, 440, tema::corpo(), tema::kTextoFraco, LV_TEXT_ALIGN_CENTER);
  texto(p, txt::hora(e.hora_ms, f), 0, y + 27, tema::kL, tema::relogio(), tema::kSimbolo, LV_TEXT_ALIGN_CENTER);
  y += 154;
  for (auto& n : ns) {
    lv_obj_t* o = caixa(p, 90, y, 300, 56, tema::kCartao, tema::kRaio, "nota/" + n.um);
    simbolo(caixa(o, 14, 10, 36, 36, (int32_t)n.c, 18, "bolha"), n.ic, 18, 18, tema::kBranco, tema::icone_menor());
    texto(o, n.um, 62, 9, 226, tema::nome());
    texto(o, n.dois, 62, 30, 226, tema::apoio(), tema::kTextoFraco);
    y += 62;
  }
}
}  // namespace ui
