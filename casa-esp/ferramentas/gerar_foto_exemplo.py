#!/usr/bin/env python3
"""Desenha a "foto" da casa falsa (ilustração, não é pessoa) em JPEG baseline e progressivo."""
import io, os
from PIL import Image, ImageDraw
W, H = 640, 480
im = Image.new("RGB", (W, H), (150, 190, 215))
d = ImageDraw.Draw(im)
d.rectangle((0, 330, W, H), fill=(120, 130, 110))
d.polygon([(200, H), (270, 330), (370, 330), (440, H)], fill=(170, 165, 155))
d.rectangle((0, 200, 150, 330), fill=(200, 120, 90))
d.rectangle((40, 235, 95, 290), fill=(250, 235, 170))
d.ellipse((520, 30, 600, 110), fill=(255, 225, 120))             # sol: tem de continuar redondo
d.ellipse((255, 150, 385, 280), fill=(235, 190, 150))            # boneco
d.pieslice((250, 135, 390, 275), 180, 360, fill=(60, 70, 110))   # boné
d.rectangle((385, 195, 420, 207), fill=(60, 70, 110))
d.ellipse((292, 210, 306, 224), fill=(40, 40, 40))
d.ellipse((336, 210, 350, 224), fill=(40, 40, 40))
d.arc((295, 215, 347, 260), 20, 160, fill=(120, 40, 40), width=5)
d.rounded_rectangle((225, 285, 415, 470), 40, fill=(230, 150, 40))
d.rectangle((285, 350, 420, 440), fill=(190, 150, 100), outline=(140, 105, 65), width=4)  # pacote
for x, y in ((0, 0), (W, 0), (0, H), (W, H)):  # cantos claros: aparecendo os quatro, nada foi cortado
    sx, sy = (1 if x == 0 else -1), (1 if y == 0 else -1)
    for dx, dy in ((44, 5), (5, 44)):
        x0, x1 = sorted((x + sx * 14, x + sx * (14 + dx))); y0, y1 = sorted((y + sy * 14, y + sy * (14 + dy)))
        d.rectangle((x0, y0, x1, y1), fill=(245, 245, 240))
def jpeg(**k):
    b = io.BytesIO(); im.save(b, "JPEG", quality=70, **k); return b.getvalue()
def c(nome, b):
    return f"const unsigned char {nome}[] = {{{','.join(map(str, b))}}};\nconst unsigned int {nome}_n = {len(b)};\n"
a = os.path.join(os.path.dirname(__file__), "..", "simulador", "src", "foto_exemplo.cpp")
open(a, "w").write('// Gerado por ferramentas/gerar_foto_exemplo.py\n#include "foto_exemplo.h"\n' +
                   c("kFotoBaseline", jpeg()) + c("kFotoProgressiva", jpeg(progressive=True)))
