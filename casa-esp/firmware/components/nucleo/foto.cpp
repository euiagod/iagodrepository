#include "foto.h"
#include <algorithm>

namespace casa {
using namespace tempos;
using tuya::Falha;

void FotoCapturaIpc::fim(MotivoSemFoto m) {
  ativo_ = false;
  ++serie_;
  Resultado r;
  r.motivo = m;
  auto cb = std::move(cb_);
  cb(r);
}

void FotoCapturaIpc::pedir(const std::string& id, AoMudar cb) {
  ++serie_;
  cb_ = std::move(cb);
  id_ = id;
  ativo_ = voando_ = true;
  tentativas_ = 0;
  inicio_ = r_.agora();
  cb_({EstadoFoto::Pedindo, MotivoSemFoto::Nenhum, ""});
  uint32_t s = serie_;
  chamar_(true, id_, tuya::corpo_alocar(id_), [this, s](const tuya::Envelope& e) {
    if (s != serie_) return;
    voando_ = false;
    if (e.falha == Falha::Limite || (e.falha == Falha::NaoSaiu && e.status == kStatusLimitado)) return fim(MotivoSemFoto::Limite);
    if (e.falha == Falha::Rede || e.falha == Falha::NaoSaiu || e.falha == Falha::Chave) return fim(MotivoSemFoto::SemConexao);
    if (!tuya::ler_alocacao(e, aloc_) || !aloc_.aceita) return fim(MotivoSemFoto::Recusada);
    prox_ = r_.agora() + kFotoPasso;
    cb_({EstadoFoto::Aguardando, MotivoSemFoto::Nenhum, ""});
  });
}

void FotoCapturaIpc::resolver() {
  voando_ = true;
  int n = ++tentativas_;
  // Próxima contada a partir do envio, para respeitar "a cada 2 s".
  prox_ = r_.agora() + (n < kFotoTentativas1 ? kFotoPasso : kFotoPassoFinal);
  uint32_t s = serie_;
  chamar_(false, id_, tuya::corpo_resolver(id_, aloc_), [this, s](const tuya::Envelope& e) {
    if (s != serie_) return;
    voando_ = false;
    if (e.falha == Falha::Limite || (e.falha == Falha::NaoSaiu && e.status == kStatusLimitado)) return fim(MotivoSemFoto::Limite);
    tuya::Resolucao r;
    if (tuya::ler_resolucao(e, r) && !r.pendente) {
      if (r.url.compare(0, 8, "https://")) return fim(MotivoSemFoto::ErroBaixar);  // vazia ou insegura
      ativo_ = false;
      ++serie_;
      Resultado ok;
      ok.estado = EstadoFoto::Baixando;
      ok.url = r.url;
      auto cb = std::move(cb_);
      cb(ok);
      return;
    }
    if (tentativas_ >= kFotoTentativas1 + kFotoTentativas2)
      fim(e.falha == Falha::Rede || e.falha == Falha::NaoSaiu ? MotivoSemFoto::SemConexao : MotivoSemFoto::TempoEsgotado);
  });
}

void FotoCapturaIpc::passo() {
  if (!ativo_) return;
  Ms agora = r_.agora();
  if (agora - inicio_ >= kFotoLimiteTotal) return fim(MotivoSemFoto::TempoEsgotado);
  if (voando_ || agora < prox_) return;
  resolver();
}

InfoJpeg ler_info_jpeg(const uint8_t* d, size_t n) {
  InfoJpeg r;
  if (n < 4 || d[0] != 0xFF || d[1] != 0xD8) return r;
  for (size_t i = 2; i + 9 < n;) {
    if (d[i] != 0xFF) return r;
    uint8_t m = d[i + 1];
    if (m == 0xFF) { ++i; continue; }
    if (m == 0x01 || (m >= 0xD0 && m <= 0xD7)) { i += 2; continue; }
    size_t t = d[i + 2] << 8 | d[i + 3];
    if (t < 2) return r;
    if (m >= 0xC0 && m <= 0xCF && m != 0xC4 && m != 0xC8 && m != 0xCC) {
      r.baseline = m == 0xC0 && d[i + 4] == 8;
      r.altura = d[i + 5] << 8 | d[i + 6];
      r.largura = d[i + 7] << 8 | d[i + 8];
      r.valido = r.largura > 0 && r.altura > 0;
      return r;
    }
    if (m == 0xDA || m == 0xD9) return r;
    i += 2 + t;
  }
  return r;
}

bool caber(int l, int a, int ml, int ma, int& sl, int& sa) {
  if (l <= 0 || a <= 0) return false;
  sl = std::min(l, ml);
  sa = (int)((int64_t)a * sl / l);
  if (sa > ma) { sa = ma; sl = (int)((int64_t)l * sa / a); }
  sl = sl / 8 * 8;
  sa = sa / 8 * 8;
  return sl >= 8 && sa >= 8 && l <= sl * 8 && a <= sa * 8;
}
}  // namespace casa
