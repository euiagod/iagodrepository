#include "medidor.h"
#include <algorithm>
#include <cstdio>

namespace medidor {
namespace {
uint64_t (*g_us)() = nullptr;
Janela j;
uint64_t ini = 0, ultimo = 0;
uint32_t area_quadro = 0;
uint64_t us() { return g_us ? g_us() : 0; }
}  // namespace
void relogio(uint64_t (*f)()) { g_us = f; }
void inicio_desenho() { ini = us(); area_quadro = 0; }
void area(int l, int a) { area_quadro += (uint32_t)(l * a); }
void fim_desenho() {
  uint64_t t = us();
  uint32_t d = (uint32_t)(t - ini);
  ++j.quadros;
  j.desenho_us += d;
  j.desenho_max_us = std::max(j.desenho_max_us, d);
  j.area_px += area_quadro;
  j.area_max_px = std::max(j.area_max_px, area_quadro);
  if (ultimo && t - ultimo < 200000) j.intervalo_max_us = std::max(j.intervalo_max_us, (uint32_t)(t - ultimo));
  ultimo = t;
}
void enviado(uint32_t d, uint32_t b) { j.envio_us += d; j.envio_max_us = std::max(j.envio_max_us, d); j.bytes += b; }
const Janela& ver() { return j; }
void zerar() { j = {}; }
std::string json() {
  char b[320];
  snprintf(b, sizeof b, "{\"quadros\":%lu,\"desenho_us\":%lu,\"desenho_max_us\":%lu,\"envio_us\":%lu,\"envio_max_us\":%lu,\"intervalo_max_us\":%lu,\"area_px\":%llu,\"area_max_px\":%lu,\"bytes\":%llu}",
           (unsigned long)j.quadros, (unsigned long)j.desenho_us, (unsigned long)j.desenho_max_us, (unsigned long)j.envio_us, (unsigned long)j.envio_max_us,
           (unsigned long)j.intervalo_max_us, (unsigned long long)j.area_px, (unsigned long)j.area_max_px, (unsigned long long)j.bytes);
  return b;
}
std::string linha() {
  if (!j.quadros) return "quadros 0";
  char b[220];
  snprintf(b, sizeof b, "quadros %lu, desenho %lu us (pior %lu), envio %lu us (pior %lu), pior intervalo %lu us, area %lu px/quadro (pior %lu)",
           (unsigned long)j.quadros, (unsigned long)(j.desenho_us / j.quadros), (unsigned long)j.desenho_max_us, (unsigned long)(j.envio_us / j.quadros),
           (unsigned long)j.envio_max_us, (unsigned long)j.intervalo_max_us, (unsigned long)(j.area_px / j.quadros), (unsigned long)j.area_max_px);
  return b;
}
}  // namespace medidor
