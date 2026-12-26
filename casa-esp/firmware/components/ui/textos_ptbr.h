// Todos os textos que a pessoa lê (doc 03, 4.3) e as frases montadas.
#pragma once
#include <string>
#include "estado_ui.h"

namespace ui::txt {
std::string erro(casa::Erro);
std::string sem_foto(casa::MotivoSemFoto);
std::string aviso(const casa::EstadoUi&, const casa::Aviso&);
std::string aviso_fixo(const casa::EstadoUi&);  // chave recusada, região; vazio = nada
std::string conexao(const casa::EstadoUi&);     // curto, para o bloco e o topo
std::string visita_perdida(const casa::EstadoUi&);  // vazio = nenhuma
std::string comodo(const casa::ComodoUi&, int aparelhos, bool duvida, bool curto = false);
std::string portal(const casa::EstadoUi&);
std::string ha(int segundos);
std::string hora(int64_t epoch_ms, int fuso_min);          // "14:32" ou "--:--"
std::string dia_hora(int64_t epoch_ms, int64_t agora_ms, int fuso_min);  // "Hoje, 14:32"
std::string data(int64_t epoch_ms, int fuso_min);          // "Sáb, 26 dez" ou vazio
std::string data_longa(int64_t epoch_ms, int fuso_min);    // "sábado, 26 de dezembro" ou vazio
std::string ceu(casa::TempoCeu, bool dia);
std::string nome_controle(const casa::Controle&);
std::string opcao(const std::string&);
std::string leitura(const casa::Leitura&);        // "21,5 °C" ou "21,5 °C · antiga"
std::string leitura_quando(const casa::Leitura&, const casa::EstadoUi&);
std::string estado(const casa::Aparelho&, const casa::Controle*, bool curto = false);  // linha de baixo do cartão
std::string aparelhos(int n);
std::string trocar(std::string modelo, const char* chave, const std::string& valor);
}  // namespace ui::txt
