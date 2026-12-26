#include "jpeg_tjpgd.h"
#include <cstring>
#include "foto.h"
extern "C" {
#include "src/libs/tjpgd/tjpgd.h"
}
namespace {
struct Ctx { const std::vector<uint8_t>* in; size_t pos; std::vector<uint8_t> rgb; int l; };
size_t ler(JDEC* j, uint8_t* b, size_t n) {
  Ctx& c = *(Ctx*)j->device;
  n = std::min(n, c.in->size() - c.pos);
  if (b) memcpy(b, c.in->data() + c.pos, n);
  c.pos += n;
  return n;
}
int por(JDEC* j, void* bmp, JRECT* r) {
  Ctx& c = *(Ctx*)j->device;
  auto* s = (const uint8_t*)bmp;
  size_t w = (r->right - r->left + 1) * 3;
  for (int y = r->top; y <= r->bottom; ++y, s += w) memcpy(&c.rgb[((size_t)y * c.l + r->left) * 3], s, w);
  return 1;
}
}  // namespace
bool JpegTjpgd::decodificar(const std::vector<uint8_t>& in, int ml, int ma, std::vector<uint16_t>& px, int& l, int& a) {
  casa::InfoJpeg i = casa::ler_info_jpeg(in.data(), in.size());
  if (!i.baseline || i.largura > casa::kJpegMaxL || i.altura > casa::kJpegMaxA || !casa::caber(i.largura, i.altura, ml, ma, l, a)) return false;
  std::vector<uint8_t> pool(8192);
  Ctx c{&in, 0, {}, 0};
  JDEC j;
  if (jd_prepare(&j, ler, pool.data(), pool.size(), &c) != JDR_OK) return false;
  c.l = j.width;
  c.rgb.resize((size_t)j.width * j.height * 3);
  if (jd_decomp(&j, por, 0) != JDR_OK) return false;
  px.resize((size_t)l * a);
  for (int y = 0; y < a; ++y) {  // média da área: sem serrilhado
    int y0 = y * j.height / a, y1 = std::max(y0 + 1, (y + 1) * j.height / a);
    for (int x = 0; x < l; ++x) {
      int x0 = x * j.width / l, x1 = std::max(x0 + 1, (x + 1) * j.width / l);
      unsigned s[3] = {}, n = 0;
      for (int v = y0; v < y1; ++v)
        for (int u = x0; u < x1; ++u, ++n)
          for (int k = 0; k < 3; ++k) s[k] += c.rgb[((size_t)v * j.width + u) * 3 + k];
      unsigned b = s[0] / n, g = s[1] / n, r = s[2] / n;  // o TJpgDec da LVGL entrega BGR
      px[(size_t)y * l + x] = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3;
    }
  }
  return true;
}
