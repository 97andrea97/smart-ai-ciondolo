// Voce verso il PC: l'audio registrato parte a pezzi da 4 s, ognuno in IMA ADPCM a 4 bit (un quarto del PCM), come il Watcher
// e l'orologio (PROTOCOLLO.md del PC, "Voce dall'orologio" e "Audio leggero"). Il PC sa da quale dispositivo arriva la busta.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "ponte.h"

#define VOCE_HZ 16000
// Durata massima di una registrazione (60 s, come l'orologio: 1,92 MB nella PSRAM).
#define VOCE_MAX_S 60
// Sotto questa durata la pressione e' un tocco, non un messaggio: l'audio si butta.
#define VOCE_MIN_MS 500
// Campi in piu' dell'ultimo pezzo (comincia con la virgola; vuoto = niente).
#define VOCE_EXTRA_CAP 80

// Manda tutta la registrazione (mono, VOCE_HZ, 16 bit) a pezzi con lo stesso id. `extra` va solo nell'ultimo pezzo, o NULL.
ponte_esito_t voce_spedisci(const int16_t *pcm, size_t campioni, const char *extra);
