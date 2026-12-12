#include "voce.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "mbedtls/base64.h"

static const char *TAG = "voce";

// Un pezzo in salita: 4 s di audio.
#define PEZZO_CAMPIONI (4 * VOCE_HZ)
#define ADPCM_BYTE(n) ((n) == 0 ? 0 : 4 + (n) / 2)

// ---- IMA ADPCM (stesso algoritmo e tabelle del Watcher e di pc/adpcm.mjs) ---------------------------------------
// Formato di un pezzo: primo campione int16 little endian, indice del passo (0-88), 0, poi un nibble per campione dal
// secondo, prima il basso. L'indice e' nell'intestazione: i pezzi si decodificano uno per uno.
static const int16_t ADPCM_PASSI[] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
    130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060,
    1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
    7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767,
};
static const int8_t ADPCM_SALTI[] = { -1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8 };

static inline int stringi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

static uint8_t adpcm_codifica_uno(int *pred, int *ind, int s)
{
    int passo = ADPCM_PASSI[*ind];
    int diff = s - *pred;
    uint8_t cod = 0;
    if (diff < 0) { cod = 8; diff = -diff; }
    int vp = passo >> 3;
    if (diff >= passo) { cod |= 4; diff -= passo; vp += passo; }
    passo >>= 1;
    if (diff >= passo) { cod |= 2; diff -= passo; vp += passo; }
    passo >>= 1;
    if (diff >= passo) { cod |= 1; vp += passo; }
    *pred = stringi(cod & 8 ? *pred - vp : *pred + vp, -32768, 32767);
    *ind = stringi(*ind + ADPCM_SALTI[cod], 0, 88);
    return cod;
}

// n campioni -> ADPCM_BYTE(n) byte in `d`. `ind` entra con l'indice di partenza ed esce con quello finale.
static size_t adpcm_codifica(const int16_t *x, size_t n, uint8_t *ind, uint8_t *d)
{
    if (n == 0) return 0;
    const size_t lung = ADPCM_BYTE(n);
    memset(d, 0, lung);
    int pred = x[0], i = *ind;
    d[0] = (uint8_t)(pred & 0xFF);
    d[1] = (uint8_t)((pred >> 8) & 0xFF);
    d[2] = (uint8_t)i;
    for (size_t k = 1; k < n; k++) {
        const uint8_t c = adpcm_codifica_uno(&pred, &i, x[k]);
        d[4 + ((k - 1) >> 1)] |= ((k - 1) & 1) ? (uint8_t)(c << 4) : c;
    }
    *ind = (uint8_t)i;
    return lung;
}

// ---- pezzi verso il PC --------------------------------------------------------------------------------------------

ponte_esito_t voce_spedisci(const int16_t *pcm, size_t campioni, const char *extra)
{
    if (campioni == 0) return PONTE_ERRORE;
    const size_t cap = 4 * ((ADPCM_BYTE(PEZZO_CAMPIONI) + 2) / 3) + 160 + VOCE_EXTRA_CAP;
    char *json = heap_caps_malloc(cap, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    uint8_t *adpcm = heap_caps_malloc(ADPCM_BYTE(PEZZO_CAMPIONI), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ponte_esito_t esito = PONTE_ERRORE;
    if (json && adpcm) {
        char r[9];
        snprintf(r, sizeof r, "%08lx", (unsigned long)esp_random());   // id della registrazione, non un segreto
        uint8_t ind = 0;
        int i = 0;
        for (size_t da = 0; da < campioni; da += PEZZO_CAMPIONI, i++) {
            const size_t n = campioni - da < PEZZO_CAMPIONI ? campioni - da : PEZZO_CAMPIONI;
            const bool fine = da + n >= campioni;
            const size_t lung = adpcm_codifica(pcm + da, n, &ind, adpcm);
            int h = snprintf(json, cap, "{\"t\":\"voce\"%s,\"r\":\"%s\",\"i\":%d,\"fine\":%s,\"hz\":%d,\"cod\":\"ima\",\"n\":%u,\"pcm\":\"",
                             fine && extra ? extra : "", r, i, fine ? "true" : "false", VOCE_HZ, (unsigned)n);
            size_t scritti = 0;
            if (h < 0 || (size_t)h >= cap || mbedtls_base64_encode((unsigned char *)json + h, cap - (size_t)h - 3, &scritti, adpcm, lung) != 0) {
                esito = PONTE_ERRORE;
                break;
            }
            memcpy(json + h + scritti, "\"}", 3);
            esito = ponte_manda(json, (size_t)h + scritti + 2);
            if (esito != PONTE_OK) { ESP_LOGW(TAG, "pezzo %d perso (esito %d)", i + 1, (int)esito); break; }
        }
    } else {
        ESP_LOGE(TAG, "memoria per il pezzo");
    }
    free(json);
    free(adpcm);
    return esito;
}
