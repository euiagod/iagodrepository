// Todos os prazos num lugar só. [S] = suposição do doc 03, ajustar com medidas reais.
#pragma once
#include "modelo.h"
namespace casa::tempos {
constexpr Ms kWifiDemorado = 20000;
constexpr Ms kHoraDemorada = 30000;
constexpr Ms kReconfere1010 = 5000;
constexpr Ms kChaveInvalidaTenta = 6 * 3600 * 1000;
constexpr Ms kLimitePadrao = 60000;
constexpr Ms kLimiteMin = 10000;               // [S] piso, dobra a cada 429 seguido: o servidor pode mandar "0"
constexpr Ms kLimiteDobraAte = 3600 * 1000;    // [S]
constexpr Ms kLimiteMax = 24 * 3600 * 1000;    // [S] Retry-After absurdo não desliga o painel para sempre
constexpr Ms kListaRecuoMax = 5 * 60 * 1000;   // [S] a lista respondeu, mas com erro
constexpr Ms kWsComprovado = 40000;
constexpr Ms kWsFatalTenta = 30 * 60 * 1000;
constexpr Ms kWsAbrirLimite = 20000;
constexpr Ms kDesatualizadoApos = 10000;
constexpr Ms kPollSemTempoReal = 15 * 60 * 1000;
constexpr Ms kRecuoMax = 60000;
constexpr Ms kReleituraMin = 60000;
constexpr Ms kEntreAparelhos = 1000;
constexpr Ms kEntreComandos = 500;
constexpr Ms kConfirma1 = 2000;
constexpr Ms kConfirma2 = 3000;
constexpr Ms kConfirmaLimite = 6500;
constexpr Ms kFalhaVisivel = 5000;
constexpr Ms kEventoVelho = 60000;   // [S]
constexpr Ms kMesmoToque = 10000;    // [S]
constexpr Ms kAvisoAberto = 60000;
constexpr Ms kAvisoAposFoto = 30000;
constexpr Ms kOutraFoto = 20000;
constexpr Ms kSomRepete = 5000;      // [S]
constexpr Ms kSomTotal = 30000;      // [S]
constexpr Ms kFotoPasso = 2000;
constexpr int kFotoTentativas1 = 15;
constexpr Ms kFotoPassoFinal = 3000;
constexpr int kFotoTentativas2 = 3;
constexpr Ms kFotoLimiteTotal = 45000;
constexpr Ms kFotoBaixarLimite = 10000;
constexpr uint32_t kFotoMaxBytes = 512 * 1024;  // [S]
constexpr Ms kPortalLimite = 10 * 60 * 1000;
constexpr Ms kPortalPronto = 4000;
constexpr Ms kAvisoFicouSem = 10 * 60 * 1000;   // [S]
constexpr Ms kFicouSemMin = 10000;              // [S]
constexpr Ms kAvisoGrupo = 8000;                // [S]
constexpr int64_t kModeloValeMs = 7LL * 24 * 3600 * 1000;
constexpr Ms kPulso = 5000;
constexpr Ms kSemPrincipal = 30000;
constexpr Ms kCodigoVale = 10 * 60 * 1000;
constexpr Ms kDiagnosticoVale = 10 * 60 * 1000;
constexpr Ms kConfirmadoVisivel = 1500;          // [S] ciclo "confirmado", para a tela animar
constexpr Ms kClimaCada = 30 * 60 * 1000;
constexpr Ms kClimaVale = 2 * 3600 * 1000;       // depois disso o clima some
constexpr Ms kLeituraVale = 6 * 3600 * 1000;     // [S] sensor calado há mais que isso = leitura velha
constexpr int kTetoDiario = 500;                // [S]
constexpr size_t kWsMaxBytes = 64 * 1024;       // [S]
constexpr size_t kHistorico = 5;
}  // namespace casa::tempos
