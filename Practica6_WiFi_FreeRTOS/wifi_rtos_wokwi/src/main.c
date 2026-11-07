#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "driver/gpio.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_http_client.h"

#define LED_PIN    GPIO_NUM_2
#define WIFI_SSID  "Wokwi-GUEST"
#define WIFI_PASS  ""
#define URL        "http://example.com/"

#define BIT_CONECTADO  BIT0             /* bit 0 del grupo de eventos: hay IP */

static EventGroupHandle_t eventos_wifi;  /* lo escribe el manejador, lo leen las tareas */

/* Imprime un mensaje con la tarea que lo ejecuta y su prioridad */
static void informar(const char *texto)
{
    printf("%-46s [tarea %s, prioridad %u]\n", texto, pcTaskGetName(NULL),
           (unsigned)uxTaskPriorityGet(NULL));
}

/* ---------- Manejador de eventos: corre en la tarea del bucle de eventos ---------- */
static void manejador(void *arg, esp_event_base_t base, int32_t id, void *datos)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        informar("[evento] STA_START -> conectando");
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_CONNECTED) {
        informar("[evento] STA_CONNECTED");
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t *d = datos;
        printf("[evento] STA_DISCONNECTED (motivo %d) -> reintentando\n", d->reason);
        xEventGroupClearBits(eventos_wifi, BIT_CONECTADO);
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *ip = datos;
        printf("[evento] GOT_IP -> IP " IPSTR "\n", IP2STR(&ip->ip_info.ip));
        informar("[evento] GOT_IP -> activa BIT_CONECTADO");
        xEventGroupSetBits(eventos_wifi, BIT_CONECTADO);
    }
}

static void wifi_iniciar(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());                 /* el driver WiFi guarda calibracion en NVS */
    ESP_ERROR_CHECK(esp_netif_init());                 /* pila TCP/IP (lwIP) */
    ESP_ERROR_CHECK(esp_event_loop_create_default());  /* bucle de eventos: crea su tarea */
    esp_netif_create_default_wifi_sta();               /* interfaz de red en modo estacion */

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));              /* driver WiFi: crea su tarea */

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, manejador, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, manejador, NULL));

    wifi_config_t wc = { 0 };
    strcpy((char *)wc.sta.ssid, WIFI_SSID);
    strcpy((char *)wc.sta.password, WIFI_PASS);
    wc.sta.channel = 6;                                /* Wokwi-GUEST esta en el canal 6 */
    wc.sta.threshold.authmode = WIFI_AUTH_OPEN;        /* red abierta, sin clave */

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wc));
    ESP_ERROR_CHECK(esp_wifi_start());                 /* genera WIFI_EVENT_STA_START */
}

/* ---------- Tarea LED: parpadea mientras no hay conexion, fijo cuando la hay ---------- */
static void tarea_led(void *arg)
{
    int nivel = 0;
    while (1) {
        /* Espera BIT_CONECTADO como maximo 250 ms; no lo borra al salir */
        EventBits_t bits = xEventGroupWaitBits(eventos_wifi, BIT_CONECTADO,
                                               pdFALSE, pdFALSE, pdMS_TO_TICKS(250));
        if (bits & BIT_CONECTADO) {
            gpio_set_level(LED_PIN, 1);
            vTaskDelay(pdMS_TO_TICKS(250));            /* conectado: el bit ya esta, no hay espera */
        } else {
            nivel = !nivel;                            /* pasaron 250 ms sin conexion */
            gpio_set_level(LED_PIN, nivel);
        }
    }
}

/* ---------- Tarea HTTP: espera la conexion y pide una pagina cada 10 s ---------- */
static int bytes_recibidos;
static esp_err_t http_evento(esp_http_client_event_t *e)
{
    if (e->event_id == HTTP_EVENT_ON_DATA) {
        bytes_recibidos += e->data_len;
    }
    return ESP_OK;
}

static void tarea_http(void *arg)
{
    while (1) {
        informar("http: esperando BIT_CONECTADO");
        xEventGroupWaitBits(eventos_wifi, BIT_CONECTADO, pdFALSE, pdFALSE, portMAX_DELAY);

        wifi_ap_record_t ap;
        if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) {
            printf("Red: %s  canal: %d  RSSI: %d dBm\n", (char *)ap.ssid, ap.primary, ap.rssi);
        }

        bytes_recibidos = 0;
        esp_http_client_config_t cfg = { .url = URL, .event_handler = http_evento };
        esp_http_client_handle_t cli = esp_http_client_init(&cfg);
        esp_err_t err = esp_http_client_perform(cli);
        if (err == ESP_OK) {
            printf("GET %s -> estado HTTP %d, %d bytes\n", URL,
                   esp_http_client_get_status_code(cli), bytes_recibidos);
        } else {
            printf("GET %s fallo: %s\n", URL, esp_err_to_name(err));
        }
        esp_http_client_cleanup(cli);
        printf("http: pila libre minima %u bytes\n", (unsigned)uxTaskGetStackHighWaterMark(NULL));

        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}

void app_main(void)
{
    printf("Practica 6: WiFi con FreeRTOS\n");
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    eventos_wifi = xEventGroupCreate();
    xTaskCreate(tarea_led,  "led",  2048, NULL, 2, NULL);
    xTaskCreate(tarea_http, "http", 4096, NULL, 5, NULL);

    wifi_iniciar();
    informar("app_main termina");
}
