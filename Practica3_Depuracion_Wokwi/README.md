# Práctica 3 — Depuración con Wokwi y GDB

Proyecto `debug_wokwi`. **El programa tiene un error a propósito**: no lo corrija antes de la sesión.

- `wokwi.toml` abre el servidor GDB de Wokwi en el puerto 3333.
- `.vscode/launch.json` ya trae la configuración **Wokwi GDB** (sección 2.4 de la guía). Si PlatformIO
  la borra al regenerar el archivo, vuelva a pegarla.

El GDB para Xtensa lo descarga PlatformIO en el primer ✓ **Build**, gracias a la línea
`platform_packages = espressif/tool-xtensa-esp-elf-gdb @ ~11.2.0` de `platformio.ini`. Queda en
`~/.platformio/packages/tool-xtensa-esp-elf-gdb/bin/`, la ruta que usa `launch.json`.

Si VS Code dice `miDebuggerPath is invalid` aunque el GDB esté instalado, busque
`xtensa-esp32-elf-gdb.exe` en `%USERPROFILE%\.platformio\packages`, copie su ruta (Ctrl+Shift+C) y péguela
en `miDebuggerPath` cambiando `\` por `/`. Si el archivo no está, revise la cuarentena del antivirus.
En macOS o Linux, quite `.exe` al final de `miDebuggerPath`.

Orden: ✓ Build → simulador corriendo y visible → Run and Debug → **Wokwi GDB** → F5.
