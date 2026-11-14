#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

/* El LED se toma del devicetree: alias led0 (definido en app.overlay) */
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);

int main(void)
{
	gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);
	printf("Hola desde Wokwi + Zephyr\n");

	while (1) {
		gpio_pin_set_dt(&led, 1);
		printf("LED encendido\n");
		k_msleep(1000);

		gpio_pin_set_dt(&led, 0);
		printf("LED apagado\n");
		k_msleep(1000);
	}
	return 0;
}
