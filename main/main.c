// Ciondolo smart-AI: tieni premuto il tasto e parla, rilascia e la voce va al telefono (Bluetooth), che la porta al ponte e al PC.
// Il resto del tempo dorme (sonno profondo): il tasto lo sveglia. Niente schermo, niente altoparlante, niente wifi.
//
// Se il telefono non risponde (non collegato, senza internet, perso) la voce e' PERSA: una vibrazione lunga dice l'errore.
// Non c'e' un piano B sulla wifi, e non si tiene la registrazione per riprovare: il dispositivo e' pensato per la tasca.
//
// Dopo un risveglio dal tasto: registra, manda, dorme. Dopo un'accensione o un riavvio (per esempio il cavo USB inserito):
// per ABBINAMENTO_S secondi resta sveglio con il cavo seriale e il Bluetooth, per l'abbinamento dal PC e dal telefono.
#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "batteria.h"
#include "memoria.h"
#include "microfono.h"
#include "seriale.h"
#include "tasto.h"
#include "telefono.h"
#include "vibra.h"
#include "voce.h"

static const char *TAG = "ciondolo";

#define ABBINAMENTO_S   120
#define ATTESA_TELEFONO_MS 8000
#define MAX_CAMPIONI    ((size_t)VOCE_MAX_S * VOCE_HZ)

static void dormi(void)
{
    tasto_attendi_rilascio(60000);   // se il tasto e' ancora premuto il sonno finirebbe subito
    vTaskDelay(pdMS_TO_TICKS(50));
    vibra_riposo();
    microfono_riposo();
    gpio_deep_sleep_hold_en();
    tasto_prepara_sveglia();
    esp_deep_sleep_start();
}

static void abbinato(void) { vibra(1, 200); }

static void modalita_abbinamento(void)
{
    telefono_avvia();
    seriale_avvia(abbinato);
    vibra(1, 150);
    ESP_LOGI(TAG, "abbinamento: sveglio per %d s", ABBINAMENTO_S);
    vTaskDelay(pdMS_TO_TICKS(ABBINAMENTO_S * 1000));
}

static void modalita_voce(void)
{
    if (!tasto_premuto()) return;   // risveglio senza tasto: niente da fare
    int16_t *pcm = heap_caps_malloc(MAX_CAMPIONI * sizeof *pcm, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!pcm || !microfono_avvia()) { ESP_LOGE(TAG, "microfono o memoria"); vibra(1, 700); free(pcm); return; }
    vibra(1, 40);
    size_t n = 0;
    int rilasciato = 0;
    while (n < MAX_CAMPIONI && rilasciato < 2) {
        const int l = microfono_leggi(pcm + n, MAX_CAMPIONI - n);
        if (l < 0) break;
        n += (size_t)l;
        rilasciato = tasto_premuto() ? 0 : rilasciato + 1;   // due letture di fila (32 ms) contro i rimbalzi
    }
    microfono_ferma();
    if (n * 1000 / VOCE_HZ < VOCE_MIN_MS) { free(pcm); return; }   // un tocco, non un messaggio

    if (!memoria_abbinato()) { ESP_LOGW(TAG, "non abbinato"); vibra(1, 700); free(pcm); return; }
    telefono_avvia();
    for (int t = 0; !telefono_pronto() && t < ATTESA_TELEFONO_MS; t += 100) vTaskDelay(pdMS_TO_TICKS(100));

    batteria_t b;
    batteria_leggi(&b);
    char extra[VOCE_EXTRA_CAP];
    snprintf(extra, sizeof extra, ",\"batt\":{\"p\":%d,\"mv\":%d,\"v\":\"%.24s\"}", b.percento, b.mv, esp_app_get_description()->version);

    const ponte_esito_t esito = voce_spedisci(pcm, n, extra);
    free(pcm);
    ESP_LOGI(TAG, "voce di %u campioni, esito %d", (unsigned)n, (int)esito);
    if (esito == PONTE_OK) vibra(2, 80); else vibra(1, 700);   // errore: la voce e' persa
}

void app_main(void)
{
    const esp_sleep_wakeup_cause_t causa = esp_sleep_get_wakeup_cause();
    gpio_deep_sleep_hold_dis();
    memoria_avvia();
    tasto_avvia();
    vibra_avvia();
    if (causa == ESP_SLEEP_WAKEUP_EXT0) modalita_voce(); else modalita_abbinamento();
    dormi();
}
