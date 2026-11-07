#include <stdio.h>
#include <unistd.h>
#include "driver/gpio.h"

#define LED_PIN GPIO_NUM_2

void app_main(void)
{
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
    printf("Hola desde Wokwi + ESP-IDF\n");

    while (1) {
        gpio_set_level(LED_PIN, 1);
        printf("LED encendido\n");
        usleep(1000000);   // 1 segundo

        gpio_set_level(LED_PIN, 0);
        printf("LED apagado\n");
        usleep(1000000);   // 1 segundo
    }
}
