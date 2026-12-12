// Tasto sul piedino D1 (GPIO2) verso massa, con la resistenza interna verso l'alto: premuto = livello basso. Sveglia dal sonno profondo.
#pragma once
#include <stdbool.h>

void tasto_avvia(void);
bool tasto_premuto(void);
// Aspetta che il tasto si rilasci, al massimo `ms`. Torna true se rilasciato.
bool tasto_attendi_rilascio(int ms);
// Il prossimo sonno profondo finisce quando il tasto viene premuto (va chiamata con il tasto rilasciato).
void tasto_prepara_sveglia(void);
