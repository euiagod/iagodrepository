// O que cada gesto faz, sem desenho nenhum: a aparência pode ser trocada sem mexer aqui.
#pragma once
#include <optional>
#include <string>
#include "arvore.h"
#include "estado_ui.h"

namespace ui {
// Muda um controle. Se for de uma lâmpada apagada, ela acende: é o que se espera de um dimmer.
bool mudar(const std::string& ap, const std::string& codigo, casa::Valor);
bool definir(const std::string& ap, const std::string& codigo, casa::Valor);  // só o que foi pedido
void alternar(const casa::Aparelho&, const casa::Controle&);
bool luz_apagada(const casa::Aparelho&);  // é lâmpada e se sabe que está apagada
bool oferecer(const casa::Aparelho&, const casa::Controle&, const std::string& opcao);  // falso: a opção não levaria a nada
void desligar_tudo(const std::optional<std::string>& comodo);   // sem perguntar; a pergunta é da tela
void confirmar_apagar(const std::optional<std::string>& comodo);
void aplicar_cena(const std::string& comodo, casa::Cena);
void escolher_campainha(const std::string& ap);                 // pergunta antes
// Visitas que ninguém viu.
int visitas_perdidas(const casa::ToqueUi** ultima = nullptr);
void ver_visitas();
// O aviso mais importante do momento e para onde ele leva (vazio = não há o que fazer aqui).
struct AvisoTela { std::string texto; Cb resolver; };
AvisoTela aviso_do_momento();
// A cada estado novo: conta o que deu certo ou errado longe dos olhos.
void acompanhar(const casa::EstadoUi&);
}  // namespace ui
