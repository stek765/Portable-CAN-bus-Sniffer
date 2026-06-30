#include <Arduino.h>
#include "serial_logger.h"

void initLogger(unsigned long baud) {
    Serial.begin(baud);
    Serial.println(F("=== CAN Bus Sniffer ==="));
    Serial.println(F("Formato: ID:0x... [STD|EXT] DLC:N DATA:XX XX ..."));
}

void logFrame(const CanFrame *f) {
    Serial.print(F("ID:0x"));
    // Maschera i bit sopra l'11° per frame Standard: precauzione contro
    // eventuali artefatti della libreria mcp_can su certi moduli.
    Serial.print(f->extended ? f->id : (f->id & 0x7FFul), HEX);
    Serial.print(f->extended ? F(" [EXT]") : F(" [STD]"));
    Serial.print(F(" DLC:"));
    Serial.print(f->dlc);
    Serial.print(F(" DATA:"));
    for (uint8_t i = 0; i < f->dlc; i++) {
        if (f->data[i] < 0x10) Serial.print('0');
        Serial.print(f->data[i], HEX);
        if (i < f->dlc - 1) Serial.print(' ');
    }
    Serial.println();
}
