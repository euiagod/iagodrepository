// O que o núcleo pede ao mundo. Implementado em firmware/src (ESP32) e em simulador/src.
#pragma once
#include <cstddef>
#include "modelo.h"

namespace casa {
using IdPedido = uint32_t;
enum class Prioridade { Comando, Foto, Confirmacao, Sincronia };

struct PedidoHttp {
  IdPedido id = 0;
  bool post = false;
  std::string url, corpo;
  bool com_chave = true;  // false ao baixar a foto: a chave NUNCA vai a outro domínio
  uint32_t limite_ms = 8000, max_bytes = 262144;
  Prioridade prioridade = Prioridade::Sincronia;
};
struct RespostaHttp {
  IdPedido id = 0;
  int status = 0;  // 0 = não houve resposta; negativos: ver orcamento.h
  int retry_after_s = -1;
  std::vector<uint8_t> corpo;
};
enum class SituacaoWs { Abriu, Fechou };

struct IHttp {
  virtual ~IHttp() = default;
  virtual void enviar(PedidoHttp) = 0;
  virtual void cancelar(IdPedido) = 0;
};
struct IWs {
  virtual ~IWs() = default;
  virtual void abrir(const std::string& url) = 0;
  virtual void fechar() = 0;
};
struct IRelogio {
  virtual ~IRelogio() = default;
  virtual Ms agora() = 0;
  virtual int64_t epoch_ms() = 0;  // 0 = sem hora
};
struct IAleatorio {
  virtual ~IAleatorio() = default;
  virtual void preencher(uint8_t*, size_t) = 0;
};
struct ISom {
  virtual ~ISom() = default;
  virtual void campainha(int volume) = 0;  // toca UMA vez; o núcleo repete
  virtual void parar() = 0;
};
struct ITela {
  virtual ~ITela() = default;
  virtual void brilho(int pct) = 0;
};
struct IJpeg {
  virtual ~IJpeg() = default;
  // Falso se não for baseline ou se passar dos limites. Saída RGB565.
  virtual bool decodificar(const std::vector<uint8_t>& jpeg, int max_l, int max_a,
                           std::vector<uint16_t>& pixels, int& largura, int& altura) = 0;
};
struct ICofre {
  virtual ~ICofre() = default;
  virtual std::optional<std::string> ler(const char* nome) = 0;  // nome: até 15 letras
  virtual bool gravar(const char* nome, const std::string& valor) = 0;
  virtual void apagar_tudo() = 0;
};
struct ILan {
  virtual ~ILan() = default;
  // painel: id do painel, "*" (todos os principais por perto) ou o endereço
  // recebido em Nucleo::ao_lan (para responder a quem falou).
  virtual void enviar(const std::string& painel, const std::string& quadro) = 0;
  // Liga/desliga o lado servidor (principal ou reserva em exercício).
  virtual void servir(bool ligado, const std::string& meu_id) = 0;
  // Secundário: painéis a que deve ficar conectado. Vazio = nenhum.
  virtual void seguir(const std::vector<std::string>& ids) = 0;
};
struct IRede {  // Wi-Fi e portal de configuração
  virtual ~IRede() = default;
  virtual void conectar(const std::string& ssid, const std::string& senha) = 0;
  virtual void abrir_portal(const std::string& rede, const std::string& senha) = 0;
  virtual void fechar_portal() = 0;
};

struct Portas {
  IHttp& http;
  IWs& ws;
  IRelogio& relogio;
  IAleatorio& aleatorio;
  ISom& som;
  ITela& tela;
  IJpeg& jpeg;
  ICofre& cofre;
  ILan& lan;
  IRede& rede;
};
}  // namespace casa
