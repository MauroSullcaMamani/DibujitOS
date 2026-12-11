# Verificación de DibujitOS

Ejecuta `make test` en el entorno Nix para correr la matriz de QEMU con 1, 2 y 4 vCPU y 256 MiB. `make test-monitor` verifica el recorrido de la telemetría desde COM2 hasta el WebSocket. `make test-uefi` repite la prueba integral con dos vCPU y EDK II. Si QEMU está instalado fuera de Nix, puedes indicar el directorio de firmware con `QEMU_FIRMWARE_DIR`. Las pruebas escriben en `build/evidence/`. El objetivo `test` extrae `cpu.csv` y `swap.csv` de las corridas aprobadas. `make test-host` ejecuta las regresiones del VFS sin QEMU.

| ID | Prueba en el invitado | Indicador del log |
|---|---|---|
| R1 | Arrancar la misma ISO con 1, 2 y 4 vCPU | `BOOT limine`, `READY` y `CPU online=N` |
| R2 | Ejecutar comandos válidos y uno desconocido | Menú `help` y `comando desconocido` |
| R3 | Crear una tarea y consultar el PCB/TCB | TID positivo y tabla `ps` |
| R4 | Carga RR y dos trabajos FCFS en CPU 0 | `RR preempt PASS` y `PASS FCFS order=1,1,2,2` |
| R5 | Cuatro workers bajo un PCB y productor-consumidor | `mutex total=800 productor-consumidor=128` |
| R6 | Coalescencia, acceso a marco bajo demanda y prueba de integridad | `PAGE FAULT CR2=` y `PASS memory` |
| R7 | Entrada COM1 y timer LAPIC | Eco y ticks por CPU |
| R8 | Crear, escribir, leer, borrar y resolver ruta inválida | `mensaje-r8` y `error 2` |
| R9 | Ciclo en dos mutex y cancelación cooperativa | Aristas recíprocas, `ciclo detectado` y `PASS deadlock recover` |

La matriz también comprueba segmentos lógicos, marcos independientes, el manejo de una instrucción inválida de usuario y el rechazo de un puntero de kernel. `swapbench` aplica Clock y FIFO sobre el mismo presupuesto de marcos. `schedbench` repite la misma carga de tres tareas en las cuatro políticas. La suite de una vCPU comprueba que las cuatro políticas dejan progresar a un worker mientras la consola espera entrada. `monitor-websocket.ndjson` registra los eventos que recibe el monitor.

## Demostración en clase

1. Arrancar con `make run SMP=4 SWAP=1 MONITOR=1`. Consultar `cpuinfo` y `meminfo`.
2. Ejecutar `spawn`, `ps`, `schedbench` y `sync demo`. Anotar espera, respuesta y retorno.
3. Ejecutar `segtest`, `memtest`, `userfault`, `ring3` y `swapbench`. Crear `/prueba`, escribir un archivo, inspeccionarlo con `stat`, leerlo y borrarlo.
4. Ejecutar `deadlock demo` y `deadlock scan`. Mostrar las aristas en la consola y, si está abierto, en el monitor. Ejecutar `deadlock recover`.
