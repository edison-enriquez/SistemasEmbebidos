/*
 * Tutorial SystemView: experimentos con tareas de FreeRTOS (ESP32, ESP-IDF 6.1)
 * Cambie EXPERIMENTO y vuelva a compilar:
 *   1 = base: productor-consumidor (sensor -> cola -> control) + reporte
 *   2 = apropiacion: reporte con prioridad mayor que sensor hace un calculo largo
 *   3 = espera activa: reporte espera dando vueltas en lugar de bloquearse
 *   4 = misma prioridad: dos tareas de calculo comparten el procesador (time slicing)
 *   5 = inversion de prioridad con semaforo binario
 *   6 = el mismo caso con mutex (herencia de prioridad)
 *   7 = buen diseno del 2: prioridades por periodo (reporte con la mas baja)
 *   8 = buen diseno del 5: tarea guardiana (gatekeeper) duena del recurso
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "SEGGER_SYSVIEW.h"

#ifndef EXPERIMENTO
#define EXPERIMENTO 8
#endif

#define LED_PIN GPIO_NUM_2

/* Ocupa el procesador 'ms' milisegundos (simula un calculo) */
static void trabajar_ms(int ms)
{
    int64_t fin = esp_timer_get_time() + (int64_t)ms * 1000;
    while (esp_timer_get_time() < fin) {
        /* espera activa a proposito: representa trabajo de CPU */
    }
}

/* ---------- Experimentos 1 a 3: sensor, control y reporte ---------- */
static QueueHandle_t cola_lecturas;

static void sensor(void *arg)
{
    int valor = 200;
    while (1) {
        valor = 200 + (valor * 7 + 13) % 60;      /* lectura simulada */
        xQueueSend(cola_lecturas, &valor, 0);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static void control(void *arg)
{
    int valor;
    while (1) {
        xQueueReceive(cola_lecturas, &valor, portMAX_DELAY);
        gpio_set_level(LED_PIN, valor > 230);
    }
}

static void reporte(void *arg)
{
    while (1) {
#if EXPERIMENTO == 3
        int64_t t0 = esp_timer_get_time();         /* espera activa: NO se bloquea */
        while (esp_timer_get_time() - t0 < 1000000) {
        }
#else
        vTaskDelay(pdMS_TO_TICKS(1000));          /* espera bloqueada */
#endif
        SEGGER_SYSVIEW_Print("reporte: inicia calculo");
        trabajar_ms((EXPERIMENTO == 2 || EXPERIMENTO == 7) ? 250 : 5);
        SEGGER_SYSVIEW_Print("reporte: termina calculo");
    }
}

/* ---------- Experimento 4: dos tareas con la misma prioridad ---------- */
static void calculo(void *arg)
{
    while (1) {
        trabajar_ms(1);                           /* nunca se bloquea */
    }
}

/* ---------- Experimentos 5 y 6: inversion de prioridad ----------
 * Las tres tareas tienen periodo de 500 ms y arrancan desde un instante comun (inicio):
 * baja toma el recurso en inicio + 0, media despierta en + 5 ms y alta pide el recurso en + 10 ms. */
static SemaphoreHandle_t recurso;
static TickType_t inicio;
#define PERIODO pdMS_TO_TICKS(500)

/* Duerme hasta inicio + desfase y devuelve ese instante como referencia del periodo */
static TickType_t arrancar_en(int desfase_ms)
{
    TickType_t objetivo = inicio + pdMS_TO_TICKS(100 + desfase_ms);
    vTaskDelay(objetivo - xTaskGetTickCount());
    return objetivo;
}

static void baja(void *arg)                       /* prioridad 2 */
{
    TickType_t t = arrancar_en(0);
    while (1) {
        xSemaphoreTake(recurso, portMAX_DELAY);
        SEGGER_SYSVIEW_Print("baja: toma el recurso");
        trabajar_ms(20);                          /* usa el recurso 20 ms */
        SEGGER_SYSVIEW_Print("baja: libera el recurso");
        xSemaphoreGive(recurso);
        xTaskDelayUntil(&t, PERIODO);
    }
}

static void media(void *arg)                      /* prioridad 4: no usa el recurso */
{
    TickType_t t = arrancar_en(5);
    while (1) {
        SEGGER_SYSVIEW_Print("media: inicia calculo largo");
        trabajar_ms(60);
        SEGGER_SYSVIEW_Print("media: termina calculo");
        xTaskDelayUntil(&t, PERIODO);
    }
}

static void alta(void *arg)                       /* prioridad 6 */
{
    TickType_t t = arrancar_en(10);
    while (1) {
        SEGGER_SYSVIEW_Print("alta: pide el recurso");
        xSemaphoreTake(recurso, portMAX_DELAY);
        SEGGER_SYSVIEW_Print("alta: obtiene el recurso");
        trabajar_ms(2);
        xSemaphoreGive(recurso);
        xTaskDelayUntil(&t, PERIODO);
    }
}

/* ---------- Experimento 8: tarea guardiana (gatekeeper) ----------
 * Solo la tarea guardiana usa el recurso. Las demas le envian solicitudes por una cola
 * y siguen trabajando: nadie espera un semaforo, asi que no puede haber inversion. */
typedef struct { const char *quien; int ms; } solicitud_t;
static QueueHandle_t cola_recurso;

static void guardiana(void *arg)                  /* prioridad 5: por encima de media, debajo de alta */
{
    solicitud_t s;
    while (1) {
        xQueueReceive(cola_recurso, &s, portMAX_DELAY);
        SEGGER_SYSVIEW_Print(s.quien);
        trabajar_ms(s.ms);                        /* uso exclusivo del recurso */
    }
}

static void baja_g(void *arg)                     /* prioridad 2 */
{
    TickType_t t = arrancar_en(0);
    solicitud_t s = { "guardiana: atiende a baja", 20 };
    while (1) {
        SEGGER_SYSVIEW_Print("baja: envia solicitud");
        xQueueSend(cola_recurso, &s, 0);
        xTaskDelayUntil(&t, PERIODO);
    }
}

static void alta_g(void *arg)                     /* prioridad 6 */
{
    TickType_t t = arrancar_en(10);
    solicitud_t s = { "guardiana: atiende a alta", 2 };
    while (1) {
        SEGGER_SYSVIEW_Print("alta: envia solicitud");
        xQueueSend(cola_recurso, &s, 0);          /* no espera: sigue con su trabajo */
        SEGGER_SYSVIEW_Print("alta: continua sin esperar");
        trabajar_ms(2);
        xTaskDelayUntil(&t, PERIODO);
    }
}

void app_main(void)
{
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

#if EXPERIMENTO <= 3 || EXPERIMENTO == 7
    cola_lecturas = xQueueCreate(8, sizeof(int));
    xTaskCreate(sensor,  "sensor",  2048, NULL, 5, NULL);
    xTaskCreate(control, "control", 2048, NULL, 4, NULL);
    xTaskCreate(reporte, "reporte", 2048, NULL, EXPERIMENTO == 2 ? 6 : 3, NULL);
#elif EXPERIMENTO == 4
    /* app_main tiene prioridad 1: sin suspender el planificador, calculo_a (prio 2)
     * lo desaloja apenas se crea y calculo_b nunca llega a crearse. */
    vTaskSuspendAll();
    xTaskCreate(calculo, "calculo_a", 2048, NULL, 2, NULL);
    xTaskCreate(calculo, "calculo_b", 2048, NULL, 2, NULL);
    xTaskResumeAll();
#elif EXPERIMENTO == 8
    cola_recurso = xQueueCreate(4, sizeof(solicitud_t));
    inicio = xTaskGetTickCount();
    xTaskCreate(guardiana, "guardiana", 2048, NULL, 5, NULL);
    xTaskCreate(baja_g,    "baja",      2048, NULL, 2, NULL);
    xTaskCreate(media,     "media",     2048, NULL, 4, NULL);
    xTaskCreate(alta_g,    "alta",      2048, NULL, 6, NULL);
#else
#if EXPERIMENTO == 5
    recurso = xSemaphoreCreateBinary();
    xSemaphoreGive(recurso);
#else
    recurso = xSemaphoreCreateMutex();
#endif
    inicio = xTaskGetTickCount();                 /* instante comun de arranque */
    xTaskCreate(baja,  "baja",  2048, NULL, 2, NULL);
    xTaskCreate(media, "media", 2048, NULL, 4, NULL);
    xTaskCreate(alta,  "alta",  2048, NULL, 6, NULL);
#endif
}
