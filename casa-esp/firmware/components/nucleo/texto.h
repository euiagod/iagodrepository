#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "portas.h"
namespace casa {
// Deixa só o que as fontes sabem desenhar; junta acentos soltos (a + ◌̃ → ã);
// tira emoji; corta em max_letras.
std::string limpar_nome(const std::string& utf8, size_t max_letras = 60);
std::string base64(const uint8_t* d, size_t n);
bool de_base64(const std::string& t, std::vector<uint8_t>& saida);
std::string hex_aleatorio(IAleatorio&, size_t bytes);
// "22:00" → 1320; -1 se inválido
int minutos_do_dia(const std::string& hhmm);
// Código de pareamento: 16 letras/números = 80 bits
std::string novo_codigo(IAleatorio&);
std::string normalizar_codigo(const std::string&);  // "" se inválido
uint32_t fnv1a(const std::string&);
}  // namespace casa
