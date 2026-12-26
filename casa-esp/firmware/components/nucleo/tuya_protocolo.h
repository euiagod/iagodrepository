// Monta pedidos e lê respostas da API da Tuya.
// Única fonte: docs/02-verificacao.md, seção 6. Nada aqui foi inventado; o que
// a seção 6 não especifica é lido com tolerância ou ignorado.
#pragma once
#include <ArduinoJson.h>
#include "fonte.h"

namespace casa::tuya {
struct Regiao { const char* prefixo; const char* rest; const char* ws; };
enum class FormatoChave { Ok, Malformada, RegiaoDesconhecida };
FormatoChave conferir_chave(const std::string& chave, Regiao* regiao = nullptr);
std::string aparar(const std::string& chave);  // tira espaços de uma colagem

// ---- Pedidos ----
bool id_valido(const std::string& id);  // vai no caminho do endereço
std::string url_lista(const std::string& rest);
std::string url_detalhe(const std::string& rest, const std::string& id);
std::string url_modelo(const std::string& rest, const std::string& id);
std::string url_comando(const std::string& rest, const std::string& id);
std::string url_alocar(const std::string& rest, const std::string& id);
std::string url_resolver(const std::string& rest, const std::string& id);
std::string corpo_comando(const std::string& codigo, const Valor&);
std::string corpo_alocar(const std::string& id);

// ---- Respostas ----
enum class Falha { Nenhuma, Rede, Chave, Limite, Servidor, Recusada, Invalida, NaoSaiu };
struct Envelope {
  Falha falha = Falha::Invalida;
  int status = 0, retry_after_s = -1;
  std::string codigo, msg;  // "code" pode vir número ou texto
  int64_t t = 0;
  JsonDocument doc;
  bool ok() const { return falha == Falha::Nenhuma; }
  JsonVariantConst result() const { return doc["result"]; }
};
Envelope ler_envelope(const RespostaHttp&);

using Resumo = ResumoAparelho;
bool ler_lista(const Envelope&, std::vector<Resumo>&);

struct Detalhe {
  bool existe = false;  // result: null = aparelho não existe
  std::optional<bool> online;
  std::vector<std::pair<std::string, Valor>> propriedades;
};
bool ler_detalhe(const Envelope&, Detalhe&);
bool ler_modelo(const Envelope&, std::vector<Controle>&);
// Regra do doc 03 (3.1): switch_led, switch, depois o que contém "switch".
std::string escolher_principal(const std::vector<Controle>&);

struct Alocacao { bool aceita = false; std::string bucket, objeto, cifra; };
bool ler_alocacao(const Envelope&, Alocacao&);
std::string corpo_resolver(const std::string& id, const Alocacao&);
struct Resolucao { bool pendente = false; std::string url; };
bool ler_resolucao(const Envelope&, Resolucao&);

// ---- Avisos em tempo real ----
struct Evento { std::string codigo; Valor valor; int64_t quando_ms = 0; };
struct MensagemWs {
  enum class Tipo { Propriedades, Online, Erro, Desconhecida, Invalida } tipo = Tipo::Invalida;
  std::string aparelho_id, tipo_evento;
  std::vector<Evento> eventos;
  bool online = false;
  int64_t quando_ms = 0;
};
MensagemWs ler_ws(const std::string& texto);
bool fechamento_fatal(int codigo);  // 1002, 1003, 1008, 1011
}  // namespace casa::tuya
