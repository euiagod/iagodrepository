#!/usr/bin/env bash
# Gera as fontes com acentos do português. Só é preciso rodar de novo para mudar
# tamanho, letras ou ícones: o resultado já está em firmware/components/ui/fontes.
# Montserrat: SIL OFL 1.1. Font Awesome 5 Free: SIL OFL 1.1 (fontes).
set -euo pipefail
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
D="${CASA_DEPS:-$RAIZ/.deps}/fontes"; O="$RAIZ/firmware/components/ui/fontes"
B="https://raw.githubusercontent.com/lvgl/lvgl/v9.6.1/scripts/generators/built_in_font"
mkdir -p "$D" "$O"
pegar() { [ -f "$D/$1" ] || curl -fsSL --retry 3 -o "$D/$1" "$B/$2"; echo "$3  $D/$1" | sha256sum -c --quiet; }
pegar m.ttf Montserrat-Medium.ttf 421f26b23e2be6b98373d32acd3cb2897b154d4bf0a77d26534ce476e4cbed53
pegar fa.woff FontAwesome5-Solid%2BBrands%2BRegular.woff f4e42f6cd69e5dbdcccc0f2f5be136cebde0e427641e45403bf9173a92da95f4
[ -x "$D/node_modules/.bin/lv_font_conv" ] || npm install --silent --prefix "$D" lv_font_conv@1.5.3
conv() { "$D/node_modules/.bin/lv_font_conv" --bpp 4 --format lvgl --no-compress --lv-include lvgl.h "$@"; sed -i '/^ \* Opts:/d' "$O"/*.c; }
LETRAS="0x20-0x7E,0xA0-0xFF,0x2013,0x2014,0x2026"
for t in 18 20 24 40; do conv --size $t --font "$D/m.ttf" -r "$LETRAS" -o "$O/fonte_$t.c"; done
conv --size 72 --font "$D/m.ttf" -r "0x20,0x2D,0x30-0x3A,0xB0" -o "$O/fonte_72.c"
# lâmpada tomada floco sino engrenagem voltar energia histórico wifi aviso casa grade ar-vento mais menos
# certo, xis, câmera, relógio, sol, lua, nuvem, nuvem-sol, chuva, névoa, raio, cadeado, seta, olho, mudo
ICONES="0xF0EB,0xF1E6,0xF2DC,0xF0F3,0xF013,0xF053,0xF011,0xF1DA,0xF1EB,0xF071,0xF015,0xF00A,0xF72E,0xF067,0xF068,0xF00C,0xF00D,0xF030,0xF017,0xF185,0xF186,0xF0C2,0xF6C4,0xF73D,0xF75F,0xF0E7,0xF023,0xF054,0xF06E,0xF1F6,0xF111,0xF2C9"
for t in 28 44; do conv --size $t --font "$D/fa.woff" -r "$ICONES" -o "$O/icones_$t.c"; done
ls -l "$O"
