# Práctica 4 — Conocer SystemView (FreeRTOS)

- `SystemView/`: trazas de referencia (`01_base.svdat` … `08_tarea_guardiana.svdat`), la traza de Wokwi
  `01_base_wokwi.svdat` y el programa que las genera, `main_experimentos.c`.
  `SYSVIEW_FreeRTOS.txt` describe los eventos de FreeRTOS para SystemView.
- `systemview_freertos_wokwi/`: proyecto para grabar su propia traza en Wokwi (sección 10 de la guía).
  `build_flags = -DEXPERIMENTO=n` en `platformio.ini` elige el experimento (1 a 8).
  Con la simulación corriendo: **PlatformIO → Project Tasks → esp32dev → Custom → Capturar traza SystemView**.
  La traza queda en `trazas/`.

`components/esp_sysview` es el componente SystemView de Espressif con dos correcciones para ESP-IDF 6.1
y PlatformIO; no lo reemplace por el de ESP-IDF.
