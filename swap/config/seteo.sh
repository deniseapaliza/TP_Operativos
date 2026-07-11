#!/bin/bash

echo
echo "===== Configuración SWAP ====="
echo

read -p "Ingrese nueva IP_KERNEL_MEMORY: " IP_KERNEL_MEMORY

grep -RiIl 'IP_KERNEL_MEMORY=' . | xargs sed -i "s|^IP_KERNEL_MEMORY=.*|IP_KERNEL_MEMORY=$IP_KERNEL_MEMORY|"

echo
echo "SWAP actualizado correctamente."