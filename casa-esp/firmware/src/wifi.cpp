// Wi-Fi. Quem decide quando tentar de novo é o núcleo; aqui só se conta o que houve.
#include <cstring>
#include <mutex>
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "portas_esp.h"

using casa::ResultadoWifi;
namespace {
std::mutex s_m;
std::string s_ssid, s_senha;
bool s_tentando = false, s_conectado = false, s_trocar = false;

void contar(ResultadoWifi r) { na_app([r] { nucleo().ao_wifi(r); }); }
[[nodiscard]] bool ligar() {  // com s_m preso; falso = nem começou, quem chamou conta depois de soltar
  wifi_config_t c = {};
  memcpy(c.sta.ssid, s_ssid.data(), std::min(s_ssid.size(), sizeof c.sta.ssid));
  memcpy(c.sta.password, s_senha.data(), std::min(s_senha.size(), sizeof c.sta.password));
  c.sta.threshold.authmode = s_senha.empty() ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA_WPA2_PSK;
  c.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
  c.sta.pmf_cfg.capable = true;
  c.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;  // com repetidor, o mais forte
  s_tentando = true;
  s_trocar = false;
  if (esp_wifi_set_config(WIFI_IF_STA, &c) != ESP_OK || esp_wifi_connect() != ESP_OK) {
    s_tentando = false;
    return false;
  }
  return true;
}
void evento(void*, esp_event_base_t base, int32_t id, void* d) {
  // contar() pode esperar lugar na fila da "app", e a "app" pode estar esperando s_m: soltar antes.
  std::unique_lock<std::mutex> g(s_m);
  if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
    s_conectado = true;
    s_tentando = false;
    g.unlock();
    RelogioEsp::iniciar_sntp();
    contar(ResultadoWifi::Conectou);
  } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
    s_conectado = s_tentando = false;
    bool falhou = s_trocar && !ligar();
    if (s_tentando) return;
    g.unlock();
    if (falhou) return contar(ResultadoWifi::Caiu);
    int r = ((wifi_event_sta_disconnected_t*)d)->reason;
    ESP_LOGW("wifi", "caiu, motivo %d", r);
    bool senha = r == WIFI_REASON_AUTH_FAIL || r == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT || r == WIFI_REASON_HANDSHAKE_TIMEOUT || r == WIFI_REASON_MIC_FAILURE;
    contar(senha ? ResultadoWifi::SenhaErrada : ResultadoWifi::Caiu);
  }
}
}  // namespace

void RedeEsp::iniciar() {
  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());
  esp_netif_create_default_wifi_sta();
  esp_netif_create_default_wifi_ap();
  wifi_init_config_t c = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&c));
  ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));  // a senha só fica no cofre
  ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, evento, nullptr));
  ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, evento, nullptr));
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
  ESP_ERROR_CHECK(esp_wifi_start());
  esp_wifi_set_ps(WIFI_PS_NONE);  // fica na tomada; o toque precisa chegar logo
}
void RedeEsp::conectar(const std::string& ssid, const std::string& senha) {
  std::unique_lock<std::mutex> g(s_m);
  bool igual = ssid == s_ssid && senha == s_senha;
  if (igual && s_conectado) { g.unlock(); return contar(ResultadoWifi::Conectou); }
  if (igual && s_tentando) return;
  s_ssid = ssid;
  s_senha = senha;
  if (s_conectado || s_tentando) {
    s_trocar = true;  // continua quando a rede velha soltar
    esp_wifi_disconnect();
  } else if (!ligar()) {
    g.unlock();
    contar(ResultadoWifi::Caiu);
  }
}
