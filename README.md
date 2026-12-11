# DibujitOS

Sistema operativo educativo x86-64 de la UNSA. Incluye una consola serie, planificación de hilos en varias CPU, paginación con swap, un sistema de archivos en memoria y un laboratorio de sincronización e interbloqueos.

## Compilar y arrancar

Desde Linux x86-64 con Nix y soporte para flakes habilitado, ejecuta en la raíz del repositorio:

```sh
nix develop
make iso
make run SMP=4 RAM=256M SWAP=1
```

`make iso` genera `build/dibujitos.iso`. QEMU abre la consola serie en la terminal. Cuando aparezca el prompt `dibujitos>`, ejecuta `help`. El argumento `SWAP=1` conecta el disco IDE que necesita `swaptest`. Usa `shutdown` para cerrar la máquina virtual.

## Pruebas

```sh
make lint test-host test test-uefi test-monitor
```

`make test` comprueba la consola y los subsistemas en QEMU con 1, 2 y 4 vCPU. Los registros y los CSV de CPU y paginación se guardan en `build/evidence/`.

## Monitor de telemetría

Ejecuta `make monitor-build` para compilar el panel. Luego ejecuta `make run SMP=4 MONITOR=1` y `make monitor` en terminales separadas dentro del entorno Nix. Abre `http://127.0.0.1:8000` y usa `bench` o `deadlock demo` en la consola para generar eventos.

## Documentación

- [Arquitectura implementada](docs/arquitectura/implementacion.md) y [diagramas editables](diagramas/README.md).
- [Instalación en Linux y Windows](docs/instalacion.md) y [manual de la consola](docs/manual.md).
- [Informe técnico](docs/informe-tecnico.md) y [presentación de sustentación](docs/presentacion.html).
- [Matriz de verificación y demostración](docs/verificacion.md).
- [Componentes externos y licencias](THIRD_PARTY.md).

## Entrega académica

La [carpeta de entrega](entrega/README.md) contiene los Word finales, la presentación, la ISO y las evidencias de ejecución. Los resultados de una nueva compilación quedan en `build/`.
