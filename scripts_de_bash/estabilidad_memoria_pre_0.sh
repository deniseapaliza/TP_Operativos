#!/bin/bash


echo "inicio prueba de estabilidad de memoria_pre_ 0 con VALGRIND:"



# Kernel Memory
xterm -e "bash -c 'cd kernel_memory && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_memory.txt ./bin/kernel_memory config/kernel_memory.config; exec bash'" &
sleep 5

# SWAP (¡Antes de los sticks!)
xterm -e "bash -c 'cd swap && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_swap.txt ./bin/swap config/swap.config; exec bash'" &
sleep 2

# Memory Stick
xterm -e "bash -c 'cd memory_stick && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_stick1.txt ./bin/memory_stick config/memory_stick.config 256; exec bash'" &
sleep 2

# Kernel Scheduler
xterm -e "bash -c 'cd kernel_scheduler && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_scheduler.txt ./bin/kernel_scheduler config/kernel_scheduler.config MEMORIA_PRE_0.prc; exec bash'" &
sleep 5

# Interfaces
xterm -e "bash -c 'cd io && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_io_sleep.txt ./bin/io config/io.config SLEEP; exec bash'" &
xterm -e "bash -c 'cd io && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_io_stdin.txt ./bin/io config/io.config STDIN; exec bash'" &
xterm -e "bash -c 'cd io && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_io_stdout.txt ./bin/io config/io.config STDOUT; exec bash'" &
sleep 2

# CPU
xterm -e "bash -c 'cd cpu && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_cpu.txt ./bin/cpu config/cpu.config 1; exec bash'" &

echo "todos los modulos arrancados."