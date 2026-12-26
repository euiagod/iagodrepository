#include "lan_protocolo.h"
#include <ArduinoJson.h>
#include <cstring>
#include "mbedtls/gcm.h"
#include "mbedtls/hkdf.h"
#include "mbedtls/md.h"
#include "mbedtls/platform_util.h"
#include "texto.h"

namespace casa::lan {
namespace {
constexpr char kPrefixo[] = "C1|";
void iv(uint64_t seq, uint8_t o[12]) {
  memset(o, 0, 12);
  for (int i = 0; i < 8; ++i) o[11 - i] = (uint8_t)(seq >> (8 * i));
}
struct Gcm {
  mbedtls_gcm_context c;
  explicit Gcm(const Chave& k) { mbedtls_gcm_init(&c); ok = !mbedtls_gcm_setkey(&c, MBEDTLS_CIPHER_ID_AES, k.data(), 256); }
  ~Gcm() { mbedtls_gcm_free(&c); }
  bool ok;
};
}  // namespace

std::string escrever(const Ola& o) {
  JsonDocument d;
  d["v"] = 1;
  d["t"] = o.resposta ? "ola_ok" : "ola";
  d["de"] = o.de;
  d["p"] = o.pareando;
  d["n"] = o.sorteio;
  std::string s;
  serializeJson(d, s);
  return s;
}
bool ler(const std::string& q, Ola& o) {
  if (q.size() > 512) return false;
  JsonDocument d;
  if (deserializeJson(d, q) || (d["v"] | 0) != 1) return false;
  std::string t = d["t"] | "";
  if (t != "ola" && t != "ola_ok") return false;
  o.resposta = t == "ola_ok";
  o.pareando = d["p"] | false;
  o.de = d["de"] | "";
  o.sorteio = d["n"] | "";
  std::vector<uint8_t> n;
  return !o.de.empty() && o.de.size() <= 32 && de_base64(o.sorteio, n) && n.size() == 16;
}

bool Sessao::abrir(const std::string& ikm, const std::string& c, const std::string& s, const std::string& nc,
                   const std::string& ns, bool sou_cliente) {
  fechar();
  std::vector<uint8_t> a, b;
  if (!de_base64(nc, a) || !de_base64(ns, b) || a.size() != 16 || b.size() != 16) return false;
  a.insert(a.end(), b.begin(), b.end());
  std::string info = "casa-esp/1|" + c + "|" + s;
  uint8_t k[64];
  if (mbedtls_hkdf(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), a.data(), a.size(), (const uint8_t*)ikm.data(), ikm.size(),
                   (const uint8_t*)info.data(), info.size(), k, sizeof k))
    return false;
  memcpy(envio_.data(), sou_cliente ? k : k + 32, 32);
  memcpy(recebe_.data(), sou_cliente ? k + 32 : k, 32);
  mbedtls_platform_zeroize(k, sizeof k);
  aad_envio_ = sou_cliente ? c + ">" + s : s + ">" + c;
  aad_recebe_ = sou_cliente ? s + ">" + c : c + ">" + s;
  return aberta_ = true;
}
void Sessao::fechar() {
  aberta_ = false;
  seq_envio_ = seq_recebe_ = 0;
  mbedtls_platform_zeroize(envio_.data(), 32);
  mbedtls_platform_zeroize(recebe_.data(), 32);
}

std::string Sessao::cifrar(const std::string& t) {
  if (!aberta_) return "";
  Gcm g(envio_);
  uint8_t n[12];
  iv(++seq_envio_, n);
  std::vector<uint8_t> o(t.size() + 16);
  if (!g.ok || mbedtls_gcm_crypt_and_tag(&g.c, MBEDTLS_GCM_ENCRYPT, t.size(), n, 12, (const uint8_t*)aad_envio_.data(),
                                         aad_envio_.size(), (const uint8_t*)t.data(), o.data(), 16, o.data() + t.size()))
    return "";
  return kPrefixo + std::to_string(seq_envio_) + "|" + base64(o.data(), o.size());
}

bool Sessao::decifrar(const std::string& q, std::string& t) {
  if (!aberta_ || !eh_cifrado(q)) return false;
  size_t b = q.find('|', 3);
  if (b == std::string::npos || b == 3 || b > 3 + 19) return false;
  uint64_t seq = 0;
  for (size_t i = 3; i < b; ++i) {
    if (q[i] < '0' || q[i] > '9') return false;
    seq = seq * 10 + (q[i] - '0');
  }
  if (seq <= seq_recebe_) return false;  // repetida
  std::vector<uint8_t> c;
  if (!de_base64(q.substr(b + 1), c) || c.size() < 16) return false;
  Gcm g(recebe_);
  uint8_t n[12];
  iv(seq, n);
  std::string s(c.size() - 16, '\0');
  if (!g.ok || mbedtls_gcm_auth_decrypt(&g.c, s.size(), n, 12, (const uint8_t*)aad_recebe_.data(), aad_recebe_.size(),
                                        c.data() + s.size(), 16, c.data(), (uint8_t*)&s[0]))
    return false;
  seq_recebe_ = seq;
  t = std::move(s);
  return true;
}
std::string derivar(const std::string& ikm, const std::string& uso) {
  std::string o(32, '\0'), info = "casa-esp/1|" + uso;
  if (mbedtls_hkdf(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), nullptr, 0, (const uint8_t*)ikm.data(), ikm.size(),
                   (const uint8_t*)info.data(), info.size(), (uint8_t*)&o[0], 32))
    return "";
  return o;
}
bool eh_cifrado(const std::string& q) { return !q.compare(0, 3, kPrefixo); }
}  // namespace casa::lan
