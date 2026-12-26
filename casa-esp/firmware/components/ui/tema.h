// TUDO que é aparência: cores, fontes, cantos, espaços e movimento.
// Nenhuma tela usa número solto de cor, duração ou raio.
#pragma once
#include "lvgl.h"
LV_FONT_DECLARE(fonte_18);
LV_FONT_DECLARE(fonte_20);
LV_FONT_DECLARE(fonte_24);
LV_FONT_DECLARE(fonte_40);
LV_FONT_DECLARE(fonte_72);
LV_FONT_DECLARE(icones_28);
LV_FONT_DECLARE(icones_44);

namespace ui::tema {
// Tela
constexpr int kL = 480, kA = 320;
// Cores
constexpr uint32_t kFundo = 0x0E0F11, kCartao = 0x1B1D20, kCartaoAlto = 0x26292D, kBorda = 0x34383D;
constexpr uint32_t kTexto = 0xF2F3F4, kTextoFraco = 0xA9AEB5;
constexpr uint32_t kLigado = 0xFFB547, kSobreLigado = 0x1A1205;  // destaque: só para o que está ligado
constexpr uint32_t kProblema = 0xFF6B5E, kFrio = 0x6DB7FF;       // vermelho = problema; azul = frio
// Cantos, bordas e espaços
constexpr int kRaio = 14, kRaioMenor = 10, kLinhaBorda = 1;
constexpr int kEspaco = 8, kMargem = 10;
// Medidas (doc 03, 4.1): alvos nunca menores que isto
constexpr int kAlvo = 56, kAlvoPrincipal = 64;
constexpr int kTopoInicio = 40, kTopo = 56, kBarra = 72, kAviso = 48;
// Letras
inline const lv_font_t* apoio() { return &fonte_18; }
inline const lv_font_t* corpo() { return &fonte_20; }
inline const lv_font_t* nome() { return &fonte_24; }
inline const lv_font_t* grande() { return &fonte_40; }
inline const lv_font_t* relogio() { return &fonte_72; }
inline const lv_font_t* icone() { return &icones_28; }
inline const lv_font_t* icone_grande() { return &icones_44; }

// Movimento (doc 04). As telas simples de hoje usam só kToque; o resto está
// pronto para o front-end. Passe sempre por duracao(): respeita os ajustes.
namespace mov {
constexpr int kToque = 100, kLigar = 240, kFalha = 250, kPagina = 260, kComodo = 300, kComodoPasso = 40;
constexpr int kCampainha = 400, kDormir = 600, kAcordar = 150;
inline lv_anim_path_cb_t entrar() { return lv_anim_path_ease_out; }
inline lv_anim_path_cb_t mover() { return lv_anim_path_ease_in_out; }
inline lv_anim_path_cb_t direto() { return lv_anim_path_linear; }
enum class Tipo { Pequeno, TelaInteira };
int duracao(int ms, Tipo = Tipo::Pequeno);  // 0 com "reduzir animações"; tela inteira também com "transições simples"
void ajustar(bool reduzir, bool simples);   // só ui.cpp chama
}  // namespace mov

// Ícones (Font Awesome 5)
constexpr char kTermometro[] = "\xEF\x8B\x89";
constexpr char kLampada[] = "\xEF\x83\xAB", kTomada[] = "\xEF\x87\xA6", kFloco[] = "\xEF\x8B\x9C", kSino[] = "\xEF\x83\xB3",
               kEngrenagem[] = "\xEF\x80\x93", kVoltar[] = "\xEF\x81\x93", kEnergia[] = "\xEF\x80\x91", kHistorico[] = "\xEF\x87\x9A",
               kWifi[] = "\xEF\x87\xAB", kAtencao[] = "\xEF\x81\xB1", kCasa[] = "\xEF\x80\x95", kGrade[] = "\xEF\x80\x8A",
               kMais[] = "\xEF\x81\xA7", kMenos[] = "\xEF\x81\xA8", kCerto[] = "\xEF\x80\x8C", kXis[] = "\xEF\x80\x8D",
               kCamera[] = "\xEF\x80\xB0", kSol[] = "\xEF\x86\x85", kLua[] = "\xEF\x86\x86", kNuvem[] = "\xEF\x83\x82",
               kNuvemSol[] = "\xEF\x9B\x84", kChuva[] = "\xEF\x9C\xBD", kNevoa[] = "\xEF\x9D\x9F", kRaioCeu[] = "\xEF\x83\xA7",
               kCadeado[] = "\xEF\x80\xA3", kSeta[] = "\xEF\x81\x94", kPonto[] = "\xEF\x84\x91";
}  // namespace ui::tema
