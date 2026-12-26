#include "esp_log.h"
#include "nvs_flash.h"
#include "portas_esp.h"

static const char* TAG = "cofre";
static nvs_handle_t s_nvs;

void CofreNvs::iniciar() {
  // Com CONFIG_NVS_ENCRYPTION, nvs_flash_init() já abre cifrada (nível 1).
  esp_err_t e = nvs_flash_init();
  if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_LOGW(TAG, "NVS de outro formato: recomeçando");
    ESP_ERROR_CHECK(nvs_flash_erase());
    e = nvs_flash_init();
  }
  ESP_ERROR_CHECK(e);
  ESP_ERROR_CHECK(nvs_open("casa", NVS_READWRITE, &s_nvs));
}
std::optional<std::string> CofreNvs::ler(const char* k) {
  size_t n = 0;
  if (nvs_get_blob(s_nvs, k, nullptr, &n) != ESP_OK) return std::nullopt;
  std::string s(n, '\0');
  if (n && nvs_get_blob(s_nvs, k, &s[0], &n) != ESP_OK) return std::nullopt;
  return s;
}
bool CofreNvs::gravar(const char* k, const std::string& v) {
  auto antes = ler(k);
  if (antes ? *antes == v : v.empty()) return true;  // poupa a flash
  esp_err_t e;
  if (v.empty()) {
    e = nvs_erase_key(s_nvs, k);
    if (e == ESP_ERR_NVS_NOT_FOUND) e = ESP_OK;
  } else {
    e = nvs_set_blob(s_nvs, k, v.data(), v.size());
  }
  if (e == ESP_OK) e = nvs_commit(s_nvs);
  if (e != ESP_OK) ESP_LOGE(TAG, "não gravei %s: %s", k, esp_err_to_name(e));
  return e == ESP_OK;
}
void CofreNvs::apagar_tudo() {
  // Apaga a partição inteira: nvs_erase_all só marca as entradas, e a chave
  // continuaria legível pela USB.
  nvs_close(s_nvs);
  nvs_flash_deinit();
  ESP_ERROR_CHECK(nvs_flash_erase());
  iniciar();
}
