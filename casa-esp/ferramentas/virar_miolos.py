#!/usr/bin/env python3
"""A fonte da Tabler desenha o lado de fora e o miolo dos ícones no mesmo sentido, e
os miolos saem cheios. Aqui cada contorno que está todo dentro de outro é invertido.
Ela também declara recuo zero à esquerda, o que encosta o ícone na borda do seu
quadrado; o recuo passa a ser o do próprio desenho, que é centrado."""
import sys
from fontTools.pens.recordingPen import RecordingPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.reverseContourPen import ReverseContourPen
from fontTools.ttLib import TTFont

entrada, saida, codigos = sys.argv[1], sys.argv[2], [int(c, 16) for c in sys.argv[3].split(",")]

def pontos(contorno):  # curvas viram segmentos curtos
    p, eu = [], (0, 0)
    for op, a in contorno:
        if op in ("moveTo", "lineTo"):
            eu = a[0]; p.append(eu)
        elif op == "qCurveTo":
            fora = list(a[:-1])
            for i, c in enumerate(fora):
                fim = a[-1] if i == len(fora) - 1 else ((c[0] + fora[i + 1][0]) / 2, (c[1] + fora[i + 1][1]) / 2)
                for k in range(1, 7):
                    t = k / 6
                    p.append(tuple((1 - t) ** 2 * eu[j] + 2 * t * (1 - t) * c[j] + t * t * fim[j] for j in (0, 1)))
                eu = fim
    return p

def dentro(q, poli):
    r = False
    for (x1, y1), (x2, y2) in zip(poli, poli[1:] + poli[:1]):
        if (y1 > q[1]) != (y2 > q[1]) and q[0] < (x2 - x1) * (q[1] - y1) / (y2 - y1) + x1:
            r = not r
    return r

def area(p):
    return sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(p, p[1:] + p[:1]))

f = TTFont(entrada)
mapa, desenhos = f.getBestCmap(), f["glyf"]
for c in codigos:
    r = RecordingPen()
    desenhos[mapa[c]].draw(r, desenhos)
    cs, atual = [], []
    for op in r.value:
        atual.append(op)
        if op[0] in ("closePath", "endPath"):
            cs.append(atual); atual = []
    ps = [pontos(k) for k in cs]
    novo = TTGlyphPen(None)
    for i, k in enumerate(cs):
        fundura = sum(all(dentro(q, ps[j]) for q in ps[i]) for j in range(len(cs)) if j != i)
        pena = ReverseContourPen(novo) if (area(ps[i]) > 0) != (fundura % 2 == 1) else novo
        for op, a in k:
            getattr(pena, op)(*a)
    g = desenhos[mapa[c]] = novo.glyph()
    g.recalcBounds(desenhos)
    f["hmtx"][mapa[c]] = (f["hmtx"][mapa[c]][0], g.xMin)
f.save(saida)
