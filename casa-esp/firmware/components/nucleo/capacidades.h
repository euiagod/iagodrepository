// O que cada aparelho sabe fazer e medir, só pelo que ele mesmo declarou no
// "model". Nada aqui depende de marca ou modelo.
#pragma once
#include "modelo.h"

namespace casa {
// --- Leituras (só leitura: temperatura, umidade, bateria) ---
enum class TipoLeitura { Temperatura, Umidade, Bateria };
struct Leitura {
  TipoLeitura tipo = TipoLeitura::Temperatura;
  std::string codigo;
  std::string texto;          // já com a escala do aparelho e a unidade: "21,5 °C"
  int64_t atualizado_ms = 0;  // quando o sensor informou; 0 = não se sabe
  bool velha = false;         // sem sinal, desatualizado ou calado há muito tempo
};
// Só o que tem valor conhecido. Vazio = não mostrar nada.
std::vector<Leitura> leituras(const Aparelho&);
bool eh_sensor(const Aparelho&);  // declara alguma leitura, com ou sem valor
const Leitura* achar_leitura(const std::vector<Leitura>&, TipoLeitura);
std::string com_escala(int64_t valor, int escala);  // 215, 1 → "21,5"
std::string valor_com_unidade(const Controle&, int64_t);

// --- Luz ---
struct Cor { int h = 0, s = 0, v = 0; };  // 0–360, 0–100, 0–100
struct Luz {
  const Controle *liga = nullptr, *brilho = nullptr, *branco = nullptr, *cor = nullptr;  // nulo = o aparelho não declarou
};
Luz luz(const Aparelho&);
// A cor é um texto cujo formato a documentação que temos não descreve. Só
// trabalhamos com o formato em que o próprio aparelho já respondeu; se não o
// reconhecemos, vazio (e a tela não oferece cor).
std::optional<Cor> ler_cor(const Controle&, const Valor&);
std::optional<Cor> cor_atual(const Controle&);
std::optional<std::string> escrever_cor(const Controle&, Cor);
std::optional<Cor> cor_pedida(const Valor&);  // "h,s,v" da intenção
bool mesmo_valor(const Controle*, const Valor&, const Valor&);
}  // namespace casa
