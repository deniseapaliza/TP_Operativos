#!/bin/bash

echo "Inicio prueba MEMORIA con VALGRIND:"

mkdir -p ../reportes_de_valgrind

# Kernel Memory
xterm -title "MEMORIA" -bg black -fg yellow -hold -e "bash -c 'cd ./kernel_memory && valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=../reportes_de_valgrind/reporte_memory.txt ./bin/kernel_memory config/kernel_memory_MEM.config; exec bash'" &
sleep 2

# Swap
xterm -title "SWAP" -bg black -fg green -hold -e "bash -c 'cd ./swap && valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=../reportes_de_valgrind/reporte_swap.txt ./bin/swap config/swap.config; exec bash'" &
sleep 2

# Memory Sticks (16 + 32 + 64 + 128)
xterm -title "MEMORY STICK 1 (16)" -bg black -fg white -hold -e "bash -c 'cd ./memory_stick && valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=../reportes_de_valgrind/reporte_stick1.txt ./bin/memory_stick config/memory_stick.config 16; exec bash'" &
sleep 1
xterm -title "MEMORY STICK 2 (32)" -bg black -fg white -hold -e "bash -c 'cd ./memory_stick && valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=../reportes_de_valgrind/reporte_stick2.txt ./bin/memory_stick config/memory_stick2.config 32; exec bash'" &
sleep 1
xterm -title "MEMORY STICK 3 (64)" -bg black -fg white -hold -e "bash -c 'cd ./memory_stick && valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=../reportes_de_valgrind/reporte_stick3.txt ./bin/memory_stick config/memory_stick3.config 64; exec bash'" &
sleep 1
xterm -title "MEMORY STICK 4 (128)" -bg black -fg white -hold -e "bash -c 'cd ./memory_stick && valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=../reportes_de_valgrind/reporte_stick4.txt ./bin/memory_stick config/memory_stick4.config 128; exec bash'" &
sleep 2

# Kernel Scheduler
xterm -title "KERNEL SCHEDULER" -bg black -fg magenta -hold -e "bash -c 'cd ./kernel_scheduler && valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=../reportes_de_valgrind/reporte_scheduler.txt ./bin/kernel_scheduler config/kernel_scheduler_MEM.config PLANI_MEM.prc; exec bash'" &
sleep 3

# IO
xterm -title "IO SLEEP" -bg black -fg white -hold -e "bash -c 'cd ./io && valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=../reportes_de_valgrind/reporte_io_sleep.txt ./bin/io config/io.config SLEEP; exec bash'" &
sleep 1
xterm -title "IO STDIN" -bg black -fg white -hold -e "bash -c 'cd ./io && valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=../reportes_de_valgrind/reporte_io_stdin.txt ./bin/io config/io.config STDIN; exec bash'" &
sleep 1
xterm -title "IO STDOUT" -bg black -fg white -hold -e "bash -c 'cd ./io && valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=../reportes_de_valgrind/reporte_io_stdout.txt ./bin/io config/io.config STDOUT; exec bash'" &
sleep 2

# CPU
xterm -title "CPU" -bg black -fg cyan -hold -e "bash -c 'cd ./cpu && valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --log-file=../reportes_de_valgrind/reporte_cpu.txt ./bin/cpu config/cpu.config 1; exec bash'" &
sleep 2

echo "Todos los modulos levantados. (MEM - BEST)"
echo "Una vez finalizado, cambiar ALLOCATION_STRATEGY a WORST en kernel_memory_MEM.config y repetir."