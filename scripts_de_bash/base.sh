#!/bin/bash

echo "Inicio prueba BASE con htop para detectar espera activa:"

# Kernel Memory
xterm -title "MEMORIA" -bg black -fg yellow -hold -e "bash -c 'cd ./kernel_memory && ./bin/kernel_memory config/kernel_memory_BASE.config; exec bash'" &
sleep 2

# Swap
xterm -title "SWAP" -bg black -fg green -hold -e "bash -c 'cd ./swap && ./bin/swap config/swap.config; exec bash'" &
sleep 2

# Memory Stick (1 de 256)
xterm -title "MEMORY STICK 1 (256)" -bg black -fg white -hold -e "bash -c 'cd ./memory_stick && ./bin/memory_stick config/memory_stick.config 256; exec bash'" &
sleep 2

# Kernel Scheduler
xterm -title "KERNEL SCHEDULER" -bg black -fg magenta -hold -e "bash -c 'cd ./kernel_scheduler && ./bin/kernel_scheduler config/kernel_scheduler_BASE.config PLANI_PRE_0.prc; exec bash'" &
sleep 3

# IO
xterm -title "IO SLEEP" -bg black -fg white -hold -e "bash -c 'cd ./io && ./bin/io config/io.config SLEEP; exec bash'" &
sleep 1
xterm -title "IO STDIN" -bg black -fg white -hold -e "bash -c 'cd ./io && ./bin/io config/io.config STDIN; exec bash'" &
sleep 1
xterm -title "IO STDOUT" -bg black -fg white -hold -e "bash -c 'cd ./io && ./bin/io config/io.config STDOUT; exec bash'" &
sleep 2

# CPU
xterm -title "CPU 1" -bg black -fg cyan -hold -e "bash -c 'cd ./cpu && ./bin/cpu config/cpu.config 1; exec bash'" &
sleep 2

echo "Todos los modulos levantados (BASE - PLANI_PRE_0)."
