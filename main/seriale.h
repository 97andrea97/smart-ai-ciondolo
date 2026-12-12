// Abbinamento col cavo USB-C: l'app sul PC manda righe JSON, il ciondolo risponde con righe che iniziano per "@@".
// Comandi: info, abbina (ponte, gettone, chiave, lung_pin), riavvia. Le risposte non ripetono mai gettone o chiave.
#pragma once

// cambiato: chiamata dopo un abbinamento riuscito (il ciondolo vibra), puo' essere NULL.
void seriale_avvia(void (*cambiato)(void));
