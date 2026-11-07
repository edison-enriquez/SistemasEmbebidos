# Práctica 5 — SystemView con Zephyr

Esta práctica analiza trazas ya grabadas; no compila.

- `SystemView/Zephyr/z1_base.svdat` … `z5_cooperativo.svdat`: las seis trazas de la guía.
- `main_zephyr.c`, `prj.conf`, `Kconfig`: el programa que las genera (`CONFIG_EXPERIMENTO` elige los hilos).
- `zephyr_sysview_xtensa.patch`: parche de Zephyr usado para grabar SystemView en el ESP32 (Xtensa).
