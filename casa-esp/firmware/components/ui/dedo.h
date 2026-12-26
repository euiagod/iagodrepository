// Regras do dedo, sem desenho nenhum: quando um toque não vale e de quem é um arrasto.
#pragma once
#include <cstdint>
#include "lvgl.h"

namespace ui::dedo {
// Conteúdo que acabou de aparecer não aceita toques por `ms` nem o toque que já estava
// em curso. `livre`: id de um alvo que continua valendo (ou nullptr).
void guardar(int ms, const char* livre = nullptr);
bool em_guarda();
// Chame em PRESSED com o id do alvo; o resultado vale até o dedo soltar.
bool engolir(const char* id);
bool engolido();
void largar();  // esquece o dedo que está na tela até ele soltar
bool na_tela();

// Um toque numa régua deitada dentro de uma lista: só depois de andar se sabe se é
// para o lado (muda o valor) ou para cima e para baixo (rola, e nada muda).
enum class Eixo : uint8_t { Nenhum, Espera, Valor };
struct Arrasto {
  Eixo eixo = Eixo::Nenhum;
  lv_point_t onde = {0, 0};
  void comecar();
  bool decidir();  // chame em PRESSING; verdadeiro na vez em que vira Valor
};
}  // namespace ui::dedo
