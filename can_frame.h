#pragma once

#include <stdint.h>

// Rappresentazione di un singolo frame CAN Classic (non FD).
// Usata come tipo di scambio tra i moduli can_bus, display e serial_logger.
struct CanFrame {
    uint32_t id;        // 11 bit [STD] o 29 bit [EXT]
    uint8_t  dlc;       // Data Length Code, 0-8
    uint8_t  data[8];   // payload
    uint8_t  extended;  // 1 = frame Extended a 29 bit
};

// ID standard riservato ai messaggi di testo (demo/test): il payload viene
// interpretato come caratteri ASCII invece che come dati binari grezzi.
static const uint32_t TEXT_MSG_ID = 0x700;
