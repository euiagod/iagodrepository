// Única conversão entre as structs do contrato e JSON (doc 03, seção 5).
#pragma once
#include <ArduinoJson.h>
#include "estado_ui.h"

namespace casa {
const char* nome(EstadoConexao);
const char* nome(FaseComando);
const char* nome(TipoControle);
const char* nome(EstadoFoto);
const char* nome(MotivoSemFoto);  // Nenhum → nullptr
const char* nome(Papel);
const char* nome(Comparacao);
const char* nome(PassoPortal);
const char* nome(FaseAprendizado);
const char* nome(TempoCeu);
const char* nome(BuscaCidade);
const char* nome(Ciclo);
const char* nome(TipoDeck);
const char* nome(TipoBloco);
const char* nome(TipoAviso);
const char* nome(Erro);  // Nenhum → nullptr
const char* nome(Intencao::Tipo);

std::string estado_para_json(const EstadoUi&);

// Pedaços usados também entre painéis
void por(JsonObject, const Aparelho&);
bool ler(JsonObjectConst, Aparelho&);
void por(JsonObject, const ComodoUi&);
void ler(JsonObjectConst, ComodoUi&);
void por(JsonObject, const CampainhaUi&, bool com_toque);
void ler(JsonObjectConst, CampainhaUi&);  // sem o toque
void por(JsonObject, const ClimaUi&);
void ler(JsonObjectConst, ClimaUi&);
void por(JsonObject, const ConexaoUi&);
void ler(JsonObjectConst, ConexaoUi&);
void por(JsonObject, const Aviso&);
bool ler(JsonObjectConst, Aviso&);
void por_valor(JsonVariant, const std::optional<Valor>&);
std::optional<Valor> ler_valor(JsonVariantConst);

Erro ler_intencao(JsonObjectConst, Intencao&);
Erro ler_intencao(const std::string& json, Intencao&);
std::string intencao_para_json(const Intencao&);
std::string resposta_json(Erro);  // {"ok":true} ou {"ok":false,"erro":"…"}
}  // namespace casa
