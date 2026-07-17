#!/bin/bash


echo "Inicio prueba Planificación Mediano Plazo con htop para detectar espera activa:"

# Kernel Memory
xterm -title "MEMORIA" -bg black -fg yellow -hold -e "bash -c 'cd ./kernel_memory && ./bin/kernel_memory config/kernel_memory_MP.config; exec bash'" &
sleep 2

# Swap
xterm -title "SWAP" -bg black -fg green -hold -e "bash -c 'cd ./swap && ./bin/swap config/swap.config; exec bash'" &
sleep 2

# Memory Sticks
xterm -title "MEMORY STICK 1 (16)" -bg black -fg white -hold -e "bash -c 'cd ./memory_stick && ./bin/memory_stick config/memory_stick1.config 16; exec bash'" &
sleep 1
xterm -title "MEMORY STICK 2 (16)" -bg black -fg white -hold -e "bash -c 'cd ./memory_stick && ./bin/memory_stick config/memory_stick2.config 16; exec bash'" &
sleep 1
xterm -title "MEMORY STICK 3 (32)" -bg black -fg white -hold -e "bash -c 'cd ./memory_stick && ./bin/memory_stick config/memory_stick3.config 32; exec bash'" &
sleep 1
xterm -title "MEMORY STICK 4 (64)" -bg black -fg white -hold -e "bash -c 'cd ./memory_stick && ./bin/memory_stick config/memory_stick4.config 64; exec bash'" &
sleep 1

# Kernel Scheduler
xterm -title "KERNEL SCHEDULER" -bg black -fg magenta -hold -e "bash -c 'cd ./kernel_scheduler && ./bin/kernel_scheduler config/kernel_scheduler_MP.config PMP.prc; exec bash'" &
sleep 3

# IO
xterm -title "IO SLEEP" -bg black -fg white -hold -e "bash -c 'cd ./io && ./bin/io config/io.config SLEEP; exec bash'" &
sleep 1
xterm -title "IO STDIN" -bg black -fg white -hold -e "bash -c 'cd ./io && ./bin/io config/io.config STDIN; exec bash'" &
sleep 1
xterm -title "IO STDOUT" -bg black -fg white -hold -e "bash -c 'cd ./io && ./bin/io config/io.config STDOUT; exec bash'" &
sleep 2

# CPUs
xterm -title "CPU 1" -bg black -fg cyan -hold -e "bash -c 'cd ./cpu && ./bin/cpu config/cpu.config 1; exec bash'" &
sleep 1

xterm -title "CPU 2" -bg black -fg cyan -hold -e "bash -c 'cd ./cpu && ./bin/cpu config/cpu.config 2; exec bash'" &
sleep 1

xterm -title "CPU 3" -bg black -fg cyan -hold -e "bash -c 'cd ./cpu && ./bin/cpu config/cpu.config 3; exec bash'" &
sleep 1

xterm -title "CPU 4" -bg black -fg cyan -hold -e "bash -c 'cd ./cpu && ./bin/cpu config/cpu.config 4; exec bash'" &
sleep 1

echo "Todos los modulos levantados."

