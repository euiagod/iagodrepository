// Conversa cifrada entre painéis (doc 03, 6.7). AES-256-GCM + HKDF-SHA256,
// pela mbedTLS (a do ESP-IDF no painel; a mesma versão nos testes e no simulador).
#pragma once
#include <array>
#include <string>
#include "portas.h"

namespace casa::lan {
using Chave = std::array<uint8_t, 32>;

struct Ola {  // única mensagem aberta: apresenta e sorteia
  bool resposta = false, pareando = false;
  std::string de, sorteio;  // sorteio: 16 bytes em base64
};
std::string escrever(const Ola&);
bool ler(const std::string& quadro, Ola&);

class Sessao {
 public:
  Sessao() = default;
  // ikm: chave do par (32 bytes) ou o código de pareamento.
  bool abrir(const std::string& ikm, const std::string& id_cliente, const std::string& id_servidor,
             const std::string& sorteio_cliente, const std::string& sorteio_servidor, bool sou_cliente);
  bool aberta() const { return aberta_; }
  void fechar();
  std::string cifrar(const std::string& texto);
  // Falso se alterada, repetida, velha ou de outra sessão.
  bool decifrar(const std::string& quadro, std::string& texto);

 private:
  bool aberta_ = false;
  Chave envio_{}, recebe_{};
  std::string aad_envio_, aad_recebe_;
  uint64_t seq_envio_ = 0, seq_recebe_ = 0;
};
// Chave de 32 bytes derivada de outra, para um uso com nome próprio.
std::string derivar(const std::string& ikm, const std::string& uso);
bool eh_cifrado(const std::string& quadro);
}  // namespace casa::lan
