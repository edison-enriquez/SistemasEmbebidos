# Diseño e Implementación de Sistemas Embebidos — Universidad del Valle

Código de las prácticas del curso, organizado por práctica. Docente: Edison Enríquez, M.Sc.
(edison.enriquez@correounivalle.edu.co) · Grupo GADYM, Escuela de Ingeniería Eléctrica y Electrónica.

Todo corre en el ESP32 **simulado con Wokwi para VS Code**: no hace falta la placa.

| Carpeta | Guía | Proyecto |
|---|---|---|
| `00_Tutorial_Wokwi_ESP-IDF` | Tutorial 1: simular un ESP32 con ESP-IDF en VS Code | `blink_wokwi` |
| `Practica2_Librerias_ESP-IDF` | Práctica 2: librerías de ESP-IDF (driver, HAL, registros) | usa `blink_wokwi` del tutorial |
| `Practica3_Depuracion_Wokwi` | Práctica 3: depuración con Wokwi y GDB | `debug_wokwi` |
| `Practica4_SystemView_FreeRTOS` | Práctica 4: conocer SystemView (FreeRTOS) | trazas `SystemView/` y `systemview_freertos_wokwi` |
| `Practica5_SystemView_Zephyr` | Práctica 5: SystemView con Zephyr | trazas y fuente en `SystemView/Zephyr` |
| `Practica6_WiFi_FreeRTOS` | Práctica 6: WiFi con FreeRTOS | `wifi_rtos_wokwi` |
| `Guias` | Conceptos de RTOS, Blink e hilos con Zephyr | `systemview_wokwi`, `blink_zephyr`, `hilos_zephyr` |

## Herramientas

- VS Code con las extensiones **PlatformIO IDE**, **Wokwi Simulator** y **C/C++** (Microsoft).
- PlatformIO: plataforma `espressif32` con ESP-IDF 6.1 (se descarga sola al compilar por primera vez).
- Wokwi pide una licencia gratuita la primera vez (**F1 → Wokwi: Request a New License**).
- SEGGER SystemView 4.10 o posterior para las prácticas 4 y 5.
- Zephyr (west y Zephyr SDK) solo para las guías complementarias de Zephyr.

## Cómo abrir un proyecto

1. **File → Open Folder** sobre la carpeta del proyecto (la que tiene `platformio.ini` o `wokwi.toml`),
   no sobre la raíz del repositorio: PlatformIO y Wokwi buscan sus archivos ahí.
2. Si VS Code muestra **Restricted Mode**, elija **Trust**.
3. Compile con ✓ **Build**, abra `diagram.json` y pulse ▶.

No se suben `.pio/`, `build/` ni `sdkconfig.esp32dev`: se generan al compilar (ver `.gitignore`).

## Windows: rutas largas

Algunos archivos del componente SystemView tienen rutas largas. Antes de clonar, active las rutas largas
de Git y clone en una carpeta corta (por ejemplo `C:\se`):

```bash
git config --global core.longpaths true
```
