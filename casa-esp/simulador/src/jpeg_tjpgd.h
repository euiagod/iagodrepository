// Decodificador do simulador e dos testes: o TJpgDec que vem com a LVGL (só baseline).
#pragma once
#include "portas.h"
struct JpegTjpgd : casa::IJpeg {
  bool decodificar(const std::vector<uint8_t>& jpeg, int max_l, int max_a, std::vector<uint16_t>& pixels, int& largura,
                   int& altura) override;
};
