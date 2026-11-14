# Guías complementarias

| Carpeta | Guía | Contenido |
|---|---|---|
| `RTOS_Conceptos` | Conceptos de RTOS con Wokwi y SystemView | `systemview_wokwi` (8 demostraciones ya compiladas en `fw/demo1` … `fw/demo8`) y sus trazas `d1` … `d8` |
| `Zephyr_Blink` | Blink con Zephyr en Wokwi | `blink_zephyr` (se compila con `west build`; Wokwi lee `build/zephyr/zephyr.bin`) |
| `Zephyr_Hilos` | Hilos con Zephyr | `hilos_zephyr` |

En `systemview_wokwi`, `wokwi.toml` elige la demostración (`fw/demoN`). Para compilar una versión propia,
cambie `build_flags = -DDEMO=n` y apunte `wokwi.toml` a `.pio/build/esp32dev/`.
