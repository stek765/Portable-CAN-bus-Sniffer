#pragma once

#include "can_frame.h"

// Inizializza il MCP2515. Ritorna 1 se OK, 0 altrimenti (retry a carico del chiamante).
uint8_t initCAN();

// Attiva l'interrupt hardware sul pin INT. Da chiamare dopo initCAN().
void attachCanInterrupt();

uint8_t isFrameReady();
void clearFrameReady();

// 1 se c'è almeno un frame nel buffer RX del MCP2515.
uint8_t canMessageAvailable();

// Legge il prossimo frame disponibile e popola *f. Ritorna 0 se la lettura SPI fallisce.
uint8_t readCanFrame(CanFrame *f);
