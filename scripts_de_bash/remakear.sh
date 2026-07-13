#!/bin/bash
cd "$(dirname "$0")/.."
MODULOS=("utils" "kernel_memory" "memory_stick" "kernel_scheduler" "io" "cpu" "swap")
echo "haciendo make clean y make..."
for modulo in "${MODULOS[@]}"; do
    echo "_______________________________________________________"
    echo "modulo: $modulo"
    cd $modulo
    make clean
    make
    cd ..
done
echo "listo el pollo"