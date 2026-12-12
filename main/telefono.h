// Collegamento Bluetooth col telefono (servizio e pacchetti in PROTOCOLLO.md del PC, "Bluetooth col telefono").
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Avvia NimBLE e l'annuncio come periferica "smart-ai ciondolo". Abbinamento senza codice (Just Works), ricordato nella NVS.
void telefono_avvia(void);
// true se il telefono e' collegato, abbinato, cifrato e in ascolto: le buste possono passare di li'.
bool telefono_pronto(void);

// Esiti di telefono_manda oltre allo stato HTTP che il telefono ha avuto dal ponte (200, 204, 401, 503...).
#define TELEFONO_NON_PRONTO      (-1)   // non collegato: niente e' partito
#define TELEFONO_NON_CONSEGNATO  (-2)   // il telefono non ha confermato di aver ricevuto: niente e' partito
#define TELEFONO_PERSO           (-3)   // il telefono aveva ricevuto, poi si e' perso: la busta puo' essere arrivata al PC
#define TELEFONO_SENZA_INTERNET  0      // il telefono non ha raggiunto il ponte: niente e' partito
#define TELEFONO_ERRORE_DOPO     1      // il telefono ha perso il ponte dopo aver spedito: la busta puo' essere arrivata

// Passa una busta al telefono, che la spedisce a `base`/o/invia col gettone e, se `attendi`, ritira la risposta per al massimo
// `attesa_ms`. Mette in `risposta` il corpo che il telefono ha avuto e in `*letti` la sua lunghezza. Restituisce lo stato HTTP
// o uno dei codici sopra. Una sola alla volta.
int telefono_manda(const char *base, const char *gettone, const uint8_t *busta, size_t lung, bool attendi, uint32_t attesa_ms,
                   uint8_t *risposta, size_t cap, int *letti);
