// Memoria permanente del ciondolo (NVS, spazio "smartai"). Dopo l'abbinamento col cavo: indirizzo del ponte, gettone, chiave
// delle buste e contatore. Niente di questo e' nel codice: lo scrive l'app dal PC attraverso il cavo (seriale.c).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

void memoria_avvia(void);
bool memoria_abbinato(void);
// Abbinamento: sostituisce ponte, gettone e chiave, azzera il contatore. lung_pin (4-8) e' deciso dal PC: si ricorda soltanto.
bool memoria_abbina(const char *ponte, const char *gettone_hex, const uint8_t chiave[32], int lung_pin);
bool memoria_ponte(char *url, size_t cap);
bool memoria_gettone(char *hex, size_t cap);
bool memoria_chiave(uint8_t chiave[32]);
// Contatore delle buste: cresce e si salva PRIMA di spedire (PROTOCOLLO.md). 0 = non salvato: non si spedisce.
uint64_t memoria_contatore_nuovo(void);
