#pragma once

#include "can_frame.h"

// Inizializza l'LCD 16x2. Da chiamare in setup() prima di qualsiasi
// altra funzione del modulo.
void initDisplay();

// Aggiorna il display con i dati del frame ricevuto.
// Riga 0: ID esadecimale + tipo [S]/[E] + DLC
// Riga 1: primi 5 byte del payload in hex (max che entra su 16 colonne)
void displayFrame(const CanFrame *f);

// Mostra un messaggio di stato a due righe (l2 può essere NULL).
// Usato durante l'avvio e in caso di errori di inizializzazione.
void displayStatus(const char *l1, const char *l2);
