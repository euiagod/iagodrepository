#include <sys/time.h>
#include "esp_netif_sntp.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "portas_esp.h"

casa::Ms RelogioEsp::agora() { return esp_timer_get_time() / 1000; }
int64_t RelogioEsp::epoch_ms() {
  timeval t;
  gettimeofday(&t, nullptr);
  // Antes de 2026 = relógio ainda não acertado.
  return t.tv_sec < 1767225600 ? 0 : (int64_t)t.tv_sec * 1000 + t.tv_usec / 1000;
}
void RelogioEsp::iniciar_sntp() {
  static bool feito = false;
  if (feito) return;
  feito = true;
  esp_sntp_config_t c = ESP_NETIF_SNTP_DEFAULT_CONFIG_MULTIPLE(2, ESP_SNTP_SERVER_LIST("a.st1.ntp.br", "pool.ntp.org"));
  esp_netif_sntp_init(&c);
}
void AleatorioEsp::preencher(uint8_t* b, size_t n) { esp_fill_random(b, n); }
