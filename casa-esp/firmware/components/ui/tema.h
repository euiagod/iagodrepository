// TUDO que é aparência: cores, fontes, cantos, espaços e movimento.
// Nenhuma tela usa número solto de cor, duração ou raio.
#pragma once
#include "lvgl.h"
LV_FONT_DECLARE(fonte_14);
LV_FONT_DECLARE(fonte_18);
LV_FONT_DECLARE(forte_16);
LV_FONT_DECLARE(forte_18);
LV_FONT_DECLARE(forte_28);
LV_FONT_DECLARE(numeros_56);
LV_FONT_DECLARE(numeros_128);
LV_FONT_DECLARE(icones_22);
LV_FONT_DECLARE(icones_28);
LV_FONT_DECLARE(icones_44);

namespace ui::tema {
// Tela
constexpr int kL = 480, kA = 320;

// ---- Cores ----
// Fundo preto, peças em grafite, sem contorno. O que está ligado vira uma peça clara.
// Em RGB565 o verde tem um bit a mais: cinza com G arredondado para cima fica
// esverdeado na placa. Estes valores continuam neutros depois da conversão.
constexpr uint32_t kPreto = 0x000000, kFundo = kPreto, kCartao = 0x1C1A1C, kCartaoAlto = 0x2C2A2C, kBolha = 0x3A3A3C, kDivisa = 0x38383A;
constexpr uint32_t kBranco = 0xFFFFFF, kTexto = kBranco, kTextoFraco = 0x98989F, kSimbolo = 0xD1D1D6, kInativo = 0x636366;
constexpr uint32_t kAzul = 0x0A84FF, kVerde = 0x30D158, kLaranja = 0xFF9F0A, kAmarelo = 0xFFD60A, kVermelho = 0xFF453A, kRoxo = 0xBF5AF2, kAnil = 0x5E5CE6, kCiano = 0x64D2FF, kCinza = 0x8E8E93;
constexpr uint32_t kPerigo = 0xD70015;  // botão que apaga alguma coisa: branco por cima se lê
constexpr uint32_t kAcao = kAzul, kProblema = 0xFF6961;  // problema: vermelho claro, legível em letra pequena
constexpr uint32_t kCeuAlto = 0x2F6FD0, kCeuBaixo = 0x1C3F7A, kCeuFraco = 0xB9CDEE;

// O que está ligado, de dia e de noite (20h às 6h, em Ajustes).
struct Aceso {
  uint32_t peca, sobre, sobre_fraco;
  int selo;  // quanto resta da cor da bolha: 0..256
};
constexpr Aceso kAcesos[] = {{0xF4F4F4, 0x000000, 0x6C6C70, 256}, {0x98989D, 0x000000, 0x2C2C2E, 176}};
extern int g_noite;  // só ui.cpp muda
inline const Aceso& d() { return kAcesos[g_noite]; }

// ---- Cantos e espaços ----
constexpr int kRaio = 20, kRaioMenor = 14;
constexpr int kEspaco = 10, kMargem = 12, kRecuo = 14;
// Alvos de toque: nunca menores que 48. Os que ficam abaixo de 56 estão no doc 06.
constexpr int kAlvo = 56, kAlvoPrincipal = 64, kAlvoMenor = 48;
constexpr int kTopo = 54;                      // onde o conteúdo começa, abaixo do título
constexpr int kBarra = 52, kYBarra = kA - 8 - kBarra;  // abas e cenas
constexpr int kFimMiolo = kYBarra - kEspaco;   // onde o conteúdo termina quando há barra
constexpr int kCirculo = 20;  // raio da bolha do ícone
constexpr int kAperto = 3;    // quanto o cartão recua sob o dedo

// ---- Letras (Inter) ----
inline const lv_font_t* apoio() { return &fonte_14; }     // segunda linha, legendas
inline const lv_font_t* corpo() { return &fonte_18; }     // frases, voltar, hora
inline const lv_font_t* nome() { return &forte_16; }      // nome de tudo que se toca
inline const lv_font_t* titulo() { return &forte_18; }    // título das telas de dentro
inline const lv_font_t* grande() { return &forte_28; }    // título das telas principais
inline const lv_font_t* numero() { return &numeros_56; }  // só números
inline const lv_font_t* relogio() { return &numeros_128; }
inline const lv_font_t* icone_menor() { return &icones_22; }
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

// ---- Ícones (Material Design Icons) ----
constexpr char kLampada[] = "\U000F0335", kTomada[] = "\U000F06A5", kAr[] = "\U000F001B", kSino[] = "\U000F009A",
               kSinoToca[] = "\U000F009E", kSinoMudo[] = "\U000F0581", kEngrenagem[] = "\U000F0493", kVoltar[] = "\U000F0141",
               kSeta[] = "\U000F0142", kEnergia[] = "\U000F0425", kHistorico[] = "\U000F02DA", kWifi[] = "\U000F05A9",
               kSemWifi[] = "\U000F05AA", kAtencao[] = "\U000F0026", kCasa[] = "\U000F02DC", kGrade[] = "\U000F0570",
               kMais[] = "\U000F0415", kMenos[] = "\U000F0374", kCerto[] = "\U000F012C", kXis[] = "\U000F0156",
               kCamera[] = "\U000F0100", kSemCamera[] = "\U000F05DF", kSol[] = "\U000F0599", kSolNuvem[] = "\U000F0595",
               kLua[] = "\U000F0594", kLuaNuvem[] = "\U000F0F31", kNuvem[] = "\U000F0590", kChuva[] = "\U000F0596",
               kFloco[] = "\U000F0598", kNevoa[] = "\U000F0591", kRaioCeu[] = "\U000F0593", kCadeado[] = "\U000F033E",
               kTermometro[] = "\U000F050F", kGota[] = "\U000F058C", kBateria[] = "\U000F0079", kAtualizar[] = "\U000F0450",
               kPainel[] = "\U000F04F6", kControles[] = "\U000F062E", kFerramenta[] = "\U000F05B7", kFilme[] = "\U000F0230",
               kTv[] = "\U000F0502", kFita[] = "\U000F1051", kLuzes[] = "\U000F00DE", kOlho[] = "\U000F0209",
               kSofa[] = "\U000F04B9", kTalheres[] = "\U000F0A70", kCama[] = "\U000F02E3", kMesa[] = "\U000F0379",
               kBanho[] = "\U000F09A0", kCarro[] = "\U000F010B", kPlanta[] = "\U000F024A", kPorta[] = "\U000F081A",
               kLavar[] = "\U000F072A", kBrinquedo[] = "\U000F18FB", kArvore[] = "\U000F0531", kCafe[] = "\U000F0176";
}  // namespace ui::tema
