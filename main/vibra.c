#include "vibra.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define MOTORE GPIO_NUM_4

void vibra_avvia(void)
{
    gpio_hold_dis(MOTORE);
    gpio_set_direction(MOTORE, GPIO_MODE_OUTPUT);
    gpio_set_level(MOTORE, 0);
}

void vibra(int n, int ms)
{
    for (int i = 0; i < n; i++) {
        if (i) vTaskDelay(pdMS_TO_TICKS(120));
        gpio_set_level(MOTORE, 1);
        vTaskDelay(pdMS_TO_TICKS(ms));
        gpio_set_level(MOTORE, 0);
    }
}

void vibra_riposo(void)
{
    gpio_set_level(MOTORE, 0);
    gpio_hold_en(MOTORE);
}
