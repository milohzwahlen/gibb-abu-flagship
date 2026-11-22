# Wiring

This guide assumes no prior experience. Read the basics once, then follow the tables.

## Basics (read first)

### How a breadboard works

A breadboard has holes with metal clips underneath. Holes that are connected inside:

```
 column:  1  2  3  4  5 ...
 row a    o  o  o  o  o      ┐
 row b    o  o  o  o  o      │  the 5 holes a–e of ONE column are connected
 row c    o  o  o  o  o      │  (vertical strip of 5)
 row d    o  o  o  o  o      │
 row e    o  o  o  o  o      ┘
          ---- gap ----          the gap separates top from bottom
 row f    o  o  o  o  o      ┐
 ...                         │  f–j of one column are connected (another strip)
 row j    o  o  o  o  o      ┘
```

- Holes in **different columns** are **not** connected.
- The top half (a–e) and bottom half (f–j) of the same column are **not** connected.
- The half-size board (ground station) has extra long rows at the top and bottom
  marked **+** and **−** ("power rails"). All holes of one rail are connected.

Plugging the Nano across the gap means: each Nano pin sits in its own column strip,
and the free holes of that strip are "extensions" of that pin.

### Nano ESP32 pins

The pin names are printed on the Nano board next to each pin. **Always go by the
printed labels**, not by counting. Pins used in this project:

| Label | Meaning |
|---|---|
| `VIN` | Power **input** 5–18 V (flagship: from the ESC's BEC) |
| `VBUS` | 5 V **from USB** – never connect anything to it |
| `3V3` | 3.3 V **output** for sensors and joysticks (max. a few hundred mA) |
| `GND` | Ground (0 V). There are two GND pins; both are the same. |
| `D2`–`D13` | Digital pins (3.3 V) |
| `A0`–`A7` | Analog pins (we use only A0–A3) |
| `A4`, `A5` | I2C data (SDA) and clock (SCL) for the Qwiic sensors |

### Cables

- **Dupont jumper**: thin wire with a pin (male, M) or socket (female, F) at each end.
  M/M = pin on both ends, M/F = pin on one end, socket on the other.
- **Servo plug** (3 sockets, 2.54 mm): brown/black = GND, red = +5 V, orange/white/yellow
  = signal. A male jumper pin fits into each socket.
- **Qwiic cable**: small 4-pin plug. Colours: **black = GND, red = 3.3 V,
  blue = SDA, yellow = SCL**. The *breadboard jumper* version has a Qwiic plug on one
  end and 4 single pins on the other.

### Rules

1. Wire only with **everything unplugged** (no USB, no battery).
2. Check every connection against the table before powering up.
3. Never connect `VBUS` or the red ESC wire to `3V3`, `A0`–`A7` or `D*` pins.
4. Propeller **off** on the bench, always.

---

## Flagship (mini breadboard, 170 holes, no power rails)

### Placement

Put the Nano across the gap so that its pins sit in **rows c and g** (A-row with VIN in
row c, D-row in row g), starting at **column 1**, USB connector pointing **out of
the board** on the left. The Nano then uses columns 1–15; **column 17** becomes the
power strips (column 16 is partly covered by the Nano):

| Strip | Used as |
|---|---|
| Column 17, rows a–e | **+5 V bus** (from the ESC's BEC) |
| Column 17, rows f–j | **GND bus** |
| Column 16 | empty (covered by the Nano's PCB) |

Free holes per Nano pin: rows a–b (A-row) or h–j (D-row). Rows d–f are
under the Nano.


### Connections

| # | From | To | Cable | Purpose |
|---|---|---|---|---|
| 1 | ESC plug: **red** socket | +5 V bus (col 17, a–e) | M/M | BEC power |
| 2 | ESC plug: **black/brown** socket | GND bus (col 17, f–j) | M/M | ground |
| 3 | ESC plug: **white/orange** socket | strip of pin **D2** | M/M | throttle signal |
| 4 | strip of pin **VIN** | +5 V bus | M/M | powers the Nano |
| 5 | strip of pin **GND** | GND bus | M/M | common ground |
| 6 | Elevator servo: orange | strip of pin **D3** | M/M | elevator signal |
| 7 | Elevator servo: red | +5 V bus | M/M | servo power |
| 8 | Elevator servo: brown | GND bus | M/M | servo ground |
| 9 | Rudder servo: orange | strip of pin **D4** | M/M | rudder signal |
| 10 | Rudder servo: red | +5 V bus | M/M | servo power |
| 11 | Rudder servo: brown | GND bus | M/M | servo ground |
| 12 | Qwiic breadboard jumper: **black** | strip of pin **GND** | (cable) | sensor ground |
| 13 | Qwiic breadboard jumper: **red** | strip of pin **3V3** | (cable) | sensor power 3.3 V |
| 14 | Qwiic breadboard jumper: **blue** | strip of pin **A4** | (cable) | I2C SDA |
| 15 | Qwiic breadboard jumper: **yellow** | strip of pin **A5** | (cable) | I2C SCL |
| 16 | Qwiic plug of that jumper | IMU → BMP581 → GPS (daisy chain with Qwiic cables) | Qwiic | sensors |

How to plug a servo or ESC plug: push one M/M jumper into each of its 3 sockets, then
put the other ends into the breadboard as listed. Wrap the plug with tape so the
jumpers cannot slip out in flight.

Every Qwiic board has two Qwiic sockets; it does not matter which one you use. The
order in the chain does not matter either.

The servos sit in the middle of the fuselage next to the breadboard (no extension cables);
long pushrods go to the tail.

### Power path

```
LiPo 2S ──XT30──▶ ESC ──3 wires──▶ motor
                   │
                   └─ servo-style plug: red (+5 V BEC), black (GND), white (signal ◀ D2)
                          │
                          ├──▶ VIN (Nano) ──▶ Nano's 3.3 V regulator ──▶ 3V3 ──▶ sensors
                          └──▶ servos (+5 V)
```

When USB is plugged in *and* the battery is connected, the Nano is powered by both –
this is fine.

---

## Ground station (half-size breadboard, 400 holes, with power rails)

### Placement

Nano across the gap, pins in rows c and g, starting at column 1, USB pointing out of
the board (to the laptop).

### Connections

| # | From | To | Cable | Purpose |
|---|---|---|---|---|
| 1 | strip of pin **3V3** | **+** rail | M/M | 3.3 V for the joysticks |
| 2 | strip of pin **GND** | **−** rail | M/M | ground |
| 3 | Joystick 1 (right hand) **GND** | − rail | M/F | |
| 4 | Joystick 1 **+5V** | **+ rail (= 3.3 V!)** | M/F | see note |
| 5 | Joystick 1 **VRx** | strip of **A0** | M/F | rudder (left/right) |
| 6 | Joystick 1 **VRy** | strip of **A1** | M/F | elevator (up/down) |
| 7 | Joystick 1 **SW** | strip of **D2** | M/F | button: stabilisation on/off |
| 8 | Joystick 2 (left hand) **GND** | − rail | M/F | |
| 9 | Joystick 2 **+5V** | + rail (= 3.3 V!) | M/F | |
| 10 | Joystick 2 **VRy** | strip of **A2** | M/F | throttle |
| 11 | Joystick 2 **VRx** | strip of **A3** | M/F | reserved |
| 12 | Joystick 2 **SW** | strip of **D3** | M/F | button: arm / motor kill |

The socket (F) end goes onto the joystick pin, the pin (M) end into the breadboard.

> **Why 3.3 V on the "+5V" pin?** The joystick is just two potentiometers (variable
> resistors). They work with any voltage; the output is between 0 V and the supply
> voltage. With 3.3 V supply the output stays within what the ESP32 can read. With 5 V
> it could damage the analog inputs.

> **Never** use `VBUS` for the + rail: it carries 5 V whenever USB is plugged in.

---

## Exact hole plan (authoritative, 22 Nov 2026)

Both boards: breadboard with column **1 on the left**, row **a at the top** (far from
you). Nano ESP32 with **USB pointing left** out of the board, first pin in column 1,
**A-row** (`D13 3V3 B0 A0 … VIN`) in **row c**, **D-row** (`D12 D11 … D2 GND RST RX0 TX1`)
in **row g** (verified on the real board: VIN sits in c15). Then column = pin position counted from the USB end:

| Col | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| row c (A-row) | D13 | 3V3 | B0 | A0 | A1 | A2 | A3 | A4 | A5 | A6 | A7 | VBUS | B1 | GND | VIN |
| row g (D-row) | D12 | D11 | D10 | D9 | D8 | D7 | D6 | D5 | D4 | D3 | D2 | GND | RST | RX0 | TX1 |

Free holes: a–b (A-row) and h–j (D-row). Rows d–f are under the Nano.

### Ground station (400 board, top rails used)

| # | From | To |
|---|---|---|
| 1 | a2 (3V3) | top + rail |
| 2 | a14 (GND) | top − rail |
| 3/4 | Joystick 1 GND / +5V | − rail / + rail (3.3 V) |
| 5 | Joystick 1 VRx | a4 (A0) |
| 6 | Joystick 1 VRy | a5 (A1) |
| 7 | Joystick 1 SW | h11 (D2) |
| 8/9 | Joystick 2 GND / +5V | − rail / + rail |
| 10 | Joystick 2 VRy | a6 (A2) |
| 11 | Joystick 2 VRx | a7 (A3) |
| 12 | Joystick 2 SW | h10 (D3) |

### Flagship (170 board)

Column 17 a–e = +5 V bus, column 17 f–j = GND bus. Column 16 c–g is covered by the
Nano's PCB overhang (verified on the real board), so column 16 stays empty.

| # | From | To |
|---|---|---|
| 1 | a15 (VIN) | a17 |
| 2 | a14 (GND) | f17 |
| 3 | Qwiic black | b14 (GND) |
| 4 | Qwiic red | a2 (3V3) |
| 5 | Qwiic blue | a8 (A4, SDA) |
| 6 | Qwiic yellow | a9 (A5, SCL) |
| 7 | Qwiic plug | IMU → BMP581 → GPS |
| 8 | ESC signal | h11 (D2) |
| 9 | ESC red | b17 |
| 10 | ESC black | g17 |
| 11 | Elevator servo orange | h10 (D3) |
| 12 | Elevator servo red | c17 |
| 13 | Elevator servo brown | h17 |
| 14 | Rudder servo orange | h9 (D4) |
| 15 | Rudder servo red | d17 |
| 16 | Rudder servo brown | i17 |

Spare: e17 (+5 V), j17 (GND), column 16. Nothing ever in column 12 (VBUS).

---

## Pin summary (also defined in code)

| Board | Pin | Function | Code constant |
|---|---|---|---|
| Flagship | D2 | ESC signal | `kPinEsc` |
| Flagship | D3 | Elevator servo | `kPinElevator` |
| Flagship | D4 | Rudder servo | `kPinRudder` |
| Flagship | A4 / A5 | I2C SDA / SCL | `Wire` default |
| Flagship | LED_BUILTIN | Status LED | |
| Ground | A0 | Stick 1 X → rudder | `kPinStickRudder` |
| Ground | A1 | Stick 1 Y → elevator | `kPinStickElevator` |
| Ground | A2 | Stick 2 Y → throttle | `kPinStickThrottle` |
| Ground | A3 | Stick 2 X → reserved | `kPinStickAux` |
| Ground | D2 | Stick 1 button → stabilisation toggle | `kPinButtonStab` |
| Ground | D3 | Stick 2 button → arm / kill | `kPinButtonArm` |