// A tela inteira. Só lê EstadoUi e só devolve Intencao: não conhece Tuya,
// rede nem placa. Trocar o visual é mexer dentro desta pasta.
#pragma once
#include <functional>
#include <memory>
#include <string>
#include "estado_ui.h"
#include "lvgl.h"

namespace ui {
struct Ligacoes {
  std::function<casa::Erro(const casa::Intencao&)> executar;
  std::function<std::shared_ptr<const casa::Imagem>(const std::string& toque_id)> foto;
  std::function<void(bool)> repouso;       // entrou/saiu; o núcleo cuida do brilho
};
void iniciar(Ligacoes);                    // com a LVGL e a tela já criadas
void passo(const casa::EstadoUi&);         // a cada volta, antes de lv_timer_handler()
// O que está na tela agora: {tela, deck, repouso, dialogo, alvos:[…], textos:[…]}
std::string tela_json();
}  // namespace ui
