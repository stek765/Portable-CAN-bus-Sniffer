/*
 * CAN Bus Sniffer — Arduino Nano / ATmega328P
 *
 * Hardware:
 *   MCP2515 (SPI)   CS=D10  INT=D2  SCK=D13  MOSI=D11  MISO=D12
 *   LCD 16x2 (4bit) RS=D3   EN=D4   D4=D5   D5=D6   D6=D7   D7=D8
 *                   RW=GND  V0=potenziometro 10kΩ
 *
 * Librerie (Library Manager):
 *   mcp_can      — Seeed Studio
 *   LiquidCrystal — Arduino (built-in)
 *
 * Struttura moduli:
 *   can_frame.h          tipo condiviso CanFrame
 *   can_bus.h/cpp        MCP2515, ISR, lettura frame
 *   display.h/cpp        LCD 16x2 LiquidCrystal
 *   serial_logger.h/cpp  output su porta seriale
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

    // initCAN() tenta una singola inizializzazione.
    // Il retry loop vive qui — così can_bus non conosce il display.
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

    // Reset anticipato: se la ISR scatta durante la lettura del buffer,
    // risetta il flag a true → il frame non viene perso al ciclo successivo.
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
