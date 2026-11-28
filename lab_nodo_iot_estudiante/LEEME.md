# Laboratorio Nodo IoT con FreeRTOS y MQTT: proyecto de inicio

Esta carpeta reemplaza la **Parte A** de la guía (crear el proyecto). Ya trae:

| Archivo | Para qué sirve |
|---|---|
| `platformio.ini` | ESP32 Dev Module con ESP-IDF |
| `wokwi.toml` | Le dice a Wokwi dónde está el firmware compilado |
| `diagram.json` | El circuito: LED rojo (GPIO 2), LED verde (GPIO 4), botón (GPIO 15) y potenciómetro (GPIO 34) |
| `src/idf_component.yml` | Pide el componente `espressif/mqtt`, que ESP-IDF 6 ya no incluye |
| `src/main.c` | Un programa mínimo para comprobar que todo funciona |

## Primeros pasos

1. Descomprima la carpeta en una ruta **sin espacios ni tildes**, por ejemplo `C:\esp\lab_nodo_iot`.
2. En VS Code: **File → Open Folder** y elija la carpeta. Espere a que PlatformIO termine de configurarla.
3. Compile con **✓ Build**. La primera vez descarga ESP-IDF y el cliente MQTT: necesita Internet y tarda varios minutos.
4. Abra `diagram.json` y pulse **▶**. En el monitor serie debe aparecer:

   ```
   Proyecto listo: compila, el cliente MQTT está disponible y Wokwi arranca.
   ```

5. Acuerde con el docente su `ID_EQUIPO` y abra el panel de su equipo: `http://204.168.182.121:8090/d/ID_EQUIPO`.
6. Siga con la **Parte B, etapa 1**, de la guía: reemplace todo `src/main.c` por los bloques que allí se indican.

## Si algo falla

- **«mqtt_client.h: No such file or directory»**: borre `.pio/build/esp32dev/CMakeCache.txt` (o use **Full Clean**) y compile de nuevo.
- **Wokwi no encuentra el firmware**: primero compile; Wokwi usa `.pio/build/esp32dev/firmware.bin`.
- **El nodo obtiene IP pero nunca dice «mqtt: conectado al broker»**: la red puede estar bloqueando el puerto 1883. Pruebe con el punto de acceso del celular.
