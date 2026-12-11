# Manual de la consola DibujitOS

## Arrancar

Consulta el [manual de instalación](instalacion.md) para preparar el entorno. Desde la raíz del repositorio ejecuta `nix develop --command make run SMP=4 SWAP=1`.

Después de la imagen de arranque, escribe los comandos en el prompt `dibujitos>`. Usa una terminal UTF-8 con al menos 78 columnas para ver la imagen completa.

## Descubrir comandos

- `help` agrupa los comandos por categoría.
- `man sched`, `help sched` y `sched --help` muestran la misma ayuda. `-h` también funciona.
- **Tab** completa el nombre de un comando, una opción como `--help` o un subcomando. Cuando hay varias coincidencias, la consola las lista y conserva lo escrito. Por ejemplo, escribe `de`, pulsa Tab, escribe `rec` y vuelve a pulsar Tab para obtener `deadlock recover`.

En la sintaxis, `[opcional]` representa un argumento que puedes omitir y `<requerido>` uno que debes escribir. La barra vertical indica alternativas.

## Sistema

| Comando | Qué muestra o hace |
|---|---|
| `sysinfo` | Identificación de DibujitOS, CPU y memoria. |
| `dmesg` | Resumen del arranque y estado del scheduler. |
| `cpuinfo` | Número de CPU activas y ticks por CPU. |
| `shutdown` | Cierra QEMU. |
| `reboot` | Solicita un reinicio. Si QEMU se inició con `-no-reboot`, cierra la VM. |

## Procesos y CPU

| Comando | Qué muestra o hace |
|---|---|
| `ps`, `threads` | PID, TID, CPU, estado, ticks, espera, respuesta y retorno. |
| `spawn [short \| long]` | Crea una tarea y muestra su TID. `short` usa tres ticks con prioridad 2. `long`, la opción por defecto, usa doce ticks con prioridad 1. |
| `sched [rr \| fcfs \| priority \| sjf]` | Sin opción muestra la política activa. `rr` usa un quantum de cinco ticks, `fcfs` sigue el orden de llegada, `priority` eleva la prioridad con la espera y `sjf` elige la ráfaga lista más corta. |
| `bench` | Prueba workers simultáneos, expropiación RR y orden FCFS. |
| `schedbench` | Compara espera, respuesta y retorno para la misma carga bajo las cuatro políticas. |
| `top` | Refresca CPU, memoria y procesos. Pulsa una tecla para volver a la consola. |

## Memoria

| Comando | Qué muestra o hace |
|---|---|
| `meminfo`, `pages` | Marcos totales, marcos libres y fallos de página. |
| `memtest` | Prueba el heap y la recuperación de un fallo de página. |
| `segtest` | Verifica traducción de segmentos lógicos, permiso de escritura, límite y mapeos independientes. |
| `userfault` | Provoca una excepción de instrucción inválida en Ring 3 y comprueba el retorno a la shell. |
| `ring3` | Ejecuta un programa de prueba en modo usuario y verifica sus llamadas. |
| `swapstat` | Contadores de páginas cargadas y expulsadas. |
| `swapbench` | Compara Clock y FIFO con una secuencia lineal y otra con localidad. Usa el mismo disco que swaptest. |
| `swaptest` | Prueba Clock y escrituras y lecturas en un disco IDE de laboratorio. `make run SWAP=1` conecta ese disco. |

## Archivos

| Comando | Qué muestra o hace |
|---|---|
| `pwd` | Directorio actual. |
| `ls [ruta]` | Lista un directorio. Usa el directorio actual por defecto. |
| `cd [ruta]` | Cambia de directorio. Sin ruta vuelve a `/`. |
| `mkdir <ruta>` | Crea un directorio. |
| `touch <ruta>` | Crea un archivo vacío si todavía no existe. |
| `write <ruta> <texto>` | Guarda el texto desde el primer espacio después de la ruta, reemplazando el contenido previo. |
| `stat <ruta>` | Muestra tipo, tamaño de archivos regulares y condición de solo lectura de una entrada virtual. |
| `cat <ruta>` | Imprime el contenido del archivo. |
| `rm <ruta>` | Borra un archivo o un directorio vacío. |

RAMFS es volátil. Prueba `mkdir /demo`, `write /demo/saludo hola desde DibujitOS` y `cat /demo/saludo`. Las entradas `/proc/cpuinfo`, `/proc/meminfo` y `/proc/processes` están disponibles en modo de lectura.

## Sincronización

| Comando | Qué muestra o hace |
|---|---|
| `sync demo` | Ejecuta la prueba de mutex y el escenario productor-consumidor con semáforos. |
| `deadlock demo` | Genera un interbloqueo en el laboratorio y muestra las aristas. |
| `deadlock scan` | Inspecciona el grafo de espera. |
| `deadlock recover` | Cancela cooperativamente una víctima del laboratorio. |
| `deadlock order` | Comprueba que se rechaza un orden inválido de adquisición. |
