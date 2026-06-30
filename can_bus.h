#pragma once

#include "can_frame.h"

// Tenta una singola inizializzazione del MCP2515.
// Ritorna 1 se il chip risponde e la modalità NORMAL è attiva.
// Il retry loop (con eventuale feedback sul display) appartiene a setup().
uint8_t initCAN();

// Attiva l'interrupt hardware sul pin INT del MCP2515.
// Da chiamare dopo initCAN(), una sola volta.
void attachCanInterrupt();

// Accessori al flag volatile condiviso con la ISR.
uint8_t isFrameReady();
void clearFrameReady();

// Wrapper su can.checkReceive(): 1 se c'è almeno un frame nel buffer RX.
uint8_t canMessageAvailable();

// Legge il prossimo frame dal buffer MCP2515 e popola *f.
// Ritorna 0 se la lettura SPI fallisce.
uint8_t readCanFrame(CanFrame *f);
