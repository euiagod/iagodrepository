#!/usr/bin/env bash
# Gera as fontes com acentos do português. Só é preciso rodar de novo para mudar
# tamanho, letras ou ícones: o resultado já está em firmware/components/ui/fontes.
# Letras: Inter 4.1 (SIL OFL 1.1). Ícones: Tabler Icons 3.36.0 (MIT).
set -euo pipefail
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
D="${CASA_DEPS:-$RAIZ/.deps}/fontes"; O="$RAIZ/firmware/components/ui/fontes"
mkdir -p "$D" "$O"
pegar() { [ -f "$D/$1" ] || curl -fsSL --retry 3 -o "$D/$1" "$2"; echo "$3  $D/$1" | sha256sum -c --quiet; }
pegar inter.zip https://github.com/rsms/inter/releases/download/v4.1/Inter-4.1.zip 9883fdd4a49d4fb66bd8177ba6625ef9a64aa45899767dde3d36aa425756b11e
pegar tabler.tgz https://registry.npmjs.org/@tabler/icons-webfont/-/icons-webfont-3.36.0.tgz 48e77bb55c09e421fdbba3daa20dd9c651ac2f6bf8e75a7613ed201959508bcb
for f in Inter-Medium InterDisplay-Regular InterDisplay-Light; do
  [ -f "$D/$f.ttf" ] || python3 -c "import sys,zipfile; open(sys.argv[2],'wb').write(zipfile.ZipFile(sys.argv[1]).read('extras/ttf/'+sys.argv[3]))" "$D/inter.zip" "$D/$f.ttf" "$f.ttf"
done
[ -f "$D/tabler.ttf" ] || tar xzf "$D/tabler.tgz" -O package/dist/fonts/tabler-icons.ttf > "$D/tabler.ttf"
[ -x "$D/node_modules/.bin/lv_font_conv" ] || npm install --silent --prefix "$D" lv_font_conv@1.5.3
[ -d "$D/py/fontTools" ] || python3 -m pip install --quiet --target "$D/py" fonttools==4.60.1
rm -f "$O"/*.c
conv() { "$D/node_modules/.bin/lv_font_conv" --bpp 4 --format lvgl --no-compress --lv-include lvgl.h "$@"; }
# Toda letra que pode aparecer num nome vindo da conta. Nenhuma destas pode faltar.
LETRAS="0x20-0x7E,0xA0-0xFF,0x2013,0x2014,0x2026"
for t in 18 20 24; do conv --size $t --font "$D/Inter-Medium.ttf" -r "$LETRAS" -o "$O/fonte_$t.c"; done
conv --size 40 --font "$D/InterDisplay-Regular.ttf" -r "$LETRAS" -o "$O/fonte_40.c"
# Só números: relógio e valores grandes ( espaço % , - 0-9 : ° — )
for t in 72 112; do conv --size $t --font "$D/InterDisplay-Light.ttf" -r "0x20,0x25,0x2C,0x2D,0x30-0x3A,0xB0,0x2014" -o "$O/numeros_$t.c"; done
# Nome do ícone na Tabler = código. Os nomes usados na tela estão em tema.h.
ICONES="0xEA51,0xEBD9,0xF3A2,0xEA35,0xED07,0xECE9,0xEB20,0xEA60,0xEA61,0xEB0D,0xEBEA,0xEB52,0xECFA,0xEA06,0xEAC1,0xF02C,0xEB0B,0xEAF2,0xEA5E,0xEB55"
ICONES="$ICONES,0xEA54,0xECEE,0xEB30,0xEAF8,0xEA76,0xEA72,0xEC0B,0xECD9,0xF84B,0xEAE2,0xEB38,0xEA97,0xEA34,0xEB13,0xEA8C,0xEAE8,0xEC38,0xEB01,0xEB40"
ICONES="$ICONES,0xEFAF,0xEEFF,0xEB5C,0xEA89,0xEF48,0xEBBB,0xED7E,0xEF4C,0xF25E,0xF28A,0xEF01,0xEF0E"
PYTHONPATH="$D/py" python3 "$RAIZ/ferramentas/virar_miolos.py" "$D/tabler.ttf" "$D/tabler-certa.ttf" "$ICONES"
for t in 24 28 44; do conv --size $t --font "$D/tabler-certa.ttf" -r "$ICONES" -o "$O/icones_$t.c"; done
sed -i '/^ \* Opts:/d' "$O"/*.c
ls -l "$O"
