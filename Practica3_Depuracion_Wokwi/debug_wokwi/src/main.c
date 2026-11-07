#include <stdio.h>
#include <unistd.h>
#include "driver/gpio.h"

#define LED_PIN     GPIO_NUM_2
#define N_LECTURAS  8

/* Datos de un sensor de temperatura simulado, en decimas de grado (231 = 23.1 C) */
typedef struct {
    int lecturas[N_LECTURAS];
    int umbral;
} sensor_t;

static sensor_t sensor = {
    .lecturas = { 231, 236, 240, 238, 245, 251, 249, 244 },
    .umbral   = 1000,
};
static int ciclo = 0;

int promedio(const int *v, int n)
{
    int suma = 0;
    for (int i = 0; i <= n; i++) {
        suma += v[i];
    }
    return suma / n;
}

int maximo(const int *v, int n)
{
    int max = v[0];
    for (int i = 1; i < n; i++) {
        if (v[i] > max) {
            max = v[i];
        }
    }
    return max;
}

void parpadear(int veces)
{
    for (int i = 0; i < veces; i++) {
        gpio_set_level(LED_PIN, 1);
        usleep(200000);
        gpio_set_level(LED_PIN, 0);
        usleep(200000);
    }
}

void app_main(void)
{
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
    printf("Practica 3: depuracion con Wokwi\n");

    while (1) {
        ciclo++;
        int prom = promedio(sensor.lecturas, N_LECTURAS);
        int max = maximo(sensor.lecturas, N_LECTURAS);
        printf("Ciclo %d: promedio = %d.%d C, maximo = %d.%d C (umbral %d)\n",
               ciclo, prom / 10, prom % 10, max / 10, max % 10, sensor.umbral);

        int veces = (max - prom) / 2;   /* parpadeos: mitad de la diferencia en decimas */
        parpadear(veces);
        usleep(1000000);
    }
}
