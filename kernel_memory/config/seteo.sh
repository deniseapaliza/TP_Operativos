echo
echo "===== Configuración Kernel Memory ====="
echo

read -p "Ingrese nueva IP_ESCUCHA: " IP_ESCUCHA

grep -RiIl 'IP_ESCUCHA=' . | xargs sed -i "s|^IP_ESCUCHA=.*|IP_ESCUCHA=$IP_ESCUCHA|"

echo
echo "Kernel Memory actualizado correctamente."