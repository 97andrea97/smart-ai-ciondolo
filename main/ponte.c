#include "ponte.h"
#include "memoria.h"
#include "telefono.h"
#include <stdlib.h>
#include <string.h>
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "mbedtls/gcm.h"

static const char *TAG = "ponte";

#define DIR_CIONDOLO 0x4F   // prima meta' del nonce: direzione dispositivo -> PC (come l'orologio, PROTOCOLLO.md)
#define ATTESA_MS    25000

// Busta: nonce(12) | testo cifrato | sigillo(16). Nonce: direzione, tre zeri, contatore a 8 byte (big endian).
static int sigilla(const uint8_t chiave[32], uint64_t contatore, const char *json, size_t lung, uint8_t *fuori, size_t cap)
{
    if (12 + lung + 16 > cap) return -1;
    memset(fuori, 0, 12);
    fuori[0] = DIR_CIONDOLO;
    for (int i = 0; i < 8; i++) fuori[4 + i] = (uint8_t)(contatore >> (56 - 8 * i));
    mbedtls_gcm_context g;
    mbedtls_gcm_init(&g);
    int e = mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, chiave, 256);
    if (e == 0) e = mbedtls_gcm_crypt_and_tag(&g, MBEDTLS_GCM_ENCRYPT, lung, fuori, 12, NULL, 0,
                                              (const uint8_t *)json, fuori + 12, 16, fuori + 12 + lung);
    mbedtls_gcm_free(&g);
    return e == 0 ? (int)(12 + lung + 16) : -1;
}

ponte_esito_t ponte_manda(const char *json, size_t lung_json)
{
    char base[160], gettone[65];
    uint8_t chiave[32];
    if (!memoria_ponte(base, sizeof base) || !memoria_gettone(gettone, sizeof gettone) || !memoria_chiave(chiave))
        return PONTE_NON_ABBINATO;
    const size_t cap = 12 + lung_json + 16;
    uint8_t *busta = heap_caps_malloc(cap, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ponte_esito_t esito = PONTE_ERRORE;
    int stato = TELEFONO_NON_PRONTO;
    // Il contatore si salva prima di spedire; 0 = non salvato, quindi non si spedisce (PROTOCOLLO.md).
    uint64_t contatore = busta ? memoria_contatore_nuovo() : 0;
    int lung = contatore ? sigilla(chiave, contatore, json, lung_json, busta, cap) : -1;
    memset(chiave, 0, sizeof chiave);
    if (lung > 0) {
        // Non si aspetta una risposta del PC: basta che il ponte abbia accettato il messaggio (200).
        uint8_t risposta[64];
        int letti = 0;
        stato = telefono_manda(base, gettone, busta, (size_t)lung, false, ATTESA_MS, risposta, sizeof risposta, &letti);
        if (stato == 200) esito = PONTE_OK;
        else if (stato == 204 || stato == 503) esito = PONTE_PC_SPENTO;
        else if (stato == 401) esito = PONTE_RIFIUTATO;
        else if (stato == TELEFONO_NON_PRONTO || stato == TELEFONO_NON_CONSEGNATO || stato == TELEFONO_SENZA_INTERNET)
            esito = PONTE_NESSUN_TELEFONO;
    }
    ESP_LOGI(TAG, "stato %d, esito %d", stato, (int)esito);
    free(busta);
    return esito;
}
