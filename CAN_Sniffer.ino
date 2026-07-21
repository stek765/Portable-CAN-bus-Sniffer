/*
 * CAN Bus Sniffer — Arduino Nano / ATmega328P
 *
 * MCP2515 (SPI):    CS=D10  INT=D2  SCK=D13  MOSI=D11  MISO=D12
 * LCD 16x2 (4-bit): RS=D3   EN=D4   D4=D5    D5=D6     D6=D7   D7=D8
 */

#include "can_frame.h"
#include "can_bus.h"
#include "display.h"
#include "serial_logger.h"

static CanFrame rxFrame;

void setup() {
    initLogger(115200);
    initDisplay();
    displayStatus("CAN Sniffer v1.0", "Avvio...");

    // Il retry loop sta qui e non in can_bus.cpp perché deve aggiornare il display.
    while (!initCAN()) {
        Serial.println(F("MCP2515: init fallita, retry in 500 ms..."));
        displayStatus("MCP2515", "Errore init!");
        delay(500);
    }

    attachCanInterrupt();

    Serial.println(F("MCP2515: OK a 500 kbps"));
    displayStatus("CAN Sniffer v1.0", "500 kbps - OK");
}

void loop() {
    if (!isFrameReady()) return;

    // Resettato prima di leggere: se la ISR scatta di nuovo durante la
    // lettura, il frame successivo non viene perso.
    clearFrameReady();

    while (canMessageAvailable()) {
        if (readCanFrame(&rxFrame)) {
            logFrame(&rxFrame);
            if (rxFrame.id == TEXT_MSG_ID) {
                displayText(&rxFrame);
            } else {
                displayFrame(&rxFrame);
            }
        }
    }
}
