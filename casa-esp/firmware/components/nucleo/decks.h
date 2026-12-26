// Os decks do painel. O primeiro é a casa por cômodos; os outros são grades de
// blocos. A posição de cada bloco é DADO (cofre, chave "decks"), não código.
#pragma once
#include <ArduinoJson.h>
#include "estado_ui.h"

namespace casa {
constexpr int kDecksMax = 4, kColunasMax = 6, kLinhasMax = 4;
std::vector<Deck> decks_padrao();
bool deck_valido(const Deck&);  // tamanho, limites, sem sobreposição, ids com fonte
void por(JsonObject, const Deck&);
bool ler(JsonObjectConst, Deck&);  // falso se não for válido
// Lista guardada → lista utilizável: sempre com o deck "casa" em primeiro.
std::vector<Deck> ler_decks(JsonArrayConst);
}  // namespace casa
