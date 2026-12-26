#!/usr/bin/env python3
"""Junta as fotos de galeria.js em folhas de até 8 telas, em tamanho dobrado."""
import json, os, sys
from collections import OrderedDict
from PIL import Image, ImageDraw, ImageFont
pasta, saida, fonte = sys.argv[1], sys.argv[2], sys.argv[3]
L, A, M, T = 960, 640, 40, 56
letra = ImageFont.truetype(fonte, 30)
folhas = OrderedDict()
for f in json.load(open(os.path.join(pasta, "lista.json"))):
    folhas.setdefault(f["folha"], []).append(f)
os.makedirs(saida, exist_ok=True)
for nome, fs in folhas.items():
    assert len(fs) <= 8, nome
    linhas = (len(fs) + 1) // 2
    im = Image.new("RGB", (2 * L + 3 * M, linhas * (A + T + M) + M), (0xD9, 0xD6, 0xD0))
    d = ImageDraw.Draw(im)
    for i, f in enumerate(fs):
        x, y = M + i % 2 * (L + M), M + i // 2 * (A + T + M)
        d.text((x + 4, y + 4), f["legenda"], font=letra, fill=(0x33, 0x33, 0x33))
        d.rounded_rectangle((x - 10, y + T - 10, x + L + 9, y + T + A + 9), 26, fill=(11, 11, 12))
        im.paste(Image.open(os.path.join(pasta, f["arquivo"])).resize((L, A), Image.LANCZOS), (x, y + T))
    im.save(os.path.join(saida, nome + ".png"), optimize=True)
