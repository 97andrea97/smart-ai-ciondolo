// Batteria LiPo letta dal partitore sul piedino A0 (GPIO1): 1 Mohm + 1 Mohm con 100 nF, quindi la tensione vera e' il doppio.
#pragma once

typedef struct {
    int mv;         // tensione della batteria in millivolt, -1 se la lettura non riesce
    int percento;   // 0-100 (curva lineare fra 3300 e 4200 mV), -1 se la lettura non riesce
} batteria_t;

void batteria_leggi(batteria_t *b);
