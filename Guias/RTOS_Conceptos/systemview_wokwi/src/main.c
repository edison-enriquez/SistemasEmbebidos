/*
 * Conceptos de RTOS paso a paso: demostraciones para Wokwi + SEGGER SystemView
 * ESP32 · ESP-IDF 6.1 (FreeRTOS)
 *
 * Elija la demostracion con DEMO y vuelva a compilar:
 *   1 = Tareas y estados (dos LED con periodos distintos y un calculo de fondo)
 *   2 = Prioridades y cambio de contexto (tres tareas despiertan en el mismo tick)
 *   3 = Cola: potenciometro (ADC) -> cola -> brillo del LED (PWM)
 *   4 = Interrupcion de GPIO (boton) + semaforo binario: procesamiento diferido
 *   5 = Temporizador de hardware + notificacion de tarea
 *   6 = Temporizadores de software (tarea Tmr Svc)
 *   7 = Grupo de eventos: esperar eventos de varias fuentes
 *   8 = Periferico en paralelo: el LEDC hace parpadear un LED sin usar la CPU
 *
 * Circuito (diagram.json): LED rojo en GPIO2, LED verde en GPIO4 (PWM),
 * boton en GPIO15 (a GND), potenciometro en GPIO34 (ADC1 canal 6).
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/timers.h"
#include "freertos/event_groups.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/gptimer.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_timer.h"
#include "sdkconfig.h"
#if CONFIG_ESP_TRACE_ENABLE
#include "SEGGER_SYSVIEW.h"
#else
#define SEGGER_SYSVIEW_Print(txt) printf("%s\n", txt)
#endif

/* Todas las tareas de las demostraciones corren en el nucleo 0 */
#define crear_tarea(f, nombre, pila, arg, prio, h) xTaskCreatePinnedToCore(f, nombre, pila, arg, prio, h, 0)

#ifndef DEMO
#define DEMO 1
#endif

#define LED_ROJO   GPIO_NUM_2
#define LED_VERDE  GPIO_NUM_4
#define BOTON      GPIO_NUM_15

/* Imprime un mensaje con formato en la traza de SystemView */
static void traza(const char *fmt, int valor)
{
    char txt[64];
    snprintf(txt, sizeof(txt), fmt, valor);
    SEGGER_SYSVIEW_Print(txt);
}

/* Ocupa el procesador 'us' microsegundos (simula un calculo) */
static void trabajar_us(int us)
{
    int64_t fin = esp_timer_get_time() + us;
    while (esp_timer_get_time() < fin) {
    }
}

static void configurar_led(gpio_num_t pin)
{
    gpio_reset_pin(pin);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
}

/* PWM por hardware (LEDC) en el LED verde: 5 kHz, 10 bits */
static void configurar_pwm(void)
{
    ledc_timer_config_t t = {
        .speed_mode = LEDC_LOW_SPEED_MODE, .timer_num = LEDC_TIMER_0,
        .duty_resolution = LEDC_TIMER_10_BIT, .freq_hz = 5000, .clk_cfg = LEDC_AUTO_CLK,
    };
    ledc_timer_config(&t);
    ledc_channel_config_t c = {
        .speed_mode = LEDC_LOW_SPEED_MODE, .channel = LEDC_CHANNEL_0, .timer_sel = LEDC_TIMER_0,
        .gpio_num = LED_VERDE, .duty = 0, .hpoint = 0,
    };
    ledc_channel_config(&c);
}

/* =================================================================== */
#if DEMO == 1
/* 1. Tareas y estados */
static void parpadeo_rojo(void *arg)            /* prioridad 3 */
{
    int nivel = 0;
    while (1) {
        gpio_set_level(LED_ROJO, nivel = !nivel);
        traza("rojo: nivel %d", nivel);
        vTaskDelay(pdMS_TO_TICKS(250));         /* Blocked durante 250 ms */
    }
}

static void parpadeo_verde(void *arg)           /* prioridad 3 */
{
    int nivel = 0;
    while (1) {
        gpio_set_level(LED_VERDE, nivel = !nivel);
        traza("verde: nivel %d", nivel);
        vTaskDelay(pdMS_TO_TICKS(400));
    }
}

static void calculo(void *arg)                  /* prioridad 1: trabajo de fondo */
{
    while (1) {
        trabajar_us(3000);                      /* Running 3 ms */
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

static void iniciar(void)
{
    configurar_led(LED_ROJO);
    configurar_led(LED_VERDE);
    crear_tarea(parpadeo_rojo,  "parpadeo_rojo",  2048, NULL, 3, NULL);
    crear_tarea(parpadeo_verde, "parpadeo_verde", 2048, NULL, 3, NULL);
    crear_tarea(calculo,        "calculo",        2048, NULL, 1, NULL);
}

/* =================================================================== */
#elif DEMO == 2
/* 2. Prioridades y cambio de contexto: las tres despiertan en el mismo tick */
static TickType_t inicio;

static void periodica(void *arg)
{
    int id = (int)arg;
    TickType_t t = inicio;
    while (1) {
        xTaskDelayUntil(&t, pdMS_TO_TICKS(100));
        traza("tarea_%d: despierta", id);
        trabajar_us(1000);                      /* 1 ms de trabajo */
    }
}

static void iniciar(void)
{
    inicio = xTaskGetTickCount();
    vTaskSuspendAll();
    crear_tarea(periodica, "tarea_1", 2048, (void *)1, 4, NULL);   /* la mas alta */
    crear_tarea(periodica, "tarea_2", 2048, (void *)2, 3, NULL);
    crear_tarea(periodica, "tarea_3", 2048, (void *)3, 2, NULL);   /* la mas baja */
    xTaskResumeAll();
}

/* =================================================================== */
#elif DEMO == 3
/* 3. Cola: el ADC produce lecturas, el PWM las consume */
static QueueHandle_t cola;
static adc_oneshot_unit_handle_t adc;

static void lector_adc(void *arg)               /* prioridad 4, cada 50 ms */
{
    int lectura;
    while (1) {
        adc_oneshot_read(adc, ADC_CHANNEL_6, &lectura);       /* 0..4095 */
        xQueueSend(cola, &lectura, 0);
        traza("adc: envia %d", lectura);
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

static void actuador_pwm(void *arg)             /* prioridad 3 */
{
    int lectura;
    while (1) {
        xQueueReceive(cola, &lectura, portMAX_DELAY);          /* Blocked hasta que llegue */
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, lectura / 4);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
        traza("pwm: recibe %d", lectura);
    }
}

static void iniciar(void)
{
    configurar_pwm();
    adc_oneshot_unit_init_cfg_t ucfg = { .unit_id = ADC_UNIT_1 };
    adc_oneshot_new_unit(&ucfg, &adc);
    adc_oneshot_chan_cfg_t ccfg = { .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12 };
    adc_oneshot_config_channel(adc, ADC_CHANNEL_6, &ccfg);
    cola = xQueueCreate(5, sizeof(int));
    crear_tarea(lector_adc,   "lector_adc",   3072, NULL, 4, NULL);
    crear_tarea(actuador_pwm, "actuador_pwm", 3072, NULL, 3, NULL);
}

/* =================================================================== */
#elif DEMO == 4
/* 4. Interrupcion de GPIO + semaforo binario (procesamiento diferido) */
static SemaphoreHandle_t sem_boton;

static void IRAM_ATTR isr_boton(void *arg)       /* rutina de interrupcion: corta */
{
    BaseType_t despertar = pdFALSE;
    xSemaphoreGiveFromISR(sem_boton, &despertar);
    portYIELD_FROM_ISR(despertar);               /* si desperto una tarea mas importante, cambia ya */
}

static void atiende_boton(void *arg)            /* prioridad 5 */
{
    int nivel = 0, pulsaciones = 0;
    while (1) {
        xSemaphoreTake(sem_boton, portMAX_DELAY);
        gpio_set_level(LED_ROJO, nivel = !nivel);
        traza("boton: pulsacion %d", ++pulsaciones);
        trabajar_us(2000);                       /* el trabajo largo se hace aqui, no en la ISR */
    }
}

static void fondo(void *arg)                    /* prioridad 1 */
{
    while (1) {
        trabajar_us(5000);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

static void iniciar(void)
{
    configurar_led(LED_ROJO);
    sem_boton = xSemaphoreCreateBinary();
    gpio_config_t io = {
        .pin_bit_mask = 1ULL << BOTON, .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE, .intr_type = GPIO_INTR_NEGEDGE,
    };
    gpio_config(&io);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BOTON, isr_boton, NULL);
    crear_tarea(atiende_boton, "atiende_boton", 2048, NULL, 5, NULL);
    crear_tarea(fondo,         "fondo",         2048, NULL, 1, NULL);
}

/* =================================================================== */
#elif DEMO == 5
/* 5. Temporizador de hardware + notificacion de tarea */
static TaskHandle_t h_muestreo;

static bool IRAM_ATTR alarma(gptimer_handle_t t, const gptimer_alarm_event_data_t *e, void *ctx)
{
    BaseType_t despertar = pdFALSE;
    vTaskNotifyGiveFromISR(h_muestreo, &despertar);
    return despertar == pdTRUE;                  /* pide cambio de contexto al salir de la ISR */
}

static void muestreo(void *arg)                 /* prioridad 5 */
{
    int n = 0;
    while (1) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);  /* espera la notificacion del temporizador */
        trabajar_us(500);
        if (++n % 10 == 0) {
            traza("muestreo: %d muestras", n);
        }
    }
}

static void iniciar(void)
{
    crear_tarea(muestreo, "muestreo", 2048, NULL, 5, &h_muestreo);
    gptimer_handle_t tim;
    gptimer_config_t cfg = { .clk_src = GPTIMER_CLK_SRC_DEFAULT, .direction = GPTIMER_COUNT_UP,
                             .resolution_hz = 1000000 };
    gptimer_new_timer(&cfg, &tim);
    gptimer_event_callbacks_t cbs = { .on_alarm = alarma };
    gptimer_register_event_callbacks(tim, &cbs, NULL);
    gptimer_alarm_config_t al = { .alarm_count = 20000, .reload_count = 0,
                                  .flags.auto_reload_on_alarm = true };   /* cada 20 ms */
    gptimer_set_alarm_action(tim, &al);
    gptimer_enable(tim);
    gptimer_start(tim);
}

/* =================================================================== */
#elif DEMO == 6
/* 6. Temporizadores de software: sus callbacks corren en la tarea "Tmr Svc" */
static TimerHandle_t apagar;

static void cb_periodico(TimerHandle_t t)        /* cada 300 ms */
{
    gpio_set_level(LED_ROJO, 1);
    SEGGER_SYSVIEW_Print("timer periodico: enciende LED");
    xTimerStart(apagar, 0);                      /* arranca el de un disparo */
}

static void cb_un_disparo(TimerHandle_t t)       /* 50 ms despues */
{
    gpio_set_level(LED_ROJO, 0);
    SEGGER_SYSVIEW_Print("timer de un disparo: apaga LED");
}

static void iniciar(void)
{
    configurar_led(LED_ROJO);
    apagar = xTimerCreate("apagar", pdMS_TO_TICKS(50), pdFALSE, NULL, cb_un_disparo);
    TimerHandle_t per = xTimerCreate("periodico", pdMS_TO_TICKS(300), pdTRUE, NULL, cb_periodico);
    xTimerStart(per, 0);
}

/* =================================================================== */
#elif DEMO == 7
/* 7. Grupo de eventos: una tarea espera eventos de varias fuentes */
#define EV_BOTON   (1 << 0)
#define EV_TIEMPO  (1 << 1)
static EventGroupHandle_t eventos;

static void IRAM_ATTR isr_boton(void *arg)
{
    BaseType_t despertar = pdFALSE;
    xEventGroupSetBitsFromISR(eventos, EV_BOTON, &despertar);
    portYIELD_FROM_ISR(despertar);
}

static void cb_tiempo(TimerHandle_t t)           /* temporizador de software, cada 500 ms */
{
    xEventGroupSetBits(eventos, EV_TIEMPO);
}

static void coordinador(void *arg)               /* prioridad 4 */
{
    while (1) {
        EventBits_t b = xEventGroupWaitBits(eventos, EV_BOTON | EV_TIEMPO,
                                            pdTRUE,    /* limpia los bits al salir */
                                            pdFALSE,   /* basta con uno (OR) */
                                            portMAX_DELAY);
        if (b & EV_BOTON) {
            gpio_set_level(LED_ROJO, !gpio_get_level(LED_ROJO));
            SEGGER_SYSVIEW_Print("coordinador: evento BOTON");
        }
        if (b & EV_TIEMPO) {
            SEGGER_SYSVIEW_Print("coordinador: evento TIEMPO");
        }
    }
}

static void iniciar(void)
{
    gpio_reset_pin(LED_ROJO);
    gpio_set_direction(LED_ROJO, GPIO_MODE_INPUT_OUTPUT);
    eventos = xEventGroupCreate();
    gpio_config_t io = {
        .pin_bit_mask = 1ULL << BOTON, .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE, .intr_type = GPIO_INTR_NEGEDGE,
    };
    gpio_config(&io);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BOTON, isr_boton, NULL);
    xTimerStart(xTimerCreate("tiempo", pdMS_TO_TICKS(500), pdTRUE, NULL, cb_tiempo), 0);
    crear_tarea(coordinador, "coordinador", 2048, NULL, 4, NULL);
}

/* =================================================================== */
#elif DEMO == 8
/* 8. Periferico en paralelo: el LEDC hace parpadear el LED verde por hardware.
 * La CPU solo configura el periferico; despues el LED parpadea sin ninguna tarea. */
static void monitor(void *arg)                   /* prioridad 2 */
{
    int segundos = 0;
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        traza("monitor: %d s, el LED sigue parpadeando solo", ++segundos);
    }
}

static void iniciar(void)
{
    ledc_timer_config_t t = {
        .speed_mode = LEDC_LOW_SPEED_MODE, .timer_num = LEDC_TIMER_1,
        .duty_resolution = LEDC_TIMER_10_BIT, .freq_hz = 2,      /* 2 Hz: parpadeo visible */
        .clk_cfg = LEDC_USE_REF_TICK,                             /* reloj de 1 MHz */
    };
    ledc_timer_config(&t);
    ledc_channel_config_t c = {
        .speed_mode = LEDC_LOW_SPEED_MODE, .channel = LEDC_CHANNEL_1, .timer_sel = LEDC_TIMER_1,
        .gpio_num = LED_VERDE, .duty = 512, .hpoint = 0,           /* 50 % encendido */
    };
    ledc_channel_config(&c);
    SEGGER_SYSVIEW_Print("iniciar: LEDC configurado a 2 Hz");
    crear_tarea(monitor, "monitor", 2048, NULL, 2, NULL);
}
#endif

void app_main(void)
{
    iniciar();
}
