# Instalación de DibujitOS

El entorno de compilación fijado es Linux x86-64 con Nix. En Windows, se puede preparar el entorno Linux en WSL 2.

## Compilar en Linux

Con Git y Nix instalados, habilita las características `nix-command` y `flakes`. Abre una terminal en la raíz de un clon limpio y ejecuta:

```sh
nix develop
make iso
make run SMP=4 RAM=256M SWAP=1
```

En la shell invitada, ejecuta `help`. Sal con `shutdown`. El Makefile interpreta la salida 33 de `isa-debug-exit` como cierre normal. Si el invitado informa que falta el disco IDE, confirma que el comando se inició con `SWAP=1`.

## Compilar desde Windows con WSL 2

1. En PowerShell, instala una distribución Linux x86-64 con `wsl --install -d Ubuntu` si aún no tienes una. Completa el reinicio y la configuración que solicite Windows.
2. Abre **Ubuntu** e instala Git y Nix en esa distribución. Conserva el clon dentro de su sistema de archivos Linux, por ejemplo en `~/proyectos`. Así Git mantiene permisos y finales de línea apropiados para las herramientas Unix.
3. Sigue la sección de Linux desde la terminal de Ubuntu. La opción predeterminada `ACCEL=tcg` usa emulación por software.
4. Si necesitas transferir la ISO a Windows, copia `build/dibujitos.iso` desde el explorador de WSL. La entrega incluye una [ISO ya compilada](../entrega/iso/dibujitos.iso). También puede descargarse del artefacto `dibujitos-iso` de una ejecución exitosa de CI.

Para los comandos del invitado, consulta el [manual de la consola](manual.md).
