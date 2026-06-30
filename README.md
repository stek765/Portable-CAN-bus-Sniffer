# Portable CAN Bus Sniffer

A lightweight CAN Bus diagnostic tool built on Arduino Nano. Reads frames from the bus via an MCP2515 module and displays them in real time on a 16×2 LCD — interrupt-driven, no blocking delays.

---

## Hardware

| Component | Part | Notes |
|---|---|---|
| Microcontroller | Arduino Nano (ATmega328P) | or Uno |
| CAN controller | MCP2515 + TJA1050 module | SPI interface |
| Display | LCD 16×2 (HD44780 compatible) | parallel 4-bit interface |
| Crystal (MCP2515) | 8 MHz | most common on cheap modules |

---

## Wiring

### MCP2515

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

### LCD 16×2 (4-bit mode)

The LCD is wired in **4-bit mode** to avoid conflicts with the SPI bus (D10–D13) and the CAN interrupt (D2). Pins D3–D8 are used.

```
Arduino Nano          LCD 16×2
────────────          ────────
D3          ────────► RS
GND         ────────► RW   (write-only, tied to GND)
D4          ────────► EN
D5          ────────► D4
D6          ────────► D5
D7          ────────► D6
D8          ────────► D7
5V ──[220Ω]─────────► A    (backlight +)
GND         ────────► K    (backlight −)
5V          ────────► VDD
GND         ────────► VSS
pot. 10kΩ   ────────► V0   (contrast — wiper to V0, ends to 5V and GND)
```

> **CAN bus**: connect `CANH` and `CANL` from the TJA1050 to the bus. Add a **120 Ω** termination resistor at each physical end of the bus if not already present.

---

## LCD Display Layout

The display is 16 columns × 2 rows. Row 0 shows the frame header; row 1 shows the payload.

```
┌────────────────┐
│0x1A0[S]  DLC:8 │   ← ID hex + type [S]tandard / [E]xtended + DLC
│01 FF A3 0C 00  │   ← payload bytes 0–4 (max 5 fit on one row)
└────────────────┘
```

Extended frame example (29-bit ID):

```
┌────────────────┐
│0x18DAF110[E]7  │
│02 10 03 00 00  │
└────────────────┘
```

> Bytes 5–7 are not shown on the LCD when DLC > 5. The full payload is always available on the Serial port.

---

## Serial Output

Connect at **115200 baud**. Each received frame is printed as:

```
ID:0x1A0 [STD] DLC:8 DATA:01 FF A3 0C 00 7E 12 B8
ID:0x0CF [STD] DLC:4 DATA:DE AD BE EF
ID:0x18DAF110 [EXT] DLC:7 DATA:02 10 03 00 00 00 00
```

---

## Software Setup

**Required libraries** — install via Arduino IDE Library Manager:

| Library | Author | Notes |
|---|---|---|
| `mcp_can` | Seeed Studio | search `mcp_can` |
| `LiquidCrystal` | Arduino | built-in, no install needed |

**Steps:**

1. Clone or download this repository
2. Open `CAN_Sniffer/CAN_Sniffer.ino` in the Arduino IDE
3. Install `mcp_can` from the Library Manager
4. Select **Arduino Nano** + correct COM port
5. Upload

---

## Configuration

Two parameters in `can_bus.cpp` may need adjustment:

```cpp
can.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ)
//                 ^^^^^^^^^^^^  ^^^^^^^^
//                 bus speed     crystal on MCP2515 module
```

| Parameter | Options | Default |
|---|---|---|
| Bus speed | `CAN_125KBPS` `CAN_250KBPS` `CAN_500KBPS` `CAN_1000KBPS` | `CAN_500KBPS` |
| Crystal | `MCP_8MHZ`, `MCP_16MHZ` | `MCP_8MHZ` |

> If the LCD shows **"Errore init!"** at startup, try switching to `MCP_16MHZ`.

---

## How It Works

The MCP2515 pulls its `INT` pin LOW every time a CAN frame lands in its RX buffer. Arduino captures the falling edge on `INT0` (pin 2) via a hardware interrupt.

```
CAN frame arrives
       │
       ▼
MCP2515 INT: HIGH ──┐
                    │ falling edge
                    └──► ISR fires → frameReady = true
                                           │
                              loop() checks flag
                                           │
                              reads all frames from buffer
                                           │
                              updates LCD + Serial
```

The ISR only sets a `volatile bool`. All SPI reads happen in `loop()`, keeping interrupt latency minimal and avoiding SPI calls inside ISR context.

---

## Resource Usage (ATmega328P)

| Resource | Usage | Available |
|---|---|---|
| Flash | ~14 KB (estimate) | 32 KB |
| SRAM | ~350 B | 2048 B |

Switching from OLED (U8g2, 256 B display buffer) to the parallel LCD saves ~300 B of SRAM and removes the I²C bus dependency entirely.
