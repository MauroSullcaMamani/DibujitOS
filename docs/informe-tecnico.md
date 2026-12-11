# DibujitOS — informe técnico

**Universidad Nacional de San Agustín de Arequipa**  
Escuela Profesional de Ingeniería de Sistemas · Sistemas Operativos · 2026-B  
**Integrantes** · Mauro, Emanuel, Sergio, Albert y Christian

## Resumen

DibujitOS es un sistema operativo educativo x86-64 con una shell serie y un núcleo monolítico escrito en C17 y ensamblador NASM. El invitado permite observar cambios de contexto, gestión de marcos, protección de la memoria, reemplazo de páginas y recuperación de interbloqueos. QEMU emula el equipo y Git registra la evolución del código.

## Arranque, CPU y concurrencia

Limine entrega el mapa físico, el mapeo directo y la información para iniciar las CPU secundarias. El núcleo prepara GDT, TSS, IDT y LAPIC. El temporizador se calibra con el PIT. Cada TCB conserva su pila, contexto, estado, afinidad y métricas. El PCB identifica el proceso y su raíz de paginación. La cola global está protegida por un spinlock. La shell cede tiempo de CPU mientras espera entrada.

Round Robin usa un quantum de cinco ticks. FCFS selecciona por llegada, SJF por ráfaga declarada y prioridad incluye envejecimiento. Estas tres últimas políticas conservan la CPU hasta terminar, bloquearse o cederla voluntariamente. Los workers de laboratorio cuentan los ticks durante los cuales están ejecutándose. El laboratorio de sincronización conserva el total de un contador protegido por mutex y verifica que el consumidor recibe cada elemento una sola vez. El grafo de espera permite detectar ciclos con DFS. La recuperación despierta a una víctima cooperativa que libera el recurso retenido. Se publica el grafo activo en snapshots de COM2.

## Memoria y almacenamiento

El asignador físico usa un mapa de marcos de 4 KiB. El heap divide y fusiona regiones. La paginación de cuatro niveles traduce direcciones virtuales. El laboratorio de segmentación lógica comprueba base, límite y permisos antes de obtener una dirección lineal. Luego verifica que la misma dirección se puede mapear a marcos distintos en dos raíces. La GDT plana se utiliza para privilegios y el TSS. La comprobación de rangos de lectura del demo Ring 3 reutiliza los descriptores lógicos.

El pager utiliza ocho marcos para dieciséis páginas del laboratorio. Clock consulta el bit de acceso. FIFO elige la página que lleva más tiempo residente. Solo se escriben a disco las páginas modificadas. El controlador ATA PIO realiza el acceso al disco IDE dedicado. La shell opera por COM1 y el monitor recibe NDJSON por COM2. RAMFS conserva en memoria nodos, datos y directorios. Los archivos virtuales bajo /proc entregan un snapshot al abrirse.

## Trazabilidad de requisitos

| Requisito | Componente | Evidencia que debe generar la ejecución |
|---|---|---|
| Arranque y núcleo | Limine y kernel/main.c | BOOT limine, READY y conteo de vCPU |
| Shell | user/shell.c y user/shell_help.c | Ayuda, autocompletado y error de comando desconocido |
| Procesos y PCB | kernel/sched.c y kernel/user.c | PID, TID, estados, prueba Ring 3 y aislamiento ante excepción |
| Planificación | kernel/sched.c | bench, schedbench y progreso con una vCPU |
| Hilos y sincronización | kernel/sync.c | Contador de 800 y consumo de 128 elementos |
| Memoria principal y paginación | kernel/mm.c | Coalescencia, marcos y fallo de página recuperado |
| Segmentación | kernel/user.c | Mapeo, límite, permiso y PASS segments |
| Reemplazo | kernel/swap.c y drivers/ata.c | Integridad de datos, fallos y tráfico ATA para Clock y FIFO |
| Entrada y salida | UART, LAPIC y ATA | Eco serie, ticks y contadores del pager |
| Sistema de archivos virtual | kernel/fs.c | Directorios, lectura, escritura, stat y regresiones del VFS |
| Interbloqueos | kernel/sync.c y monitor | Ciclo, recuperación, grafo vacío y repetición de la prueba |

## Experimentos

**Planificación.** Ejecutar schedbench. La carga fija tres ráfagas de 12, 3 y 7 ticks, con prioridades 1, 1 y 4, y fija la afinidad a CPU 0. Repetir con 1, 2 y 4 vCPU. Registrar espera, respuesta y retorno por tarea. Comparar el orden de selección y los promedios por política. Anotar cualquier empate y explicar cómo se resuelve.

**Reemplazo.** Ejecutar swapbench con SWAP=1. Ambos algoritmos reciben la misma inicialización, el mismo presupuesto de marcos y la misma secuencia en cada escenario. Comparar la lectura secuencial con la secuencia adicional que reutiliza una página. Registrar fallos, lecturas y escrituras del disco. La comparación de bytes valida integridad para cada corrida.

### Resultados observados

Se compiló la ISO con la cadena fijada por Nix y se ejecutó QEMU 11.1.2 con TCG y 256 MiB. Pasaron las pruebas con BIOS y 1, 2 y 4 vCPU. La misma ISO pasó la prueba con EDK II y 2 vCPU. Pasaron la regresión anfitriona del VFS, la compilación del monitor y la prueba del ciclo a través de COM2 y WebSocket.

| Política de CPU | Primera tarea | Espera media | Respuesta media | Retorno medio |
|---|---:|---:|---:|---:|
| RR | 1 | 9,33 | 4,33 | 16,67 |
| FCFS | 1 | 9,00 | 9,00 | 16,33 |
| Prioridad | 3 | 8,67 | 8,67 | 16,00 |
| SJF | 2 | 4,33 | 4,33 | 11,67 |

Las medias están en ticks y coinciden en las tres corridas de BIOS. La carga de este experimento se fija en CPU 0. SJF redujo la espera media en esta carga de ráfagas conocidas. RR permitió que la segunda tarea iniciara en el tick 5, frente al tick 12 de FCFS.

| Traza | Política | Fallos | Lecturas ATA | Escrituras ATA |
|---|---|---:|---:|---:|
| Secuencial | Clock | 32 | 16 | 16 |
| Secuencial | FIFO | 32 | 16 | 16 |
| Con localidad | Clock | 55 | 39 | 16 |
| Con localidad | FIFO | 59 | 43 | 16 |

Las tres corridas de BIOS produjeron los mismos conteos de memoria. En la traza con localidad, Clock ahorró cuatro fallos y cuatro lecturas de disco, con las mismas escrituras. En la traza secuencial empataron. Estos resultados describen las trazas ensayadas y el presupuesto de ocho marcos.

Los resultados completos quedan en [CPU por tarea](../entrega/evidencias/cpu.csv), [reemplazo](../entrega/evidencias/swap.csv) y [traza del monitor](../entrega/evidencias/monitor-websocket.ndjson). Los archivos se regeneran con las pruebas y pueden descargarse como artefactos de CI.

## Alcance y conclusiones

El invitado demuestra gestión de recursos dentro de un entorno educativo. La shell y los workers de laboratorio ejecutan en modo núcleo. Ring 3 utiliza programas incorporados y páginas de usuario acotadas. La segmentación es lógica y el intercambio está limitado al laboratorio. RAMFS es volátil y tiene límites fijos. Los cuatro experimentos de planificación y las dos trazas de memoria permiten explicar decisiones del núcleo a partir de mediciones reproducibles.

Consultar [manual](manual.md), [arquitectura](arquitectura/implementacion.md), [verificación](verificacion.md) y [presentación](presentacion.html).
