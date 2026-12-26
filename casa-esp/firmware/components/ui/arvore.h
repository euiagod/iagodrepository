// A tela é descrita de novo a cada mudança de estado, mas os objetos NÃO são
// recriados: cada chamada aqui encontra o objeto da vez anterior e muda só o que
// ficou diferente. Por isso uma mudança de estado não mata animação nem arrasto.
//
//   comecar(raiz); caixa(raiz, …); texto(raiz, …); …; terminar(raiz);
//
// Os filhos são reconhecidos pela ordem ou, quando têm chave, pela chave. O que
// não foi chamado de novo até terminar() é apagado.
#pragma once
#include <functional>
#include <optional>
#include <string>
#include "lvgl.h"
#include "tema.h"

namespace ui {
using Cb = std::function<void()>;

// Cadeias e nós vão pela memória da LVGL, que na placa fica na PSRAM.
template <class X>
struct AlocLv {
  using value_type = X;
  AlocLv() = default;
  template <class Y> AlocLv(const AlocLv<Y>&) {}
  X* allocate(size_t n) { return (X*)lv_malloc(n * sizeof(X)); }
  void deallocate(X* p, size_t) { lv_free(p); }
  template <class Y> bool operator==(const AlocLv<Y>&) const { return true; }
  template <class Y> bool operator!=(const AlocLv<Y>&) const { return false; }
};
using Str = std::basic_string<char, std::char_traits<char>, AlocLv<char>>;

struct Visual {  // como um cartão deve estar; a passagem de um estado ao outro é animada aqui
  int32_t fundo = tema::kCartao;  // −1 = sem fundo até ser apertado
  int32_t fundo2 = -1;            // embaixo (ou à direita), quando a peça é em degradê
  bool lado = false;              // degradê da esquerda para a direita
  int raio = tema::kRaio;
  int folga = 0;                  // o desenho é menor que o alvo de toque, por este tanto de cada lado
  int ix = 0, iy = 0, ir = 0;     // círculo do ícone; ir = 0: sem círculo, mas a luz ainda nasce em ix, iy
  int32_t circulo = tema::kBolha;
  int32_t tom = tema::kLaranja;   // cor da bolha quando aceso
  bool aceso = false, pendente = false, erro = false;
  bool pilula = false;            // interruptor de duas posições
  bool item = false;              // linha de lista: junta com a vizinha, com uma divisa a partir de divisa
  int divisa = 16;
};
struct Regua {  // controle contínuo
  enum Desenho : uint8_t { Deitada, EmPe };
  Desenho desenho = EmPe;
  int minimo = 0, maximo = 100;
  std::optional<int> valor;       // vazio = não se sabe
  uint32_t cor = 0, cor2 = 0;     // EmPe: de baixo para cima
  bool apagado = false, pendente = false;
  std::function<void(int)> ao_mover;      // a cada passo do dedo: só tela
  std::function<bool(int)> ao_soltar;     // uma vez; falso = recusado, o valor volta
};

void comecar(lv_obj_t* raiz);
void terminar(lv_obj_t* raiz);
lv_obj_t* raiz_nova(lv_obj_t* pai, int x, int y, int l, int a, int32_t fundo);  // objeto fora da descrição, com nó

lv_color_t cor(uint32_t);
uint32_t misturar(uint32_t a, uint32_t b, int k);  // k: 0 = a, 256 = b
uint32_t arredondar(uint32_t);                     // para o RGB565; cortando, os cinzas escuros ficam esverdeados

lv_obj_t* caixa(lv_obj_t* pai, int x, int y, int l, int a, int32_t fundo = tema::kCartao, int raio = tema::kRaio, const std::string& chave = "");
lv_obj_t* carta(lv_obj_t* pai, const std::string& chave, int x, int y, int l, int a, const Visual&);
// Uma linha, com "…" se não couber. a > 0: quebra linhas dentro da altura.
// c_luz: cor quando a luz do cartão alcança o texto.
lv_obj_t* texto(lv_obj_t* pai, const std::string&, int x, int y, int l, const lv_font_t*, uint32_t = tema::kTexto,
                lv_text_align_t = LV_TEXT_ALIGN_LEFT, int a = 0, int32_t c_luz = -1);
lv_obj_t* simbolo(lv_obj_t* pai, const char*, int cx, int cy, uint32_t, const lv_font_t* = tema::icone(), int32_t c_luz = -1);  // centrado em cx, cy
void mudar_texto(lv_obj_t* rotulo, const std::string&);
lv_obj_t* regua(lv_obj_t* pai, const std::string& chave, int x, int y, int l, int a, const Regua&);
bool arrastando(lv_obj_t* regua);
// Todo alvo de toque passa por aqui: ganha id, resposta ao toque e entra em tela_json().
void alvo(lv_obj_t*, const std::string& id, Cb, bool principal = false);
lv_obj_t* objeto(lv_obj_t* pai, const std::string& chave, int x, int y, bool& novo, const std::function<lv_obj_t*(lv_obj_t*)>& criar);  // foto, QR
int& fluxo(lv_obj_t* lista);  // próxima linha livre de uma lista
void agrupar(lv_obj_t* lista);  // as linhas vizinhas viram um grupo só, de cantos redondos
void proibir(lv_obj_t* raiz);  // ninguém aqui dentro atende mais ao dedo
struct Origem { lv_area_t area = {0, 0, -1, -1}; uint32_t tom = tema::kCartao; };
Origem origem_tocada();        // onde estava e de que cor era o último cartão acionado

// --- movimento ---
using Exec = void (*)(void*, int32_t);
// Troca a animação igual que estiver correndo. Com duração zero, vai direto ao fim.
void animar(lv_obj_t*, Exec, int de, int ate, int ms, lv_anim_path_cb_t = tema::mov::suave, int atraso = 0, lv_anim_completed_cb_t fim = nullptr, bool transicao = true);
int transicoes();                       // quantas estão correndo (sem contar espera e campainha)
void enevoar(lv_obj_t*, int k);         // 0 = da cor do fundo, 256 = normal; recolore, sem transparência
void nevoa_para(uint32_t cor);          // a cor em que tudo se dissolve
void deslocar(lv_obj_t*, int dx, int dy);
void entrar_filhos(lv_obj_t*, int dx, int dy);  // cada um chega ao seu lugar logo depois do outro
void acender_do_zero(lv_obj_t* regua);  // a régua vai de zero até o valor

std::string alvos_e_textos(lv_obj_t* raiz);
}  // namespace ui
