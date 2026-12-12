#include "tasto.h"
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_sleep.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define TASTO GPIO_NUM_2

void tasto_avvia(void)
{
    rtc_gpio_deinit(TASTO);   // dopo il sonno il piedino e' ancora del dominio RTC
    const gpio_config_t c = { .pin_bit_mask = 1ULL << TASTO, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE };
    gpio_config(&c);
}

bool tasto_premuto(void) { return gpio_get_level(TASTO) == 0; }

bool tasto_attendi_rilascio(int ms)
{
    for (int t = 0; tasto_premuto(); t += 10) {
        if (t >= ms) return false;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    return true;
}

void tasto_prepara_sveglia(void)
{
    rtc_gpio_pullup_en(TASTO);
    rtc_gpio_pulldown_dis(TASTO);
    esp_sleep_enable_ext0_wakeup(TASTO, 0);
}
