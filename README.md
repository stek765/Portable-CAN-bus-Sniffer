# Portable CAN Bus Sniffer

![License](https://img.shields.io/badge/License-MIT-yellow.svg)
![platform](https://img.shields.io/badge/platform-Arduino%20%7C%20Linux-blue)
![C++](https://img.shields.io/badge/C%2B%2B-11-blue)

Sniffer CAN bus portatile basato su Arduino: legge i frame da un bus CAN reale tramite un modulo MCP2515 e li mostra in tempo reale su un display LCD 16×2 e su seriale, senza bisogno di un PC collegato durante l'uso. Un secondo strumento (dongle USB-CAN sul PC) viene usato solo in fase di sviluppo/test per generare traffico CAN e validare il funzionamento.

## Obiettivo

1. Il modulo **MCP2515** legge i frame dal bus CAN (via SPI) e segnala ad Arduino l'arrivo di un nuovo frame tramite un interrupt hardware.
2. **Arduino** legge il frame, lo interpreta (ID, DLC, payload) e lo mostra su **LCD 16×2** e sulla porta seriale.
3. Un **dongle USB-CAN** collegato al PC (SocketCAN, Linux) viene usato per generare traffico CAN di test durante lo sviluppo — non è necessario per il funzionamento finale del dispositivo.

## Come è fatto

```mermaid
flowchart LR
    subgraph PC_SIDE["PC (Linux + SocketCAN)"]
        PC["candump / cansend<br/>scripts/can_demo.sh"]
        SH["Dongle USB-CAN<br/>SH-C30A"]
        PC -->|USB| SH
    end

    subgraph DEVICE["Sniffer portatile (su breadboard)"]
        ARD["Arduino Nano / Uno<br/>ATmega328P"]
        MCP["Modulo MCP2515 + TJA1050<br/>(HW-184)"]
        LCD["LCD 16x2<br/>HD44780"]

        ARD <-->|"SPI: CS SCK MOSI MISO<br/>+ interrupt INT"| MCP
        ARD -->|"4-bit: RS EN D4-D7"| LCD
    end

    SH <==>|"CAN H / CAN L / GND<br/>+ terminazione 120 Ω x2"| MCP
    ARD -.->|"USB seriale, 115200 baud"| PC
```

## Componenti

| Componente | Cos'è | Perché serve |
|---|---|---|
| **Arduino Nano/Uno** (ATmega328P) | Microcontrollore 8-bit con SPI, interrupt esterni e I/O digitali | È il "cervello" del sistema: legge i frame dal MCP2515 via SPI, li interpreta e pilota il display. Non ha un controller CAN integrato, da qui la necessità del modulo MCP2515. |
| **Modulo MCP2515 + TJA1050** (HW-184) | Controller CAN (MCP2515, comunica via SPI) abbinato a un transceiver CAN (TJA1050, adatta i livelli logici ai segnali differenziali CAN H/CAN L) | Arduino non può collegarsi direttamente a un bus CAN: il MCP2515 gestisce il protocollo (arbitraggio, ACK, CRC, bit-timing) e il TJA1050 fa da interfaccia elettrica verso il bus fisico. |
| **LCD 16×2** (HD44780, modalità 4-bit) | Display alfanumerico a caratteri, 2 righe da 16 colonne | Permette di leggere i frame ricevuti direttamente sul dispositivo, senza dover tenere un PC collegato — è quello che rende lo sniffer "portatile". |
| **Breadboard** | Basetta di prototipazione senza saldature | Collega elettricamente Arduino, modulo MCP2515 e LCD (alimentazione 5V/GND condivisa + segnali), permettendo di modificare il cablaggio durante lo sviluppo. |
| **Dongle USB-CAN SH-C30A** (STM32F072, firmware Candlelight) | Interfaccia USB-CAN riconosciuta da Linux come dispositivo SocketCAN standard | Usato solo lato PC per generare traffico CAN di test (`cansend`) e validare che lo sniffer riceva/mostri i frame correttamente — sostituisce un vero bus veicolare durante lo sviluppo. |

## Wiring

### Arduino ↔ MCP2515 (SPI)

```
Arduino Nano          MCP2515 Module
────────────          ──────────────
D10 (SS)    ────────► CS
D11 (MOSI)  ────────► SI
D12 (MISO)  ◄──────── SO
D13 (SCK)   ────────► SCK
D2  (INT0)  ◄──────── INT
5V          ────────► VCC
GND         ────────► GND
```

### Arduino ↔ LCD 16×2 (4-bit mode)

Il LCD è wired in **4-bit mode** per non entrare in conflitto con il bus SPI (D10–D13) e l'interrupt CAN (D2). Usa i pin D3–D8.

```
Arduino Nano          LCD 16×2
────────────          ────────
D3          ────────► RS
GND         ────────► RW   (write-only, a GND)
D4          ────────► EN
D5          ────────► D4
D6          ────────► D5
D7          ────────► D6
D8          ────────► D7
5V ──[220Ω]─────────► A    (backlight +)
GND         ────────► K    (backlight −)
5V          ────────► VDD
GND         ────────► VSS
pot. 10kΩ   ────────► V0   (contrasto — cursore a V0, estremi a 5V e GND)
```

### MCP2515 ↔ bus CAN

Collegare `CANH` e `CANL` del TJA1050 al bus. Aggiungere una resistenza di terminazione da **120 Ω** a ogni estremità fisica del bus (in laboratorio: una sul modulo MCP2515, una sul dongle SH-C30A).

> **Cristallo del modulo MCP2515**: 8 MHz (default sui cloni HW-184 usati in questo progetto — se si cambia modulo, verificare la marcatura sul cristallo e aggiornare `MCP_8MHZ`/`MCP_16MHZ` in `can_bus.cpp`, altrimenti il bit-timing calcolato è sbagliato e il bus va in error-passive).

## Layout LCD

Riga 0: intestazione del frame. Riga 1: payload.

```
┌────────────────┐
│0x1A0[S]  DLC:8 │   ← ID hex + tipo [S]tandard/[E]xtended + DLC
│01 FF A3 0C 00  │   ← primi 5 byte del payload (max che entra su 16 colonne)
└────────────────┘
```

Frame extended (ID a 29 bit):

```
┌────────────────┐
│0x18DAF110[E]7  │
│02 10 03 00 00  │
└────────────────┘
```

I byte oltre il 5° non sono mostrati sull'LCD (limite di spazio), ma sono sempre disponibili sulla porta seriale.

### Modalità messaggio testo

I frame con ID `0x700` vengono trattati come testo ASCII invece che come dati binari (usato da `scripts/can_demo.sh`, opzione 2). Poiché il DLC massimo su CAN Classic è 8 byte, i messaggi più lunghi arrivano spezzati su più frame: l'Arduino ne accoppia due consecutivi per riempire l'intera riga da 16 colonne (primo chunk a sinistra, secondo a destra).

## Output seriale

115200 baud. Ogni frame ricevuto viene stampato come:

```
ID:0x1A0 [STD] DLC:8 DATA:01 FF A3 0C 00 7E 12 B8
ID:0x18DAF110 [EXT] DLC:7 DATA:02 10 03 00 00 00 00
```

## Software

**Toolchain**: [PlatformIO](https://platformio.org/) (`platformio.ini` in root, `board = uno`).

**Librerie** (gestite automaticamente da PlatformIO via `lib_deps`):

| Libreria | Autore | Note |
|---|---|---|
| `mcp_can` | coryjfowler | driver MCP2515 |
| `LiquidCrystal` | Arduino | built-in, gestisce l'LCD in 4-bit mode |

**Build e upload**:

```bash
pio run -e uno -t upload --upload-port /dev/ttyACM0
```

## Come funziona

Il MCP2515 tiene il pin `INT` basso quando c'è un frame nel buffer RX. Arduino cattura il fronte di discesa su `INT0` (pin D2) via interrupt hardware: la ISR si limita a settare un flag (`volatile bool`), tutte le letture SPI avvengono nel `loop()` per non bloccare l'interrupt.

```
frame CAN in arrivo
       │
       ▼
MCP2515 INT: HIGH ──┐
                    │ fronte di discesa
                    └──► ISR: frameReady = true
                                │
                     loop() controlla il flag
                                │
                     legge tutti i frame dal buffer
                                │
                     aggiorna LCD + seriale
```

## Demo/test da PC

`scripts/can_demo.sh` attiva l'interfaccia SocketCAN (`can0`, dongle SH-C30A) a 500 kbps e offre un menu interattivo per inviare frame di test casuali o messaggi di testo, senza dover usare `cansend` a mano. Va lanciato in un terminale reale (serve la password sudo per attivare l'interfaccia CAN):

```bash
./scripts/can_demo.sh
```

## Uso delle risorse (ATmega328P)

| Risorsa | Uso | Disponibile |
|---|---|---|
| Flash | ~7.6 KB | 32 KB |
| SRAM | ~410 B | 2048 B |
