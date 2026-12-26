#include "dedo.h"
#include <cstdlib>
#include <cstring>

namespace ui::dedo {
namespace {
constexpr int kDecide = 8;  // px; antes dos 10 px em que a LVGL começa a rolar
uint32_t g_ate = 0;
bool g_guarda = false, g_engolido = false;
const char* g_livre = nullptr;
}  // namespace

void largar() {
  for (lv_indev_t* i = lv_indev_get_next(nullptr); i; i = lv_indev_get_next(i))
    if (lv_indev_get_state(i) == LV_INDEV_STATE_PRESSED) { lv_indev_reset(i, nullptr); lv_indev_wait_release(i); }
}
bool na_tela() {
  for (lv_indev_t* i = lv_indev_get_next(nullptr); i; i = lv_indev_get_next(i))
    if (lv_indev_get_state(i) == LV_INDEV_STATE_PRESSED) return true;
  return false;
}
void guardar(int ms, const char* livre) {
  largar();
  g_ate = lv_tick_get() + ms;
  g_guarda = true;
  g_livre = livre;
}
bool em_guarda() {
  if (g_guarda && (int32_t)(lv_tick_get() - g_ate) >= 0) g_guarda = false;
  return g_guarda;
}
bool engolir(const char* id) { return g_engolido = em_guarda() && !(g_livre && id && !std::strcmp(id, g_livre)); }
bool engolido() { return g_engolido; }

void Arrasto::comecar() {
  eixo = Eixo::Espera;
  lv_indev_get_point(lv_indev_active(), &onde);
}
bool Arrasto::decidir() {
  if (eixo != Eixo::Espera) return false;
  if (lv_indev_get_scroll_obj(lv_indev_active())) { eixo = Eixo::Nenhum; return false; }
  lv_point_t p;
  lv_indev_get_point(lv_indev_active(), &p);
  int dx = std::abs((int)(p.x - onde.x)), dy = std::abs((int)(p.y - onde.y));
  if (dx < kDecide && dy < kDecide) return false;
  eixo = dx > dy ? Eixo::Valor : Eixo::Nenhum;
  return eixo == Eixo::Valor;
}
}  // namespace ui::dedo
