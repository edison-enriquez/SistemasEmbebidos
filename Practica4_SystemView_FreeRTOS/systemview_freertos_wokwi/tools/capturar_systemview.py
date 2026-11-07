"""Graba una traza de SEGGER SystemView desde el ESP32 simulado en Wokwi.

Wokwi expone la UART del ESP32 en localhost:4000 (rfc2217ServerPort en wokwi.toml).
El firmware envia la traza por esa UART cuando recibe el byte 0x01 y la detiene con 0x02,
igual que en la prueba oficial de ESP-IDF (examples/system/sysview_tracing).

Uso:  python tools/capturar_systemview.py [segundos]
"""
import os
import sys
import time
from datetime import datetime

import serial

PUERTO = "rfc2217://localhost:4000"
INICIO, PARADA = b"\x01", b"\x02"

segundos = float(sys.argv[1]) if len(sys.argv) > 1 else 5.0
os.makedirs("trazas", exist_ok=True)
archivo = os.path.join("trazas", datetime.now().strftime("traza_%Y%m%d_%H%M%S.svdat"))

with serial.serial_for_url(PUERTO, baudrate=1000000, timeout=0.2) as ser:
    ser.reset_input_buffer()
    ser.write(INICIO)
    print(f"Grabando {segundos:.0f} s de traza desde {PUERTO} ...")
    datos = bytearray()
    fin = time.time() + segundos
    while time.time() < fin:
        datos += ser.read(65536)
    ser.write(PARADA)
    ultimo = time.time()
    while time.time() - ultimo < 1.0:      # vaciar lo que quede en el buffer del ESP32
        bloque = ser.read(65536)
        if bloque:
            datos += bloque
            ultimo = time.time()

with open(archivo, "wb") as f:
    f.write(datos)

ok = b"N=FreeRTOS Application" in datos
print(f"Guardado {archivo} ({len(datos)} bytes)")
print("Cabecera de SystemView encontrada." if ok else "ATENCION: no se encontro la cabecera de SystemView.")
