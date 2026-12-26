// Registro (log) único do núcleo. Tudo passa pelo redator antes de sair.
#pragma once
#include <functional>
#include <string>
namespace casa {
// Apaga segredos: chaves sk-…, Authorization, senhas, encryption_key e o que
// vem depois de "?" em endereços.
std::string redigir(const std::string& texto);
// "0620068884f3eb414579" → "0620…4579"
std::string id_curto(const std::string& id);

using SaidaRegistro = std::function<void(const std::string&)>;
void definir_registro(SaidaRegistro saida);
void registrar(const char* formato, ...) __attribute__((format(printf, 1, 2)));
}  // namespace casa
