#include "batteria.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

#define CANALE   ADC_CHANNEL_0   // GPIO1 e' il canale 0 dell'ADC1 sull'ESP32-S3
#define LETTURE  16
#define MV_VUOTA 3300
#define MV_PIENA 4200

void batteria_leggi(batteria_t *b)
{
    b->mv = b->percento = -1;
    adc_oneshot_unit_handle_t adc;
    const adc_oneshot_unit_init_cfg_t unita = { .unit_id = ADC_UNIT_1 };
    if (adc_oneshot_new_unit(&unita, &adc) != ESP_OK) return;
    const adc_oneshot_chan_cfg_t canale = { .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT };
    adc_cali_handle_t cali = NULL;
    const adc_cali_curve_fitting_config_t cfg = { .unit_id = ADC_UNIT_1, .chan = CANALE, .atten = ADC_ATTEN_DB_12,
                                                  .bitwidth = ADC_BITWIDTH_DEFAULT };
    if (adc_oneshot_config_channel(adc, CANALE, &canale) == ESP_OK && adc_cali_create_scheme_curve_fitting(&cfg, &cali) == ESP_OK) {
        int somma = 0, n = 0, mv;
        for (int i = 0; i < LETTURE; i++) {
            int grezzo;
            if (adc_oneshot_read(adc, CANALE, &grezzo) == ESP_OK && adc_cali_raw_to_voltage(cali, grezzo, &mv) == ESP_OK) { somma += mv; n++; }
        }
        if (n > 0) {
            b->mv = 2 * somma / n;   // partitore 1:2
            const int p = (b->mv - MV_VUOTA) * 100 / (MV_PIENA - MV_VUOTA);
            b->percento = p < 0 ? 0 : p > 100 ? 100 : p;
        }
        adc_cali_delete_scheme_curve_fitting(cali);
    }
    adc_oneshot_del_unit(adc);
}
