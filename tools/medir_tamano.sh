#!/bin/bash
# medir_tamano.sh - compila el codigo generado de un juego con devkitARM
# (opciones de la 3DS) y muestra cuanto ocupa.
#
# Uso (en la terminal MSYS2 de devkitPro):
#   ./tools/medir_tamano.sh <carpeta del juego> [Os|O2]
#
# Ejemplo:
#   ./tools/medir_tamano.sh /c/Users/Usuario/Documents/recomp/MegaManZeroRecomp Os

set -e

GAME="$1"
OPT="${2:-Os}"

if [ -z "$GAME" ] || [ ! -d "$GAME/generated" ]; then
    echo "Uso: $0 <carpeta del juego> [Os|O2]"
    echo "La carpeta debe tener una subcarpeta generated/."
    exit 1
fi
if [ -z "$DEVKITARM" ]; then
    echo "No se encontro DEVKITARM. Usa la terminal MSYS2 de devkitPro."
    exit 1
fi

GBR="$GAME/gbarecomp"
OUT="build_tamano/$OPT"
CXX="$DEVKITARM/bin/arm-none-eabi-g++"
SIZE="$DEVKITARM/bin/arm-none-eabi-size"
JOBS=$(nproc 2>/dev/null || echo 4)

FLAGS="-std=gnu++20 -$OPT -g0 -marm -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft"
FLAGS="$FLAGS -ffunction-sections -fdata-sections -D__3DS__"
FLAGS="$FLAGS -I$GBR/src -I$GBR/src/armv4t -I$GBR/src/gba -I$GBR/src/debug -I$GBR/src/runtime -I$GAME/generated"

mkdir -p "$OUT"
FILES=$(ls "$GAME"/generated/recompiled_*.cpp "$GAME"/generated/dispatch_table.cpp)
COUNT=$(echo "$FILES" | wc -l)

echo "Compilando $COUNT archivos con -$OPT usando $JOBS nucleos."
echo "Puede tardar bastante (son archivos de ~8 MB cada uno)..."
START=$(date +%s)

export CXX FLAGS OUT
echo "$FILES" | xargs -P "$JOBS" -I{} sh -c '
    f="{}"; o="$OUT/$(basename "$f" .cpp).o"
    if $CXX $FLAGS -c "$f" -o "$o" 2> "$o.log"; then
        echo "  ok   $(basename "$f")"
    else
        echo "  FALLO $(basename "$f") (ver $o.log)"
    fi'

END=$(date +%s)
echo
echo "Tiempo: $((END - START)) s"
echo
echo "Tamano por archivo (text = codigo, data = datos, bss = datos en cero):"
$SIZE -t "$OUT"/*.o
echo
$SIZE -t "$OUT"/*.o | tail -1 | awk '{printf "TOTAL: codigo+datos = %.1f MB\n", ($1+$2)/1048576}'
