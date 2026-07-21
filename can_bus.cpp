#include <Arduino.h>
#include <SPI.h>
#include <mcp_can.h>
#include "can_bus.h"

static const uint8_t CS_PIN  = 10;  // Chip Select MCP2515
static const uint8_t INT_PIN =  2;  // INT MCP2515 -> INT0

static MCP_CAN can(CS_PIN);

// volatile: scritta nella ISR, letta nel loop principale.
static volatile uint8_t _frameReady = 0;

static void onCanInterrupt() {
    _frameReady = 1;
}

uint8_t initCAN() {
    // MCP_ANY = nessun filtro, accetta tutti gli ID. Cristallo modulo: 8 MHz.
    if (can.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ) != CAN_OK) return 0;

    if (can.setMode(MCP_NORMAL) != MCP2515_OK) return 0;
    return 1;
}

void attachCanInterrupt() {
    pinMode(INT_PIN, INPUT);
    attachInterrupt(digitalPinToInterrupt(INT_PIN), onCanInterrupt, FALLING);
}

uint8_t isFrameReady() {
    return _frameReady;
}

void clearFrameReady() {
    _frameReady = 0;
}

uint8_t canMessageAvailable() {
    return can.checkReceive() == CAN_MSGAVAIL;
}

uint8_t readCanFrame(CanFrame *f) {
    uint32_t id;
    uint8_t  ext;
    uint8_t  len;
    uint8_t  buf[8];

    if (can.readMsgBuf(&id, &ext, &len, buf) != CAN_OK) return 0;

    f->id       = id;
    f->dlc      = (len > 8) ? 8 : len;  // DLC max = 8 per CAN Classic
    f->extended = ext;
    memcpy(f->data, buf, f->dlc);
    return 1;
}
