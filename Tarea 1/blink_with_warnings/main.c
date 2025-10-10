#include <stdio.h>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

// pin del led
#define LED_PIN 2

// variables globales
static uint8_t led_level = 0;
static uint8_t count = 0;
static const char *TAG = "main";

// prototipos
esp_err_t init_led(void);
esp_err_t blink_led(void);

// funcion principal
void app_main(void)
{
    // inicializa led
    init_led();

    while (1)
    {
        // delay 200ms
        vTaskDelay(pdMS_TO_TICKS(200));

        // cambia estado del led
        blink_led();

        // incrementa contador
        count++;
        if (count > 30)
            count = 0;

        // log segun rango
        if (count < 10)
            ESP_LOGI(TAG, "value: %u", count);
        else if (count < 20)
            ESP_LOGW(TAG, "value: %u", count);
        else
            ESP_LOGE(TAG, "value: %u", count);
    }
}

// inicializa el led
esp_err_t init_led(void)
{
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
    return ESP_OK;
}

// cambia el estado del led
esp_err_t blink_led(void)
{
    led_level = !led_level;
    gpio_set_level(LED_PIN, led_level);
    return ESP_OK;
}