#!/bin/bash


echo "Inicio prueba HERENCIA DE PRIORIDADES con 5 CPUs y VALGRIND:"


#Kernel Memory
xterm -title "MEMORIA" -bg black -fg green -hold -e "bash -c 'cd ./kernel_memory && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_memory.txt ./bin/kernel_memory config/kernel_memory_HP.config; exec bash'" &
sleep 2


#Swap
xterm -title "SWAP" -bg black -fg green -hold -e "bash -c 'cd ./swap && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_swap.txt ./bin/swap config/swap.config; exec bash'" &
sleep 2


#Memory Sticks
xterm -title "MEMORY STICK 1" -bg black -fg white -hold -e "bash -c 'cd ./memory_stick && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_stick1.txt ./bin/memory_stick config/memory_stick1.config 16; exec bash'" &
sleep 1

xterm -title "MEMORY STICK 2" -bg black -fg white -hold -e "bash -c 'cd ./memory_stick && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_stick2.txt ./bin/memory_stick config/memory_stick2.config 16; exec bash'" &
sleep 2


#Kernel Scheduler
xterm -title "KERNEL SCHEDULER" -bg black -fg magenta -hold -e "bash -c 'cd ./kernel_scheduler && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_scheduler.txt ./bin/kernel_scheduler config/kernel_scheduler_HP.config PHP.prc; exec bash'" &
sleep 3


#IO
xterm -title "IO SLEEP" -bg black -fg white -hold -e "bash -c 'cd ./io && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_io_sleep.txt ./bin/io config/io.config SLEEP; exec bash'" &
sleep 1

xterm -title "IO STDIN" -bg black -fg white -hold -e "bash -c 'cd ./io && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_io_stdin.txt ./bin/io config/io.config STDIN; exec bash'" &
sleep 1

xterm -title "IO STDOUT" -bg black -fg white -hold -e "bash -c 'cd ./io && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_io_stdout.txt ./bin/io config/io.config STDOUT; exec bash'" &
sleep 2


#CPU
echo "Levantando CPU 1..."
xterm -title "CPU 1" -bg black -fg cyan -hold -e "bash -c 'cd ./cpu && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_cpu1.txt ./bin/cpu config/cpu.config 1; exec bash'" &
sleep 1

echo "Levantando CPU 2..."
xterm -title "CPU 2" -bg black -fg cyan -hold -e "bash -c 'cd ./cpu && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_cpu2.txt ./bin/cpu config/cpu.config 2; exec bash'" &
sleep 1

echo "Levantando CPU 3..."
xterm -title "CPU 3" -bg black -fg cyan -hold -e "bash -c 'cd ./cpu && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_cpu3.txt ./bin/cpu config/cpu.config 3; exec bash'" &
sleep 1

echo "Levantando CPU 4..."
xterm -title "CPU 4" -bg black -fg cyan -hold -e "bash -c 'cd ./cpu && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_cpu4.txt ./bin/cpu config/cpu.config 4; exec bash'" &
sleep 1

echo "Levantando CPU 5..."
xterm -title "CPU 5" -bg black -fg cyan -hold -e "bash -c 'cd ./cpu && valgrind --leak-check=full --log-file=../reportes_de_valgrind/reporte_cpu5.txt ./bin/cpu config/cpu.config 5; exec bash'" &
sleep 1



echo "Todos los modulos levantados."
