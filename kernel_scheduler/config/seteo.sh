#!/bin/bash

echo
echo "===== Configuración Kernel Scheduler ====="
echo

read -p "Ingresar nueva IP_ESCUCHA: " IP_ESCUCHA
read -p "Ingresar nueva IP_KERNEL_MEMORY: " IP_KERNEL_MEMORY

grep -RiIl 'IP_ESCUCHA=' . | xargs sed -i "s|^IP_ESCUCHA=.*|IP_ESCUCHA=$IP_ESCUCHA|"
grep -RiIl 'IP_KERNEL_MEMORY=' . | xargs sed -i "s|^IP_KERNEL_MEMORY=.*|IP_KERNEL_MEMORY=$IP_KERNEL_MEMORY|"

echo
echo "Kernel actualizado correctamente."