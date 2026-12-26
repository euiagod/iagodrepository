// Um painel inteiro sem hardware: núcleo + portas falsas + relógio de mentira.
// Usado pelos testes no computador e pelo simulador.
#pragma once
#include <map>
#include "jpeg_tjpgd.h"
#include "nucleo.h"
#include "nuvem_falsa.h"

// Marcada para ser reconhecida se vazar em algum lugar (T45). Não é uma chave.
constexpr char kChaveFalsa[] = "sk-AZchavefalsa0MARCADA0nao0vaze";
constexpr char kSenhaFalsa[] = "senha-falsa-MARCADA-do-wifi";

struct OpcoesPainel {
  std::string id = "p1", nome = "Painel da sala", papel = "sozinho";
  bool configurado = true, pede_foto = true;
  uint32_t semente = 1;
};

class PainelFalso : casa::IRelogio, casa::IAleatorio, casa::ISom, casa::ICofre, casa::ILan, casa::IRede {
 public:
  explicit PainelFalso(OpcoesPainel = {});
  void casa_nova(const std::string& nome, JsonVariantConst nomes = {});  // recomeça com outra casa
  void reiniciar();                                                   // como tirar e pôr na tomada
  void passo(casa::Ms quanto);                                        // avança o relógio e roda uma volta
  void avancar(casa::Ms total, casa::Ms de_quanto = 20);
  bool cenario(JsonObjectConst);
  bool cenario(const std::string& json);
  casa::Nucleo& n() { return *n_; }
  const casa::EstadoUi& e() const { return n_->estado(); }

  NuvemFalsa nuvem;
  std::vector<casa::IFonteAparelhos*> fontes;  // outras além da Tuya (só nos testes); vale no próximo reiniciar()
  casa::Ms t = 0;
  int64_t base_epoch = 1798300800000;  // 26/12/2026, 13:20 em Brasília
  bool hora_conhecida = true, wifi = true, ligado = true;
  int brilho = -1, sons = 0, paradas = 0, ultimo_volume = 0;
  bool tocando = false;
  std::map<std::string, std::string> cofre;
  std::function<bool(const std::string& nome)> cofre_recusa;  // true = a gravação falha e fica o valor antigo
  struct Quadro { std::string de, para, texto; };
  std::deque<Quadro> lan_saida;
  std::vector<std::string> lan_historico;  // tudo que passou, para procurar segredos
  static constexpr size_t kLanMax = 64 * 1024;  // o mesmo kMax de firmware/src/porta_lan.cpp
  int lan_grandes = 0;
  bool servindo = false;
  bool portal_aberto = false, senha_wifi_errada = false, chave_portal_ruim = false;
  std::string id() const { return op_.id; }
  // Entrega entre painéis: chama ao_lan no destino certo.
  static void trocar(std::vector<PainelFalso*>);

 private:
  casa::Ms agora() override { return t; }
  int64_t epoch_ms() override { return hora_conhecida ? base_epoch + t : 0; }
  void preencher(uint8_t* b, size_t n) override { while (n--) { x_ ^= x_ << 13; x_ ^= x_ >> 17; x_ ^= x_ << 5; *b++ = (uint8_t)(x_ >> 11); } }
  void campainha(int v) override { ++sons; ultimo_volume = v; tocando = true; }
  void parar() override { ++paradas; tocando = false; }
  std::optional<std::string> ler(const char* k) override { auto i = cofre.find(k); return i == cofre.end() ? std::nullopt : std::optional<std::string>(i->second); }
  bool gravar(const char* k, const std::string& v) override { if (cofre_recusa && cofre_recusa(k)) return false; cofre[k] = v; return true; }
  void apagar_tudo() override { cofre.clear(); }
  void enviar(const std::string& para, const std::string& q) override {
    if (q.size() > kLanMax) { ++lan_grandes; return; }  // a porta de verdade derruba a ligação
    lan_saida.push_back({op_.id, para, q}); lan_historico.push_back(q);
  }
  void servir(bool s, const std::string&) override { servindo = s; }
  void seguir(const std::vector<std::string>&) override {}
  void conectar(const std::string& ssid, const std::string& senha) override;
  void abrir_portal(const std::string&, const std::string&) override { portal_aberto = true; }
  void fechar_portal() override { portal_aberto = false; }
  void semear();
  struct TelaPorta : casa::ITela { PainelFalso* d = nullptr; void brilho(int p) override { d->brilho = p; } } tela_;
  OpcoesPainel op_;
  uint32_t x_;
  JpegTjpgd jpeg_;
  casa::Ms wifi_em_ = -1;
  std::unique_ptr<casa::Nucleo> n_;
};
