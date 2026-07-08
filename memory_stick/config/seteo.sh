#!/bin/bash

echo
echo "===== Configuración Memory Stick ====="
echo

read -p "Ingrese nueva IP_KERNEL_MEMORY: " IP_KERNEL_MEMORY
read -p "Ingrese nueva IP_ESCUCHA: " IP_ESCUCHA

grep -RiIl 'IP_KERNEL_MEMORY=' . | xargs sed -i "s|^IP_KERNEL_MEMORY=.*|IP_KERNEL_MEMORY=$IP_KERNEL_MEMORY|"

grep -RiIl 'IP_ESCUCHA=' . | xargs sed -i "s|^IP_ESCUCHA=.*|IP_ESCUCHA=$IP_ESCUCHA|"

echo
echo "Memory Stick actualizado correctamente."