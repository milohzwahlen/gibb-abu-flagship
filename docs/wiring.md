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

Put the Nano across the gap so that its pins sit in **rows c and g** (one pin row in
row c, the other in row g), starting at **column 1**, USB connector pointing **out of
the board** on the left. The Nano then uses columns 1–15; **columns 16 and 17 stay
free** and become the power strips:

| Strip | Used as |
|---|---|
| Column 16, rows a–e | **+5 V bus** (from the ESC's BEC) |
| Column 16, rows f–j | **GND bus** |
| Column 17 | spare |

Free holes per Nano pin: rows a–b (top pin row) or h–j (bottom pin row). Rows d–f are
under the Nano.

> If the free holes are not enough, use column 17 as a second GND bus and link it to
> column 16 (f–j) with one short jumper.

### Connections

| # | From | To | Cable | Purpose |
|---|---|---|---|---|
| 1 | ESC plug: **red** socket | +5 V bus (col 16, a–e) | M/M | BEC power |
| 2 | ESC plug: **black/brown** socket | GND bus (col 16, f–j) | M/M | ground |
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
