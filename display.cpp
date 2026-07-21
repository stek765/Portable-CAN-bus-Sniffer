#include <Arduino.h>
#include <LiquidCrystal.h>
#include "display.h"

// RS=D3 EN=D4 D4=D5 D5=D6 D6=D7 D7=D8 (RW a GND, scelti per non collidere
// con SPI D10-D13 e l'interrupt CAN su D2 — vedi README).
static LiquidCrystal lcd(3, 4, 5, 6, 7, 8);

// Scrive una riga paddando a 16 char con spazi, invece di usare lcd.clear()
// (che richiede ~2 ms).
static void printRow(uint8_t row, const char *text) {
    lcd.setCursor(0, row);
    uint8_t len = 0;
    while (text[len] && len < 16) {
        lcd.write(text[len++]);
    }
    while (len++ < 16) lcd.write(' ');
}

// Riga 0: "0x1A0[S]  DLC:8" (standard) o "0x18DAF110[E]8" (extended, meno
// spazio per il DLC). Riga 1: dati in hex.
static void buildRow0(const CanFrame *f, char *buf, uint8_t size) {
    if (f->extended)
        snprintf(buf, size, "0x%08lX[E]%-2d",
                 (unsigned long)f->id, f->dlc);
    else
        snprintf(buf, size, "0x%03lX[S]  DLC:%-2d",
                 (unsigned long)(f->id & 0x7FFul), f->dlc);
}

static void buildRow1(const CanFrame *f, char *buf, uint8_t size) {
    // Max 5 byte mostrati: "XX XX XX XX XX " sono già 15 dei 16 char disponibili.
    buf[0] = '\0';
    char tmp[4];
    uint8_t shown = (f->dlc < 5) ? f->dlc : 5;
    for (uint8_t i = 0; i < shown; i++) {
        snprintf(tmp, sizeof(tmp), "%02X ", f->data[i]);
        strncat(buf, tmp, size - strlen(buf) - 1);
    }
}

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

// DLC max 8 byte: un messaggio testo più lungo arriva su più frame
// (vedi scripts/can_demo.sh). I chunk si accoppiano due a due per
// riempire l'intera riga: primo chunk a sinistra, secondo a destra.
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
