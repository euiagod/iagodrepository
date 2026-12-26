#!/usr/bin/env bash
# Baixa, com versão e soma fixas, o que os testes e o simulador usam.
# O firmware baixa os seus componentes sozinho (idf_component.yml).
set -euo pipefail
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
D="${CASA_DEPS:-$RAIZ/.deps}"
mkdir -p "$D"; cd "$D"
pegar() { # nome url sha256
  if [ ! -f "$1" ] || ! echo "$3  $1" | sha256sum -c --quiet 2>/dev/null; then
    echo "baixando $1"; curl -fsSL --retry 3 -o "$1.tmp" "$2"
    echo "$3  $1.tmp" | sha256sum -c --quiet || { echo "soma errada: $1" >&2; exit 1; }
    mv "$1.tmp" "$1"
  fi
}
pegar ArduinoJson.h "https://github.com/bblanchon/ArduinoJson/releases/download/v7.4.3/ArduinoJson-v7.4.3.h" ab5fbb8268b846b5f4bc5a5fee11bb2c96f7b8b846f5bef6540afb6a9cc76a5b
pegar doctest.h "https://raw.githubusercontent.com/doctest/doctest/v2.5.3/doctest/doctest.h" cfd518a3ef90f67e1f3ba514df23fb3627437de1a2feeba78cf5062a40021421
pegar mbedtls.tar.bz2 "https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.5/mbedtls-3.6.5.tar.bz2" 4a11f1777bb95bf4ad96721cac945a26e04bf19f57d905f241fe77ebeddf46d8
pegar lvgl.zip "https://components-file.espressif.com/components/lvgl/lvgl/9.6.1/lvgl__lvgl-v9.6.1.zip" 1340df19afcf3f8e939730b249026cf96aa59b8342af5c4d8cc17ac8a1748a8f
[ -d mbedtls-3.6.5/library ] || tar xjf mbedtls.tar.bz2
[ -f lvgl/lvgl.h ] || { rm -rf lvgl; mkdir lvgl; python3 -m zipfile -e lvgl.zip lvgl; }
echo "dependências prontas em $D"
