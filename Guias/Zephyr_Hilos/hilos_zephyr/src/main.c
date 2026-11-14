#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <stdio.h>

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);

/* Cola de mensajes: el hilo sensor envia lecturas al hilo control */
K_MSGQ_DEFINE(cola_lecturas, sizeof(int), 8, 4);

static volatile int procesadas;

/* Hilo sensor: cada 100 ms produce una lectura (prioridad 5, la mas alta) */
static void sensor(void *a, void *b, void *c)
{
    int valor = 200;
    while (1) {
        valor = 200 + (valor * 7 + 13) % 60;      /* lectura simulada */
        k_msgq_put(&cola_lecturas, &valor, K_NO_WAIT);
        k_msleep(100);
    }
}

/* Hilo control: espera lecturas y enciende el LED si superan el umbral */
static void control(void *a, void *b, void *c)
{
    int valor;
    while (1) {
        k_msgq_get(&cola_lecturas, &valor, K_FOREVER);
        gpio_pin_set_dt(&led, valor > 230);
        procesadas++;
    }
}

/* Hilo reporte: cada segundo informa por la consola (prioridad 7, la mas baja) */
static void reporte(void *a, void *b, void *c)
{
    while (1) {
        k_msleep(1000);
        printf("Lecturas procesadas: %d\n", procesadas);
    }
}

K_THREAD_DEFINE(hilo_sensor,  1024, sensor,  NULL, NULL, NULL, 5, 0, 0);
K_THREAD_DEFINE(hilo_control, 1024, control, NULL, NULL, NULL, 6, 0, 0);
K_THREAD_DEFINE(hilo_reporte, 2048, reporte, NULL, NULL, NULL, 7, 0, 0);

int main(void)
{
    gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);
    printf("Hilos en Zephyr: sensor -> cola -> control -> LED\n");
    return 0;
}
