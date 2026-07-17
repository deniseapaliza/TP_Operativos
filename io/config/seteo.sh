#!/bin/bash

echo
echo "===== Configuración IO ====="
echo

read -p "Ingrese nueva IP_SCHEDULER: " IP_SCHEDULER

grep -RiIl 'IP_SCHEDULER=' . | xargs sed -i "s|^IP_SCHEDULER=.*|IP_SCHEDULER=$IP_SCHEDULER|"

echo
echo "IO actualizado correctamente."