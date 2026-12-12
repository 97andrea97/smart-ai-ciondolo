// Spedizione al ponte (e da li' al PC) di un messaggio JSON: si sigilla in una busta (AES-256-GCM, PROTOCOLLO.md) e la
// porta il telefono via Bluetooth. Il ciondolo non ha wifi: se il telefono non risponde il messaggio e' perso.
#pragma once
#include <stddef.h>

typedef enum {
    PONTE_OK,
    PONTE_NON_ABBINATO,     // manca ponte, gettone o chiave: serve l'abbinamento col cavo
    PONTE_NESSUN_TELEFONO,  // telefono non collegato o senza internet: niente e' partito
    PONTE_PC_SPENTO,        // il ponte non ha trovato il PC (503) o non c'e' posto (204)
    PONTE_RIFIUTATO,        // gettone non accettato (401)
    PONTE_ERRORE,           // altro, anche telefono perso dopo l'invio
} ponte_esito_t;

ponte_esito_t ponte_manda(const char *json, size_t lung);
