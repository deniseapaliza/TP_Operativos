#!/bin/bash
cd "$(dirname "$0")/.."

echo "levantando los modulos..."


xterm -hold -e "./kernel_memory/bin/kernel_memory kernel_memory/src/kernel_memory.config" &
sleep 1

xterm -hold -e "./memory_stick/bin/memory_stick memory_stick/src/memory_stick.config 64" &
sleep 1

xterm -hold -e "./kernel_scheduler/bin/kernel_scheduler kernel_scheduler/src/kernel_scheduler.config procesoProbarSticks.iss" &
sleep 1

xterm -hold -e "./io/bin/io io/src/io.config SLEEP" &
sleep 1

xterm -hold -e "./cpu/bin/cpu cpu/src/cpu.config 1" &

echo "todo prendido, espero diez segundos para que cpu este dormida y ahi le conecto un stick"
sleep 10

echo "conectando al segundo memory stick..."
xterm -hold -e "./memory_stick/bin/memory_stick memory_stick/src/memory_stick2.config 64" &

echo "proceso terminado."