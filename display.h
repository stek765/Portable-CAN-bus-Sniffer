#pragma once

#include "can_frame.h"

// Inizializza l'LCD 16x2. Da chiamare in setup() prima di qualsiasi
// altra funzione del modulo.
void initDisplay();

// Aggiorna il display con i dati del frame ricevuto.
// Riga 0: ID esadecimale + tipo [S]/[E] + DLC
// Riga 1: primi 5 byte del payload in hex (max che entra su 16 colonne)
void displayFrame(const CanFrame *f);

// Mostra il payload di un frame con ID == TEXT_MSG_ID come testo ASCII
// invece che in esadecimale. DLC massimo su CAN Classic è 8, quindi i
// messaggi più lunghi arrivano a coppie di frame: il primo riempie la
// metà sinistra della riga 1, il secondo la metà destra (16 char totali).
void displayText(const CanFrame *f);

// Mostra un messaggio di stato a due righe (l2 può essere NULL).
// Usato durante l'avvio e in caso di errori di inizializzazione.
void displayStatus(const char *l1, const char *l2);
