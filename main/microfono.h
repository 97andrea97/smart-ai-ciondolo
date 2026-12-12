// Microfono INMP441 su I2S: SCK D8 (GPIO7), WS D9 (GPIO8), SD D10 (GPIO9), alimentato dal piedino D4 (GPIO5), L/R a massa
// (canale sinistro). 16 kHz, 16 bit, mono.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Accende il microfono e apre l'I2S; scarta i primi 250 ms, in cui il microfono si sveglia.
bool microfono_avvia(void);
// Legge fino a `max` campioni; torna quanti, o -1 se la lettura fallisce.
int microfono_leggi(int16_t *pcm, size_t max);
// Chiude l'I2S e spegne il microfono.
void microfono_ferma(void);
// Spegne il piedino di alimentazione e lo blocca per il sonno profondo.
void microfono_riposo(void);
