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
