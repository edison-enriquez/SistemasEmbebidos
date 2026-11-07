# Agrega a PlatformIO la tarea "Capturar traza SystemView" (Project Tasks > esp32dev > Custom)
Import("env")

env.AddCustomTarget(
    name="systemview",
    dependencies=None,
    actions=['"$PYTHONEXE" tools/capturar_systemview.py 10'],
    title="Capturar traza SystemView",
    description="Graba 10 s de traza desde Wokwi (localhost:4000) en la carpeta trazas/",
)
