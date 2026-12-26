// TUDO que é aparência: cores, fontes, cantos, espaços e movimento.
// Nenhuma tela usa número solto de cor, duração ou raio.
#pragma once
#include "lvgl.h"
LV_FONT_DECLARE(fonte_18);
LV_FONT_DECLARE(fonte_20);
LV_FONT_DECLARE(fonte_24);
LV_FONT_DECLARE(fonte_40);
LV_FONT_DECLARE(numeros_72);
LV_FONT_DECLARE(numeros_112);
LV_FONT_DECLARE(icones_24);
LV_FONT_DECLARE(icones_28);
LV_FONT_DECLARE(icones_44);

namespace ui::tema {
// Tela
constexpr int kL = 480, kA = 320;

// ---- Cores ----
// Grafites escolhidos para cair exatos em RGB565, sem puxar para verde ou rosa.
constexpr uint32_t kPreto = 0x000000, kFundo = 0x080C10, kCartao = 0x181C21, kCartaoAlto = 0x292D31, kBorda = 0x31353A;
constexpr uint32_t kTexto = 0xF2F4F5, kTextoFraco = 0xA5AAB1, kBranco = 0xFFFFFF;
constexpr uint32_t kProblema = 0xFF7363, kFrio = 0x6DB7FF;  // vermelho = problema; azul = frio
constexpr uint32_t kLuzQuente = 0xFFB55A, kLuzNeutra = 0xFFF0DE, kLuzFria = 0xB5D7FF;  // tom do branco da lâmpada

// Cor de destaque: um conjunto só, trocado inteiro em tempo de uso.
struct Conjunto {
  uint32_t cheio;       // cartão aceso, botão principal
  uint32_t sobre;       // texto em cima do cheio
  uint32_t sobre_fraco; // texto de apoio em cima do cheio
  uint32_t realce;      // ícone, borda e texto sobre o escuro
  uint32_t penumbra;    // fundo do ícone de quem está ligado, sem gritar
};
constexpr Conjunto kConjuntos[] = {
    {0xFFB642, 0x181000, 0x523808, 0xFFB642, 0x3A2C10},   // âmbar
    {0x5A4DFF, 0xFFFFFF, 0xE0DDFF, 0xA59EFF, 0x211C4A},   // azul-violeta
};
extern int g_conjunto;  // só ui.cpp muda
inline const Conjunto& d() { return kConjuntos[g_conjunto]; }

// ---- Cantos, bordas e espaços ----
constexpr int kRaio = 20, kRaioMenor = 14;
constexpr int kEspaco = 8, kMargem = 8, kRecuo = 14;
// Medidas (doc 03, 4.1): alvos nunca menores que isto
constexpr int kAlvo = 56, kAlvoPrincipal = 64;
constexpr int kTopoInicio = 54, kTopo = 58, kBarra = 62, kAviso = 48;
constexpr int kCirculo = 24;  // raio do círculo do ícone
constexpr int kAperto = 3;    // quanto o cartão recua sob o dedo

// ---- Letras (Inter) ----
inline const lv_font_t* apoio() { return &fonte_18; }
inline const lv_font_t* corpo() { return &fonte_20; }
inline const lv_font_t* nome() { return &fonte_24; }
inline const lv_font_t* grande() { return &fonte_40; }
inline const lv_font_t* numero() { return &numeros_72; }    // só números
inline const lv_font_t* relogio() { return &numeros_112; }  // só números
inline const lv_font_t* icone_menor() { return &icones_24; }
inline const lv_font_t* icone() { return &icones_28; }
inline const lv_font_t* icone_grande() { return &icones_44; }
inline bool eh_icone(const lv_font_t* f) { return f == icone_menor() || f == icone() || f == icone_grande(); }

// ---- Movimento (doc 04) ----
// Passe sempre por duracao(): respeita os ajustes.
namespace mov {
constexpr int kToque = 90, kSoltar = 160;                 // recuo do cartão e volta
constexpr int kLigar = 260, kDesligar = 200;              // a luz sai do ícone e volta para ele
constexpr int kFalha = 250;                               // aviso curto e volta
constexpr int kPagina = 260;                              // páginas e decks, depois de soltar
constexpr int kAbrir = 220, kFechar = 180;                // a tela nasce do cartão tocado e volta para ele
constexpr int kEntrada = 180, kEntradaPasso = 30;         // conteúdo em sequência: 180 + 4 × 30 = 300
constexpr int kValor = 260;                               // arco indo sozinho até um valor
constexpr int kInterruptor = 160, kDialogo = 180, kFaixa = 200;
constexpr int kCampainha = 380, kPulso = 1600, kFoto = 320;
constexpr int kGiro = 960;                                // uma volta do indicador de espera
constexpr int kDormir = 600, kAcordar = 150;
constexpr int kGuarda = 450;                              // tela ou diálogo recém-aberto não aceita toque: é o segundo de um toque duplo
constexpr int kGuardaCampainha = 700;                     // idem no aviso: a pessoa mirava outra coisa
int32_t suave(const lv_anim_t*);     // chega devagar: o padrão
inline lv_anim_path_cb_t sair() { return lv_anim_path_ease_in; }
inline lv_anim_path_cb_t direto() { return lv_anim_path_linear; }
enum class Tipo { Pequeno, TelaInteira };
int duracao(int ms, Tipo = Tipo::Pequeno);  // 0 com "reduzir animações"; tela inteira também com "transições simples"
void ajustar(bool reduzir, bool simples);   // só ui.cpp chama
bool parado();                              // "reduzir animações" ligado
}  // namespace mov

// ---- Ícones (Tabler) ----
constexpr char kLampada[] = "\uEA51", kTomada[] = "\uEBD9", kAr[] = "\uF3A2", kSino[] = "\uEA35", kSinoToca[] = "\uED07", kSinoMudo[] = "\uECE9",
               kEngrenagem[] = "\uEB20", kVoltar[] = "\uEA60", kSeta[] = "\uEA61", kEnergia[] = "\uEB0D", kHistorico[] = "\uEBEA", kWifi[] = "\uEB52",
               kSemWifi[] = "\uECFA", kAtencao[] = "\uEA06", kCasa[] = "\uEAC1", kGrade[] = "\uF02C", kMais[] = "\uEB0B", kMenos[] = "\uEAF2",
               kCerto[] = "\uEA5E", kXis[] = "\uEB55", kCamera[] = "\uEA54", kSemCamera[] = "\uECEE", kSol[] = "\uEB30", kLua[] = "\uEAF8",
               kNuvem[] = "\uEA76", kChuva[] = "\uEA72", kFloco[] = "\uEC0B", kNevoa[] = "\uECD9", kRaioCeu[] = "\uF84B", kCadeado[] = "\uEAE2",
               kTermometro[] = "\uEB38", kGota[] = "\uEA97", kBateria[] = "\uEA34", kAtualizar[] = "\uEB13", kPainel[] = "\uEA8C",
               kControles[] = "\uEC38", kPaleta[] = "\uEB01", kFerramenta[] = "\uEB40";
constexpr char kSofa[] = "\uEFAF", kTalheres[] = "\uEEFF", kCama[] = "\uEB5C", kMesa[] = "\uEA89", kBanho[] = "\uEF48", kCarro[] = "\uEBBB",
               kPlanta[] = "\uED7E", kPorta[] = "\uEF4C", kLavar[] = "\uF25E", kBrinquedo[] = "\uF28A", kArvore[] = "\uEF01", kCafe[] = "\uEF0E";
}  // namespace ui::tema
