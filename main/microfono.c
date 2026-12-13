#include "microfono.h"
#include "voce.h"
#include "driver/gpio.h"
#include "driver/i2s_std.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define ALIMENTAZIONE GPIO_NUM_5
#define BLOCCO        256   // 16 ms

static i2s_chan_handle_t rx;

bool microfono_avvia(void)
{
    gpio_hold_dis(ALIMENTAZIONE);
    gpio_set_direction(ALIMENTAZIONE, GPIO_MODE_OUTPUT);
    gpio_set_level(ALIMENTAZIONE, 1);
    const i2s_chan_config_t canale = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    if (i2s_new_channel(&canale, NULL, &rx) != ESP_OK) return false;
    const i2s_std_config_t cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(VOCE_HZ),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO),   // mono = canale sinistro
        .gpio_cfg = { .mclk = I2S_GPIO_UNUSED, .bclk = GPIO_NUM_7, .ws = GPIO_NUM_8, .dout = I2S_GPIO_UNUSED, .din = GPIO_NUM_9 },
    };
    if (i2s_channel_init_std_mode(rx, &cfg) != ESP_OK || i2s_channel_enable(rx) != ESP_OK) { microfono_ferma(); return false; }
    int16_t scarto[BLOCCO];
    for (int i = 0; i < 16; i++) if (microfono_leggi(scarto, BLOCCO) < 0) { microfono_ferma(); return false; }
    return true;
}

int microfono_leggi(int16_t *pcm, size_t max)
{
    static int32_t grezzo[BLOCCO];
    static int continua;   // media lenta del segnale: toglie la componente continua del microfono
    const size_t n = max < BLOCCO ? max : BLOCCO;
    size_t byte = 0;
    if (i2s_channel_read(rx, grezzo, n * sizeof grezzo[0], &byte, 1000) != ESP_OK) return -1;
    const size_t letti = byte / sizeof grezzo[0];
    for (size_t i = 0; i < letti; i++) {
        const int x = grezzo[i] >> 8;               // 24 bit validi
        continua += (x - continua) >> 8;
        const int v = (x - continua) >> 6;          // 24 -> 16 bit con guadagno 4: il ciondolo sta lontano dalla bocca
        pcm[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
    }
    return (int)letti;
}

void microfono_ferma(void)
{
    if (rx) { i2s_channel_disable(rx); i2s_del_channel(rx); rx = NULL; }
    // Linee I2S a riposo prima di togliere l'alimentazione: un piedino alto alimenterebbe il microfono spento attraverso i
    // suoi diodi di protezione. gpio_reset_pin accende la resistenza verso il positivo: la si scambia con quella verso massa.
    const gpio_num_t linee[] = { GPIO_NUM_7, GPIO_NUM_8, GPIO_NUM_9 };
    for (int i = 0; i < 3; i++) {
        gpio_reset_pin(linee[i]);
        gpio_pullup_dis(linee[i]);
        gpio_pulldown_en(linee[i]);
    }
    gpio_set_level(ALIMENTAZIONE, 0);
}

void microfono_riposo(void)
{
    gpio_set_level(ALIMENTAZIONE, 0);
    gpio_hold_en(ALIMENTAZIONE);
}
