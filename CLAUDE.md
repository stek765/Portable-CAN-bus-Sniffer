# Portable CAN Bus Sniffer — Note di progetto

Vedi `README.md` per wiring completo, layout LCD e dettagli firmware. Questo file tiene traccia di obiettivo, hardware scelto e stato di avanzamento tra una sessione e l'altra.

## Obiettivo

CAN bus sniffer portatile:
1. Modulo **MCP2515** legge i frame dal bus CAN (SPI).
2. Li passa via SPI/interrupt ad **Arduino** (Nano/Uno).
3. Arduino parsa i frame e li mostra su **LCD 16×2** (quello del kit Arduino Uno).

## Hardware scelto

| Componente | Modello | Note |
|---|---|---|
| Modulo CAN (embedded, verso Arduino) | MCP2515 + TJA1050, SPI — silkscreen **HW-184** | es. AZDelivery MCP2515 CAN Bus Shield |
| MCU | Arduino Nano (ATmega328P) o Uno | |
| Display | LCD 16×2 HD44780, 4-bit mode | |
| Dongle USB-CAN (lato PC/Linux) | **DSD TECH SH-C30A** | chip STM32F072C8T6, firmware Candlelight, SocketCAN su Linux, derivato dal progetto open source Canable. Usato come analizzatore/riferimento sul PC (Cangaroo, can-utils) |

Materiale locale sul dongle SH-C30A in `docs/SH-C30A/`: schematico, BOM, gerber, zadig (driver Windows), cangaroo-win32.

## Metodo di debug

Quando qualcosa non funziona (es. Arduino non riceve frame dal bus), procedere **una variabile alla volta**:
- cambiare/testare un solo elemento per volta (es. solo il cristallo, solo il wiring, solo il bitrate)
- verificare il risultato prima di introdurre un'altra modifica
- non sommare più ipotesi/fix nello stesso test, altrimenti non si capisce quale modifica ha causato quale effetto

## Stato avanzamento

- **2026-07-03**: SocketCAN/can-utils installati su Linux, la chiavetta SH-C30A viene rilevata correttamente dal sistema. Prossimo step: cablare il modulo HW-184 (MCP2515) all'Arduino secondo lo schema in README.md, poi collegare l'LCD.
- **2026-07-19**: Risolto il bug che impediva ogni comunicazione sul bus reale — il modulo HW-184 monta un cristallo da **8 MHz** (come da default README), ma il firmware era stato messo temporaneamente a `MCP_16MHZ` durante una sessione di debug precedente. Il mismatch di clock sballava i bit-timing e mandava il bus in error-passive (migliaia di errori/sec, 0 frame TX riusciti). Ripristinato `MCP_8MHZ`, rimosso tutto il codice di debug (flood-test TX, bypass dell'interrupt, contatori). Sistema validato end-to-end: MCP2515 ↔ Arduino ↔ LCD/Serial, bidirezionale (PC→Arduino e Arduino→PC via dongle SH-C30A), interrupt-driven, a **500 kbps** (bitrate finale, non più il 125 kbps di debug). Progetto funzionante.
  - Aggiunta modalità "messaggio testo": ID CAN riservato `0x700` (`TEXT_MSG_ID` in `can_frame.h`) il cui payload viene mostrato come testo ASCII sull'LCD invece che in hex. Poiché il DLC massimo su CAN Classic è 8 byte, i messaggi più lunghi vengono spezzati in chunk da 8 caratteri (vedi `scripts/can_demo.sh`) e l'Arduino li accoppia (`displayText()` in `display.cpp`) per riempire l'intera riga da 16 colonne — il primo chunk della coppia va a sinistra, il secondo a destra.
  - Aggiunto `scripts/can_demo.sh`: script interattivo lato PC che attiva `can0` a 500 kbps e offre un menu per inviare frame di test casuali o messaggi di testo. Va lanciato in un terminale vero (serve la password sudo per `ip link`, non funziona in sessioni non interattive).

## Link di riferimento

- Modulo MCP2515 (AZDelivery, Amazon.it): https://www.amazon.it/AZDelivery-MCP2515-Compatible-Arduino-Included/dp/B086TXSFD8
- SH-C30A — pagina prodotto (DSD Tech / deshide): https://www.deshide.com/product-details_SH-C30A.html
