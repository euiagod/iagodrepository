// Peças comuns às telas. Só para esta pasta.
#pragma once
#include <string>
#include <vector>
#include "tema.h"
#include "textos_ptbr.h"
#include "ui.h"

namespace ui {
enum class T {  // telas normais (as outras cobrem tudo: campainha, repouso, portal, chave)
  Inicio, Comodo, Aparelho, Toques, Foto, Ajustes, Casa, Organizar, NovoComodo, Campainha, EscolherCampainha, EstePainel,
  OutrosPaineis, Diagnostico, Clima, Decks, EscolherBloco, ComodoCfg
};
struct Lugar { T tela = T::Inicio; std::string a, b; };  // a, b: ids do que a tela mostra
using Cb = std::function<void()>;

struct Dialogo { std::string texto, sim, nao; Cb ao_sim, ao_nao; };

// --- estado da tela (ui.cpp) ---
const casa::EstadoUi& est();
void ir(T, std::string a = "", std::string b = "");
void voltar();
void trocar_deck(int);
int deck();
void perguntar(Dialogo);
bool mandar(const casa::Intencao&);  // mostra o erro, se houver
casa::Intencao pedido(casa::Intencao::Tipo);
void definir(const std::string& ap, const std::string& codigo, casa::Valor);
std::shared_ptr<const casa::Imagem> foto(const std::string& toque);
void avisar(const std::string&);
void refazer();

// --- peças (pecas.cpp) ---
lv_color_t cor(uint32_t);
lv_obj_t* caixa(lv_obj_t* pai, int x, int y, int l, int a, uint32_t fundo = tema::kCartao, int raio = tema::kRaio);
// Uma linha, com "…" se não couber. a > 0: quebra linhas dentro da altura.
lv_obj_t* texto(lv_obj_t* pai, const std::string&, int x, int y, int l, const lv_font_t*, uint32_t = tema::kTexto,
                lv_text_align_t = LV_TEXT_ALIGN_LEFT, int a = 0);
lv_obj_t* simbolo(lv_obj_t* pai, const char*, int x, int y, uint32_t, const lv_font_t* = tema::icone());
// Todo alvo de toque passa por aqui: ganha id, resposta ao toque e entra em tela_json().
void alvo(lv_obj_t*, const std::string& id, Cb, bool principal = false);
lv_obj_t* botao(lv_obj_t* pai, int x, int y, int l, int a, const std::string& id, const std::string& rotulo, Cb, bool principal = false,
                uint32_t fundo = tema::kCartaoAlto, uint32_t letra = tema::kTexto);
lv_obj_t* topo(lv_obj_t* pai, const std::string& titulo, int livre_direita = 0);  // com "voltar"
lv_obj_t* lista(lv_obj_t* pai, int y);
lv_obj_t* linha(lv_obj_t* lista, const std::string& id, const std::string& titulo, const std::string& valor, Cb, const char* icone = nullptr);
void linha_liga(lv_obj_t* lista, const std::string& id, const std::string& titulo, bool ligado, Cb);
void linha_ajuste(lv_obj_t* lista, const std::string& id, const std::string& titulo, const std::string& valor, Cb menos, Cb mais);
void paragrafo(lv_obj_t* lista, const std::string&, uint32_t = tema::kTextoFraco);
const char* icone_de(const std::string&);
const char* icone_ceu(casa::TempoCeu, bool dia);
void desenhar_foto(lv_obj_t* pai, int x, int y, const casa::ToqueUi&);  // caixa de 352×264
void limpar_alvos();
std::string alvos_e_textos(lv_obj_t* raiz);
void cartao_controle(lv_obj_t* pai, int x, int y, int l, int a, const casa::Aparelho&, const casa::Controle*, const std::string& id);
void alternar(const casa::Aparelho&, const casa::Controle&);

// --- telas/ ---
void tela_inicio(lv_obj_t*);          // E2 e os decks
void tela_deck(lv_obj_t*, const casa::Deck&, int y, int a);
void barra(lv_obj_t*);
int faixa_aviso(lv_obj_t*, int y);    // devolve a altura usada
void tela_comodo(lv_obj_t*, const std::string& id);
void tela_aparelho(lv_obj_t*, const std::string& id);
void tela_campainha(lv_obj_t*, const casa::ToqueUi&);
void tela_toques(lv_obj_t*);
void tela_foto(lv_obj_t*, const std::string& id);
void tela_portal(lv_obj_t*);
void tela_chave(lv_obj_t*);
void tela_repouso(lv_obj_t*);
void tela_ajustes(lv_obj_t*, const Lugar&);
void chave_agora_nao();
void acordar();
void confirmar_apagar(const std::optional<std::string>& comodo);
std::vector<const casa::Aparelho*> do_comodo(const std::string& id);  // "" = sem cômodo
}  // namespace ui
