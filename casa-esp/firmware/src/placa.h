// TODOS os pinos e particularidades da placa. Único lugar.
//
// *** NÃO CONFIRMADO ***
// Copiado da placa irmã JC3248W535 (doc 03, seção 9). O anúncio diz JC4832W535.
// Confira a etiqueta e os pinos ANTES de gravar (passo 8 do doc 03, H0).
#pragma once
#include "driver/gpio.h"

namespace placa {
// Tela AXS15231B, QSPI, 320×480 em pé
constexpr gpio_num_t kTelaCs = GPIO_NUM_45, kTelaClk = GPIO_NUM_47;
constexpr gpio_num_t kTelaD0 = GPIO_NUM_21, kTelaD1 = GPIO_NUM_48, kTelaD2 = GPIO_NUM_40, kTelaD3 = GPIO_NUM_39;
constexpr gpio_num_t kTelaTe = GPIO_NUM_38;  // GPIO_NUM_NC se não existir
constexpr int kTelaHz = 40 * 1000 * 1000;
constexpr bool kTelaBgr = false;       // azul e vermelho trocados? inverter
constexpr bool kTelaCorInvertida = false;
constexpr bool kGirar180 = false;      // imagem de cabeça para baixo? inverter (o toque acompanha)
// EXPERIÊNCIA, desligada. O componente da Espressif diz que em QSPI só vale o
// quadro inteiro. Como cada quadro recomeça do alto (RAMWR), talvez dê para parar
// na última linha que mudou. Ligue só para medir na placa; se a imagem sair
// deslocada ou piscar, desligue.
constexpr bool kPararNaUltimaLinha = false;

// Toque (mesmo chip, I2C)
constexpr gpio_num_t kToqueSda = GPIO_NUM_4, kToqueScl = GPIO_NUM_8;
constexpr int kToqueHz = 400 * 1000;

// Luz de fundo
constexpr gpio_num_t kLuz = GPIO_NUM_1;
constexpr bool kLuzAtivaEmBaixo = false;

// Amplificador I2S
constexpr gpio_num_t kSomWs = GPIO_NUM_2, kSomBclk = GPIO_NUM_42, kSomDados = GPIO_NUM_41;
}  // namespace placa
