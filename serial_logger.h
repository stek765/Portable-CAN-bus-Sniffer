#pragma once

#include "can_frame.h"

// Apre la porta seriale al baud rate indicato e stampa l'intestazione.
void initLogger(unsigned long baud);

// Serializza un frame CAN su Serial nel formato:
//   ID:0x... [STD|EXT] DLC:N DATA:XX XX XX ...
void logFrame(const CanFrame *f);
