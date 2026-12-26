#!/usr/bin/env bash
# Roda tudo: testes do núcleo, firmware, simulador e aceitação pela tela.
#   ./verificar.sh                 tudo
#   ./verificar.sh --sem-firmware  sem o ESP-IDF
#   ./verificar.sh --cifrado       compila também a versão com NVS cifrada
# Variáveis: PIO (comando do PlatformIO), EMSDK (pasta do emsdk), CASA_DEPS.
set -uo pipefail
cd "$(dirname "$0")"
FIRMWARE=1; CIFRADO=0
for a in "$@"; do case $a in --sem-firmware) FIRMWARE=0;; --cifrado) CIFRADO=1;; *) echo "opção desconhecida: $a" >&2; exit 2;; esac; done
PIO="${PIO:-pio}"; R=build/registros; mkdir -p "$R"
if ! command -v emcc >/dev/null && [ -n "${EMSDK:-}" ]; then source "$EMSDK/emsdk_env.sh" >/dev/null 2>&1; fi
falta() { echo "falta: $1" >&2; exit 2; }
for c in cmake ninja node python3; do command -v $c >/dev/null || falta "$c"; done
command -v emcc >/dev/null || falta "Emscripten 7.0.5 (defina EMSDK)"
[ $FIRMWARE = 0 ] || command -v "$PIO" >/dev/null || falta "PlatformIO (defina PIO ou use --sem-firmware)"
export NODE_PATH="${NODE_PATH:-$(npm root -g)}"
bash ferramentas/baixar_deps.sh || exit 1

nucleo() { cmake -S firmware/teste -B build/teste -G Ninja && ninja -j2 -C build/teste && ./build/teste/testes; }
simulador() { emcmake cmake -S simulador -B build/wasm -G Ninja && ninja -j2 -C build/wasm; }
firmware() {  # tocar no CMakeLists faz o ESP-IDF enxergar arquivos novos
  touch firmware/CMakeLists.txt
  "$PIO" run -d firmware -e painel -j 2 && { [ $CIFRADO = 0 ] || "$PIO" run -d firmware -e painel_cifrado -j 2; }
}
declare -A P; ERROS=0
inicio() { "$1" >"$R/$1.log" 2>&1 & P[$1]=$!; }
fim() { if wait "${P[$1]}"; then echo "ok     $1"; else echo "FALHOU $1  (veja $R/$1.log)"; tail -15 "$R/$1.log"; ERROS=1; fi; }
inicio nucleo; inicio simulador; [ $FIRMWARE = 0 ] || inicio firmware
fim nucleo; grep -E "test cases|assertions" "$R/nucleo.log"
fim simulador
if [ $ERROS = 0 ]; then
  aceitacao() { node --test --test-reporter=spec simulador/teste/*.test.js; }
  inicio aceitacao; fim aceitacao; grep -E "^ℹ (pass|fail)" "$R/aceitacao.log"
fi
if [ $FIRMWARE = 1 ]; then fim firmware; grep -E "RAM:|Flash:" "$R/firmware.log"; fi
[ $ERROS = 0 ] && echo "TUDO CERTO. Imagens das telas: simulador/capturas/" || echo "HOUVE FALHA"
exit $ERROS
