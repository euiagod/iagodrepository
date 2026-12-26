#!/usr/bin/env bash
# Gera as fontes com acentos do português. Só é preciso rodar de novo para mudar
# tamanho, letras ou ícones: o resultado já está em firmware/components/ui/fontes.
# Letras: Inter 4.1 (SIL OFL 1.1). Ícones: Material Design Icons 7.4.47, Pictogrammers (Apache 2.0).
set -euo pipefail
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
D="${CASA_DEPS:-$RAIZ/.deps}/fontes"; O="$RAIZ/firmware/components/ui/fontes"
mkdir -p "$D" "$O"
pegar() { [ -f "$D/$1" ] || curl -fsSL --retry 3 -o "$D/$1" "$2"; echo "$3  $D/$1" | sha256sum -c --quiet; }
pegar inter.zip https://github.com/rsms/inter/releases/download/v4.1/Inter-4.1.zip 9883fdd4a49d4fb66bd8177ba6625ef9a64aa45899767dde3d36aa425756b11e
pegar mdi.tgz https://registry.npmjs.org/@mdi/font/-/font-7.4.47.tgz 66131558352dc8df724feac30f3b7bf7ee7311a79e4f8436f3637c0993edb773
for f in Inter-Medium Inter-SemiBold InterDisplay-Bold InterDisplay-SemiBold InterDisplay-Light; do
  [ -f "$D/$f.ttf" ] || python3 -c "import sys,zipfile; open(sys.argv[2],'wb').write(zipfile.ZipFile(sys.argv[1]).read('extras/ttf/'+sys.argv[3]))" "$D/inter.zip" "$D/$f.ttf" "$f.ttf"
done
[ -f "$D/mdi.ttf" ] || tar xzf "$D/mdi.tgz" -O package/fonts/materialdesignicons-webfont.ttf > "$D/mdi.ttf"
[ -x "$D/node_modules/.bin/lv_font_conv" ] || npm install --silent --prefix "$D" lv_font_conv@1.5.3
rm -f "$O"/*.c
conv() { "$D/node_modules/.bin/lv_font_conv" --bpp 4 --format lvgl --no-compress --lv-include lvgl.h "$@"; }
# Toda letra que pode aparecer num nome vindo da conta. Nenhuma destas pode faltar.
LETRAS="0x20-0x7E,0xA0-0xFF,0x2013,0x2014,0x2026"
for t in 14 18; do conv --size $t --font "$D/Inter-Medium.ttf" -r "$LETRAS" -o "$O/fonte_$t.c"; done
for t in 16 18; do conv --size $t --font "$D/Inter-SemiBold.ttf" -r "$LETRAS" -o "$O/forte_$t.c"; done
conv --size 28 --font "$D/InterDisplay-Bold.ttf" -r "$LETRAS" -o "$O/forte_28.c"
# Só números: temperatura e relógio ( espaço % , - 0-9 : ° — )
NUMEROS="0x20,0x25,0x2C,0x2D,0x30-0x3A,0xB0,0x2014"
conv --size 56 --font "$D/InterDisplay-Light.ttf" -r "$NUMEROS" -o "$O/numeros_56.c"
conv --size 128 --font "$D/InterDisplay-SemiBold.ttf" -r "$NUMEROS" -o "$O/numeros_128.c"
# Os ícones usados na tela estão em tema.h, com o código que têm na fonte.
ICONES="$(grep -o 'U000F[0-9A-F]*' "$RAIZ/firmware/components/ui/tema.h" | sort -u | sed 's/U000/0x/' | paste -sd,)"
for t in 22 28 44; do conv --size $t --font "$D/mdi.ttf" -r "$ICONES" -o "$O/icones_$t.c"; done
sed -i '/^ \* Opts:/d' "$O"/*.c
ls -l "$O"
