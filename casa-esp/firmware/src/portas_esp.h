// As portas do núcleo no ESP32-S3. Tudo que chega de outra tarefa volta por na_app().
#pragma once
#include <functional>
#include <string>
#include "lvgl.h"
#include "nucleo.h"

// Executa f na tarefa "app", a única que toca no núcleo e na LVGL.
void na_app(std::function<void()> f);
casa::Nucleo& nucleo();

struct RelogioEsp : casa::IRelogio {
  casa::Ms agora() override;
  int64_t epoch_ms() override;
  static void iniciar_sntp();
};
struct AleatorioEsp : casa::IAleatorio { void preencher(uint8_t*, size_t) override; };
struct TelaEsp : casa::ITela {
  bool iniciar();
  void brilho(int pct) override;
};
struct SomEsp : casa::ISom {
  void iniciar();
  void campainha(int volume) override;
  void parar() override;
};
struct JpegEsp : casa::IJpeg {
  bool decodificar(const std::vector<uint8_t>&, int, int, std::vector<uint16_t>&, int&, int&) override;
};
struct CofreNvs : casa::ICofre {
  void iniciar();
  std::optional<std::string> ler(const char*) override;
  bool gravar(const char*, const std::string&) override;
  void apagar_tudo() override;
};
struct HttpEsp : casa::IHttp {
  void iniciar(casa::ICofre*);
  void enviar(casa::PedidoHttp) override;
  void cancelar(casa::IdPedido) override;
};
struct WsEsp : casa::IWs {
  void iniciar(casa::ICofre*);
  void abrir(const std::string& url) override;
  void fechar() override;
};
struct LanEsp : casa::ILan {
  void iniciar();
  void enviar(const std::string&, const std::string&) override;
  void servir(bool, const std::string&) override;
  void seguir(const std::vector<std::string>&) override;
};
struct RedeEsp : casa::IRede {
  void iniciar();
  void conectar(const std::string&, const std::string&) override;
  void abrir_portal(const std::string&, const std::string&) override;
  void fechar_portal() override;
};

// tela_axs15231b.cpp / toque.cpp
lv_display_t* criar_tela_lvgl();
bool iniciar_toque(lv_display_t*);
