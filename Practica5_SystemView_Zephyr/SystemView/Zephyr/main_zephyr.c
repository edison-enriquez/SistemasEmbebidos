/*
 * Experimentos de hilos en Zephyr observados con SEGGER SystemView (ESP32)
 * Elija el experimento con CONFIG_EXPERIMENTO (prj.conf o -DCONFIG_EXPERIMENTO=n):
 *   1 = base: sensor -> cola de mensajes -> control, y reporte de baja prioridad
 *   2 = inversion de prioridad con semaforo (k_sem)
 *   3 = el mismo caso con mutex (k_mutex, herencia de prioridad)
 *   4 = dos hilos de calculo con la misma prioridad (reparto por turnos de 20 ms)
 *   5 = hilo cooperativo (prioridad negativa) que no cede el procesador
 * En Zephyr, numero MENOR = prioridad MAYOR.
 */
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <SEGGER_SYSVIEW.h>

#define EXP CONFIG_EXPERIMENTO

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);

/* Ocupa el procesador 'ms' milisegundos (simula un calculo) */
static void trabajar_ms(int ms)
{
	int64_t fin = k_uptime_get() + ms;

	while (k_uptime_get() < fin) {
	}
}

/* Duerme hasta un instante absoluto (en ms desde el arranque) */
static void dormir_hasta(int64_t t_ms)
{
	k_sleep(K_TIMEOUT_ABS_MS(t_ms));
}

#if EXP == 1
/* ---------- Experimento 1: productor-consumidor con cola de mensajes ---------- */
K_MSGQ_DEFINE(cola_lecturas, sizeof(int), 8, 4);

static void sensor(void *a, void *b, void *c)          /* prioridad 3 (la mas alta) */
{
	int valor = 200;

	while (1) {
		valor = 200 + (valor * 7 + 13) % 60;
		k_msgq_put(&cola_lecturas, &valor, K_NO_WAIT);
		k_msleep(100);                                  /* se bloquea 100 ms */
	}
}

static void control(void *a, void *b, void *c)         /* prioridad 4 */
{
	int valor;

	while (1) {
		k_msgq_get(&cola_lecturas, &valor, K_FOREVER);  /* bloqueado hasta que llegue un dato */
		gpio_pin_set_dt(&led, valor > 230);
	}
}

static void reporte(void *a, void *b, void *c)         /* prioridad 5 (la mas baja) */
{
	while (1) {
		k_msleep(1000);
		SEGGER_SYSVIEW_Print("reporte: inicia calculo");
		trabajar_ms(5);
		SEGGER_SYSVIEW_Print("reporte: termina calculo");
	}
}

K_THREAD_DEFINE(h_sensor,  1024, sensor,  NULL, NULL, NULL, 3, 0, 0);
K_THREAD_DEFINE(h_control, 1024, control, NULL, NULL, NULL, 4, 0, 0);
K_THREAD_DEFINE(h_reporte, 1024, reporte, NULL, NULL, NULL, 5, 0, 0);

#elif EXP == 2 || EXP == 3
/* ---------- Experimentos 2 y 3: inversion de prioridad ----------
 * Periodo de 500 ms. baja toma el recurso en t0, media despierta en t0 + 5 ms
 * y alta pide el recurso en t0 + 10 ms. */
#define PERIODO 500
#define T0      300

#if EXP == 2
K_SEM_DEFINE(recurso, 1, 1);                            /* semaforo: sin herencia de prioridad */
#define TOMAR()   k_sem_take(&recurso, K_FOREVER)
#define SOLTAR()  k_sem_give(&recurso)
#else
K_MUTEX_DEFINE(recurso);                                /* mutex: con herencia de prioridad */
#define TOMAR()   k_mutex_lock(&recurso, K_FOREVER)
#define SOLTAR()  k_mutex_unlock(&recurso)
#endif

static void baja(void *a, void *b, void *c)            /* prioridad 6 (la mas baja) */
{
	for (int64_t t = T0;; t += PERIODO) {
		dormir_hasta(t);
		TOMAR();
		SEGGER_SYSVIEW_Print("baja: toma el recurso");
		trabajar_ms(20);
		SEGGER_SYSVIEW_Print("baja: libera el recurso");
		SOLTAR();
	}
}

static void media(void *a, void *b, void *c)           /* prioridad 4: no usa el recurso */
{
	for (int64_t t = T0 + 5;; t += PERIODO) {
		dormir_hasta(t);
		SEGGER_SYSVIEW_Print("media: inicia calculo largo");
		trabajar_ms(60);
		SEGGER_SYSVIEW_Print("media: termina calculo");
	}
}

static void alta(void *a, void *b, void *c)            /* prioridad 2 (la mas alta) */
{
	for (int64_t t = T0 + 10;; t += PERIODO) {
		dormir_hasta(t);
		SEGGER_SYSVIEW_Print("alta: pide el recurso");
		TOMAR();
		SEGGER_SYSVIEW_Print("alta: obtiene el recurso");
		trabajar_ms(2);
		SOLTAR();
	}
}

K_THREAD_DEFINE(h_baja,  1024, baja,  NULL, NULL, NULL, 6, 0, 0);
K_THREAD_DEFINE(h_media, 1024, media, NULL, NULL, NULL, 4, 0, 0);
K_THREAD_DEFINE(h_alta,  1024, alta,  NULL, NULL, NULL, 2, 0, 0);

#elif EXP == 4
/* ---------- Experimento 4: misma prioridad, reparto por turnos ---------- */
static void calculo(void *nombre, void *b, void *c)
{
	int vueltas = 0;

	while (1) {
		trabajar_ms(1);                                 /* nunca se bloquea */
		if (++vueltas % 50 == 0) {
			SEGGER_SYSVIEW_Print(nombre);
		}
	}
}

K_THREAD_DEFINE(calculo_a, 1024, calculo, "calculo_a: 50 ms de trabajo", NULL, NULL, 5, 0, 0);
K_THREAD_DEFINE(calculo_b, 1024, calculo, "calculo_b: 50 ms de trabajo", NULL, NULL, 5, 0, 0);

#elif EXP == 5
/* ---------- Experimento 5: hilo cooperativo ----------
 * Un hilo cooperativo (prioridad negativa) no es desplazado por ningun otro hilo:
 * conserva el procesador hasta que se bloquea o cede (k_yield). */
static void sensor(void *a, void *b, void *c)          /* prioridad 0: preemptivo, el mas alto */
{
	while (1) {
		SEGGER_SYSVIEW_Print("sensor: lectura");
		k_msleep(10);
	}
}

static void coop(void *a, void *b, void *c)            /* prioridad -1: cooperativo */
{
	while (1) {
		k_msleep(200);
		SEGGER_SYSVIEW_Print("coop: inicia calculo de 50 ms");
		trabajar_ms(50);
		SEGGER_SYSVIEW_Print("coop: termina calculo");
	}
}

K_THREAD_DEFINE(h_sensor, 1024, sensor, NULL, NULL, NULL, 0, 0, 0);
K_THREAD_DEFINE(h_coop,   1024, coop,   NULL, NULL, NULL, -1, 0, 0);
#endif

int main(void)
{
	gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);
	return 0;
}
