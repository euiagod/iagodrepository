#include <cstring>
#include "esp_jpeg_dec.h"
#include "esp_log.h"
#include "foto.h"
#include "portas_esp.h"

bool JpegEsp::decodificar(const std::vector<uint8_t>& in, int ml, int ma, std::vector<uint16_t>& px, int& l, int& a) {
  casa::InfoJpeg i = casa::ler_info_jpeg(in.data(), in.size());
  if (!i.baseline || i.largura > casa::kJpegMaxL || i.altura > casa::kJpegMaxA || !casa::caber(i.largura, i.altura, ml, ma, l, a)) return false;
  jpeg_dec_config_t c = DEFAULT_JPEG_DEC_CONFIG();
  c.output_type = JPEG_PIXEL_FORMAT_RGB565_LE;
  c.scale.width = l;
  c.scale.height = a;
  jpeg_dec_handle_t d = nullptr;
  if (jpeg_dec_open(&c, &d) != JPEG_ERR_OK) return false;
  jpeg_dec_io_t io = {};
  io.inbuf = const_cast<uint8_t*>(in.data());
  io.inbuf_len = in.size();
  jpeg_dec_header_info_t h = {};
  int n = 0;
  uint8_t* o = nullptr;
  bool ok = jpeg_dec_parse_header(d, &io, &h) == JPEG_ERR_OK && jpeg_dec_get_outbuf_len(d, &n) == JPEG_ERR_OK && n == l * a * 2 &&
            (o = (uint8_t*)jpeg_calloc_align(n, 16)) != nullptr;
  if (ok) {
    io.outbuf = o;
    ok = jpeg_dec_process(d, &io) == JPEG_ERR_OK;
    if (ok) {
      px.resize((size_t)l * a);
      memcpy(px.data(), o, n);
    }
  }
  if (!ok) ESP_LOGW("jpeg", "não abri a foto (%dx%d → %dx%d, %d bytes)", i.largura, i.altura, l, a, n);
  if (o) jpeg_free_align(o);
  jpeg_dec_close(d);
  return ok;
}
