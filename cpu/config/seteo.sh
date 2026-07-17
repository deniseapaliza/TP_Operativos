echo
echo "===== Configuración CPU ====="
echo

read -p "Ingrese nueva IP_SCHEDULER: " IP_SCHEDULER
read -p "Ingrese nueva IP_KERNEL_MEMORY: " IP_KERNEL_MEMORY
read -p "Ingrese nueva IP_MEMORY_STICK: " IP_MEMORY_STICK

grep -RiIl 'IP_SCHEDULER=' . | xargs sed -i "s|^IP_SCHEDULER=.*|IP_SCHEDULER=$IP_SCHEDULER|"

grep -RiIl 'IP_KERNEL_MEMORY=' . | xargs sed -i "s|^IP_KERNEL_MEMORY=.*|IP_KERNEL_MEMORY=$IP_KERNEL_MEMORY|"

grep -RiIl 'IP_MEMORY_STICK=' . | xargs sed -i "s|^IP_MEMORY_STICK=.*|IP_MEMORY_STICK=$IP_MEMORY_STICK|"

echo
echo "CPU actualizada correctamente."