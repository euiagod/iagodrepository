// Mede quadros para provar (ou não) que um movimento cabe na placa.
#pragma once
#include <cstdint>
#include <string>

namespace medidor {
struct Janela {  // desde o último zerar()
  uint32_t quadros = 0;
  uint32_t desenho_us = 0, desenho_max_us = 0;    // soma e pior caso
  uint32_t envio_us = 0, envio_max_us = 0;        // no simulador, a cópia para a página
  uint32_t intervalo_max_us = 0;                  // maior distância entre quadros seguidos (< 200 ms)
  uint64_t area_px = 0;                           // redesenhado de fato
  uint32_t area_max_px = 0;
  uint64_t bytes = 0;                             // mandados para a tela
};
void relogio(uint64_t (*us)());  // microssegundos de verdade, não os simulados
void inicio_desenho();
void area(int largura, int altura);
void fim_desenho();              // antes de enviar
void enviado(uint32_t us, uint32_t bytes);
const Janela& ver();
void zerar();
std::string json();
std::string linha();             // para o registro
}  // namespace medidor
