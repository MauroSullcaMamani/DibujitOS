# Arquitectura implementada

El kernel monolítico usa módulos estáticos en C17 y stubs NASM. Limine entrega HHDM, el mapa físico y los AP. La ISO es híbrida BIOS/UEFI. La matriz de referencia usa el firmware BIOS de QEMU y Limine. Una segunda prueba ejecuta la misma ISO con EDK II y dos vCPU. El cargador de contingencia `BOOT=bios` admite una CPU.

## Contratos

- El HAL configura GDT, TSS, IDT y LAPIC por CPU. El BSP calibra el timer con el PIT. El scheduler mueve la ejecución a una pila por CPU antes de publicar el frame saliente en la cola global.
- PCB agrupa TCB. Cada TCB tiene stack, estado, CPU y tiempos acumulados. RR expulsa al cumplir cinco ticks. FCFS, prioridad con aging y SJF operan sin expropiación por quantum. `spawn short` y `spawn long` producen ráfagas conocidas para el laboratorio.
- PMM asigna marcos de 4 KiB de regiones utilizables. VMM utiliza tablas de cuatro niveles. El demo Ring 3 cambia CR3 y ejecuta `int 0x80` para `write`, `yield` y `exit`. El demo usa dos páginas de usuario y afinidad a CPU 0. El laboratorio de segmentación lógica comprueba límites y permisos, y vincula una dirección lineal con dos marcos distintos en tablas independientes. La llamada write valida su rango sobre los segmentos lógicos compartidos por los programas incorporados. El núcleo termina una tarea de usuario ante una excepción ordinaria.
- El pager ofrece Clock y FIFO con ocho marcos, dieciséis direcciones y un disco IDE raw dedicado. Actúa desde el fallo no presente sobre el rango de laboratorio en CPU 0. Los contadores de disco y la comparación de 65 536 bytes se observan durante `swaptest` y se comparan por política y traza en `swapbench`.
- RAMFS limita nombres a 31 bytes, archivos a 4 KiB y handles a 16. `/proc` produce snapshots por apertura. Mutex y semáforos bloquean TCB. El detector hace DFS sobre un snapshot y despierta una víctima cooperativa de la demo.
- COM1 usa consola serial y COM2 publica eventos NDJSON en lotes con contador de descartes. Los tiempos del Gantt provienen de cambios de contexto. El grafo de espera se publica completo en cada snapshot. Las transiciones individuales siguen disponibles en el registro COM2.

## Alcance de la demostración

La entrada habitual es COM1. El laboratorio usa RAMFS volátil, la imagen QEMU `pc` y ATA PIO. Swap y Ring 3 están circunscritos a módulos de prueba. El guion se ejecuta con una sesión y un disco de laboratorio.
