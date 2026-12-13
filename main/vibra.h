// Motore a vibrazione sul piedino D3 (GPIO4), con resistenza da 1 kohm, transistor BC337 e 100 kohm fra base e massa
// (motore fermo mentre il piedino e' libero, all'avvio e in scrittura). Segnali: un tocco corto alla
// pressione, due colpi corti = voce partita, un colpo lungo = errore.
#pragma once

void vibra_avvia(void);
// n colpi da `ms` millisecondi, con 120 ms di pausa fra l'uno e l'altro.
void vibra(int n, int ms);
// Spegne e blocca il piedino per il sonno profondo.
void vibra_riposo(void);
