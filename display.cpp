#include <Arduino.h>
#include <LiquidCrystal.h>
#include "display.h"

// ─── Wiring LCD (4-bit mode) ──────────────────────────────────────────
// Questi pin sono scelti per non collidere con SPI (D10-D13) né con
// l'interrupt CAN (D2).
//
//   LCD pin  │ Arduino Nano
//   ─────────┼─────────────
//   RS       │ D3
//   EN       │ D4
//   D4       │ D5
//   D5       │ D6
//   D6       │ D7
//   D7       │ D8
//   RW       │ GND (write-only)
//   V0       │ potenziometro 10 kΩ (contrasto)
//   VSS, K   │ GND
//   VDD, A   │ 5V (A tramite resistenza 220 Ω)

static LiquidCrystal lcd(3, 4, 5, 6, 7, 8);  // RS, EN, D4, D5, D6, D7

// ─── Helpers ─────────────────────────────────────────────────────────

// Scrive una stringa su una riga dell'LCD, paddando con spazi fino a
// 16 caratteri per cancellare eventuali caratteri residui senza usare
// lcd.clear() (che richiede ~2 ms di attesa).
static void printRow(uint8_t row, const char *text) {
    lcd.setCursor(0, row);
    uint8_t len = 0;
    while (text[len] && len < 16) {
        lcd.write(text[len++]);
    }
    while (len++ < 16) lcd.write(' ');
}

// ─── Layout su 16×2 ──────────────────────────────────────────────────
//
//  Frame STD (ID a 11 bit, max 3 cifre hex):
//  ┌────────────────┐
//  │0x1A0[S]  DLC:8 │  ← riga 0
//  │01 FF A3 0C 00  │  ← riga 1 (max 5 byte)
//  └────────────────┘
//
//  Frame EXT (ID a 29 bit, max 8 cifre hex):
//  ┌────────────────┐
//  │0x18DAF110[E]8  │  ← riga 0 (spazio per DLC ridotto)
//  │01 FF A3 0C 00  │  ← riga 1 (max 5 byte)
//  └────────────────┘

static void buildRow0(const CanFrame *f, char *buf, uint8_t size) {
    if (f->extended)
        // "0x" + 8 cifre + "[E]" + DLC = 2+8+3+1 = 14, lascia 2 char
        snprintf(buf, size, "0x%08lX[E]%-2d",
                 (unsigned long)f->id, f->dlc);
    else
        // "0x" + 3 cifre + "[S]" + "  DLC:" + DLC = 16
        snprintf(buf, size, "0x%03lX[S]  DLC:%-2d",
                 (unsigned long)(f->id & 0x7FFul), f->dlc);
}

static void buildRow1(const CanFrame *f, char *buf, uint8_t size) {
    // Mostra al massimo 5 byte: "XX XX XX XX XX" = 14 char < 16
    buf[0] = '\0';
    char tmp[4];
    uint8_t shown = (f->dlc < 5) ? f->dlc : 5;
    for (uint8_t i = 0; i < shown; i++) {
        snprintf(tmp, sizeof(tmp), "%02X ", f->data[i]);
        strncat(buf, tmp, size - strlen(buf) - 1);
    }
}

// ─── API pubblica ─────────────────────────────────────────────────────

void initDisplay() {
    lcd.begin(16, 2);
    lcd.clear();
}

void displayFrame(const CanFrame *f) {
    char row[17];  // 16 char + '\0'

    buildRow0(f, row, sizeof(row));
    printRow(0, row);

    buildRow1(f, row, sizeof(row));
    printRow(1, row);
}

// Un frame CAN Classic porta al massimo 8 byte: un messaggio di testo più
// lungo arriva spezzato su più frame consecutivi (vedi scripts/can_demo.sh).
// Per usare tutta la riga da 16 colonne, i chunk vengono accoppiati: il
// primo di ogni coppia va nella metà sinistra, il secondo nella metà destra.
static char textHalf0[9] = "";
static char textHalf1[9] = "";
static uint8_t textNextHalf = 0;

static void copyChunk(char *dst, const uint8_t *src, uint8_t n) {
    if (n > 8) n = 8;
    for (uint8_t i = 0; i < n; i++) dst[i] = (char)src[i];
    dst[n] = '\0';
}

void displayText(const CanFrame *f) {
    printRow(0, "Messaggio testo:");

    if (textNextHalf == 0) {
        copyChunk(textHalf0, f->data, f->dlc);
        textHalf1[0] = '\0';  // nuova coppia: svuota la meta' destra
    } else {
        copyChunk(textHalf1, f->data, f->dlc);
    }
    textNextHalf ^= 1;

    char row[17];
    snprintf(row, sizeof(row), "%-8s%-8s", textHalf0, textHalf1);
    printRow(1, row);
}

void displayStatus(const char *l1, const char *l2) {
    printRow(0, l1);
    printRow(1, l2 ? l2 : "");
}
