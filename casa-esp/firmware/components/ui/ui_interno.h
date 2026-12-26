// Peças comuns às telas. Só para esta pasta.
#pragma once
#include <string>
#include <vector>
#include "acoes.h"
#include "arvore.h"
#include "tema.h"
#include "textos_ptbr.h"
#include "ui.h"

namespace ui {
enum class T {  // telas normais (as outras cobrem tudo: campainha, repouso, portal, chave)
  Inicio, Comodo, Aparelho, Toques, Foto, Ajustes, Casa, Organizar, NovoComodo, Campainha, EscolherCampainha, EstePainel,
  OutrosPaineis, Diagnostico, Clima, Decks, EscolherBloco, ComodoCfg
};
struct Lugar { T tela = T::Inicio; std::string a, b; Origem origem; };  // a, b: ids do que a tela mostra; origem: o cartão tocado
struct Dialogo { std::string texto, sim, nao; Cb ao_sim, ao_nao; bool perigo = false; };

// --- estado da tela (ui.cpp) ---
const casa::EstadoUi& est();
void ir(T, std::string a = "", std::string b = "");
void voltar();
void aba(T);                      // Toques e Ajustes ficam na barra: trocar não empilha
void aba_deck(int pagina);
std::string nome_anterior();      // para onde "voltar" leva
const Lugar& lugar();             // o topo da pilha
bool lugar_visivel();             // falso com campainha, repouso ou configuração por cima
int deck();                       // índice do deck na frente
int pagina_atual();
void por_pagina_atual(int);       // o dedo ou uma aba chegou nesta página
void perguntar(Dialogo);
bool mandar(const casa::Intencao&);  // mostra o erro, se houver
casa::Intencao pedido(casa::Intencao::Tipo);
std::shared_ptr<const casa::Imagem> foto(const std::string& toque);
void avisar(const std::string&);
void refazer();
bool tela_nova();                 // esta é a primeira montagem da tela (para animar a entrada)

// --- peças (pecas.cpp) ---
int largura_de(const std::string&, const lv_font_t*);
lv_obj_t* botao(lv_obj_t* pai, int x, int y, int l, int a, const std::string& id, const std::string& rotulo, Cb, bool principal = false,
                int32_t fundo = tema::kCartaoAlto, uint32_t letra = tema::kTexto, const char* icone = nullptr);
lv_obj_t* botao_icone(lv_obj_t* pai, int x, int y, int l, int a, const std::string& id, const char* icone, Cb, int folga = 0,
                      int32_t fundo = tema::kCartao, uint32_t letra = tema::kTexto);
void topo(lv_obj_t* pai, const std::string& titulo, int livre_direita = 0);  // com o caminho de volta
struct Peca {  // cartão com ícone, nome e estado; claro quando aceso
  const char* icone = nullptr;
  uint32_t tom = tema::kLaranja;
  bool aceso = false, pendente = false, erro = false, ruim = false;
  bool colorida = false;   // a bolha tem cor mesmo apagada: é um botão, não um aparelho
  bool apagada = false;    // ícone mais fraco: sem sinal, nada a fazer
  int livre = 0;           // espaço reservado à direita
  std::string nome, estado, curto, valor;
};
lv_obj_t* peca(lv_obj_t* pai, const std::string& chave, int x, int y, int l, int a, const Peca&);
lv_obj_t* lista(lv_obj_t* pai, int y, int altura = 0);  // 0 = até o fim da tela
lv_obj_t* linha(lv_obj_t* lista, const std::string& id, const std::string& titulo, const std::string& valor, Cb, const char* icone = nullptr, bool perigo = false);
void linha_liga(lv_obj_t* lista, const std::string& id, const std::string& titulo, bool ligado, Cb, const std::string& detalhe = "", const char* icone = nullptr);
void linha_ajuste(lv_obj_t* lista, const std::string& id, const std::string& titulo, const std::string& valor, Cb menos, Cb mais);
void linha_escolha(lv_obj_t* lista, const std::string& id, const std::string& nome, bool esta, Cb, const char* icone = nullptr, const std::string& detalhe = "");
void paragrafo(lv_obj_t* lista, const std::string&, uint32_t = tema::kTextoFraco);
// Tela sem nada para mostrar; com id, oferece um botão.
void vazio(lv_obj_t* pai, int y, int a, const char* icone, const std::string& frase, const char* id = nullptr, const char* rotulo = nullptr, Cb = nullptr);
uint32_t cor_do_icone(const char*);
const char* icone_do_aparelho(const casa::Aparelho&);
uint32_t cor_ceu(casa::TempoCeu, bool dia);
const char* icone_de(const std::string&);
const char* icone_comodo(const std::string& nome);
const char* icone_ceu(casa::TempoCeu, bool dia);
struct Nome { const lv_font_t* fonte; int altura; };
Nome caber_inteiro(const std::string&, int largura, int altura_max);  // a maior letra em que o texto todo aparece
Nome caber(const std::string&, int largura, int altura_max, const lv_font_t* maior = tema::nome());  // letra e altura em que o nome cabe
// Foto inteira, sem cortar nem distorcer, centrada na caixa. Devolve a altura usada.
int desenhar_foto(lv_obj_t* pai, int x, int y, int l, int a, const casa::ToqueUi&);
int altura_estado(const std::string&, int largura, int altura_max);  // uma linha, ou duas se precisar e couber
std::string o_que_couber(const std::string& longo, const std::string& curto, int largura, int altura_max);
void cartao_controle(lv_obj_t* pai, int x, int y, int l, int a, const casa::Aparelho&, const casa::Controle*, const std::string& id);
struct Distribuicao { int x, y, l, a; };
Distribuicao lugar_cartao(int i, int n, int l, int a);  // 1 = tudo; 2 = lado a lado; 3 = um em pé e dois; 4 = grade
std::vector<int> por_pagina(int n);                     // quantos cartões em cada página, até 4, sem sobrar um sozinho
// Páginas lado a lado que seguem o dedo.
lv_obj_t* paginador(lv_obj_t* pai, const char* chave, int y, int a, int n, int atual, std::function<void(int)> mudou);
lv_obj_t* pagina(lv_obj_t* paginador, int i);
int pagina_na_tela(lv_obj_t* paginador);
void levar_pagina(lv_obj_t* paginador, int i, bool deslizando);  // não faz nada se o dedo ou a passagem estiver no comando
void pontos(lv_obj_t* pai, int y, int n, int atual);

// --- luz da lâmpada ---
struct LuzUi {  // o que a tela de uma lâmpada precisa, já no modo em que ela está
  casa::Luz l;
  const casa::Controle* modo = nullptr;  // work_mode, se houver
  std::string em;                        // "white", "colour", outro ou vazio
  bool cor() const { return em == "colour" && l.cor; }
};
LuzUi ler_luz(const casa::Aparelho&);
std::optional<int> intensidade_pct(const casa::Aparelho&);  // no modo cor, a da cor
uint32_t cor_do_tom(int pct);                               // 0 = quente, 100 = frio

// --- telas/ ---
void tela_inicio(lv_obj_t*);
void pagina_deck(lv_obj_t*, const casa::Deck&);
int faixa_aviso(lv_obj_t*, int y);    // devolve a altura usada
void tela_comodo(lv_obj_t*, const std::string& id);
void tela_aparelho(lv_obj_t*, const std::string& id, const std::string& modo);
bool tela_luz(lv_obj_t*, const casa::Aparelho&);  // falso se não for lâmpada com intensidade ou cor
// Nove cores prontas. passo: tamanho do alvo de cada uma.
void bolinhas(lv_obj_t*, int x, int y, int passo, int por_linha, const casa::Aparelho&, const casa::Controle&, casa::Cor agora, bool na_cor);
void tela_campainha(lv_obj_t*, const casa::ToqueUi&);
void tela_toques(lv_obj_t*);
void tela_foto(lv_obj_t*, const std::string& id);
void tela_portal(lv_obj_t*);
void tela_chave(lv_obj_t*);
void tela_repouso(lv_obj_t*);
void tela_ajustes(lv_obj_t*, const Lugar&);
std::string titulo_de(const Lugar&);
void cabecalho(lv_obj_t*, const std::string& titulo);  // título grande, clima e hora
void barra(lv_obj_t*);                 // as abas
void chave_agora_nao();
void mostrar_chave();                 // desfaz o "Agora não"
std::vector<const casa::Aparelho*> do_comodo(const std::string& id);  // "" = sem cômodo
struct Pag { int deck, parte; };
std::vector<Pag> paginas();           // o Início inteiro, da esquerda para a direita
}  // namespace ui
