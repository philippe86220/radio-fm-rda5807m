![Arduino IDE 1.8.19](https://img.shields.io/badge/IDE%20Arduino-1.8.19-00878F)
![MiniCore](https://img.shields.io/badge/MiniCore-6F42C1)
![ATmega328P](https://img.shields.io/badge/ATmega328P-E67E22)
![RDA5807M](https://img.shields.io/badge/RDA5807M-2563EB)

[Version française](README_FR.md)

# FM Radio — ATmega328P + RDA5807M

A small standalone FM radio built around an **ATmega328P** (programmed on its own, without an Arduino board) and an **RDA5807M** tuner module, powered by a **18500 LiFePO4 cell**.
Four buttons let you seek stations and adjust the volume. Audio goes through a 3.5 mm jack to a powered speaker (a JBL in my case).
This was one of my first projects. I built it in March 2024 and put it back into service in November 2026. I'm keeping it here as a record of the code and wiring.

![FM radio in its enclosure](images/radio-boitier.jpg)

---

## Contents

1. [Features](#features)
2. [Hardware](#hardware)
3. [Schematic and pinout](#schematic-and-pinout)
4. [What the components do](#what-the-components-do)
5. [Power supply and LiFePO4 cell](#power-supply-and-lifepo4-cell)
6. [The sketch](#the-sketch)
7. [Button debouncing explained](#button-debouncing-explained)
8. [Programming the ATmega328P](#programming-the-atmega328p)
9. [Repository layout](#repository-layout)
10. [Documentation](#documentation)
11. [Possible improvements](#possible-improvements)

---

## Features

- FM reception (87.5–108 MHz) with a preset startup frequency (101.30 MHz by default).
- **F+ / F−** automatically seek the next or previous station.
- **V+ / V−** adjust the volume from 0 to 15.
- The **RESET** button restarts the microcontroller.
- The on/off switch disconnects the power supply completely, so the circuit draws no current when switched off.
- Non-blocking software debouncing (see the [detailed explanation](#button-debouncing-explained)).

---

## Hardware

| Designator | Component | Value / Part number | Purpose |
| --- | --- | --- | --- |
| U2 | Microcontroller | ATmega328P-PU (DIP-28) | Reads the buttons and controls the tuner |
| U1 | FM tuner module | RDA5807M (10-pin module) | FM reception and stereo audio output |
| U4 | Antenna | Flexible wire, approx. 75 cm | Quarter wavelength at about 100 MHz |
| B1 | Cell holder and rechargeable cell | 18500 LiFePO4, 3.2 V, 1200 mAh (IFR 18500) | Power supply |
| INT2 | Slide switch | 3 pins | On/off |
| RESET, F+, F−, V+, V− | Push buttons | Omron B3F-4055 | Controls |
| R1 | Resistor | 10 kΩ | RESET pull-up |
| R4–R7 | Resistors | 10 kΩ | Pull-downs for the four buttons |
| R2, R3 | Resistors | 100 Ω | In series with the audio outputs |
| C1, C2 | Ceramic capacitors | 100 nF | ATmega VCC and AVCC decoupling |
| C3 | Ceramic capacitor | 100 nF | RDA5807M decoupling |
| C4 | Electrolytic capacitor | 100 µF | Bulk capacitance for the RDA5807M supply |
| C5, C6 | Electrolytic capacitors | 4.7 µF | Audio coupling (blocks the DC component) |
| J9 | 3.5 mm stereo jack | PJ-307C | Audio output |

> **C5 and C6.** A value of 4.7 µF works with the high-impedance input of a powered speaker. For a 32 Ω headphone load, increasing the capacitance to 100–220 µF reduces bass attenuation. See [Audio output](#audio-output) for the effect of the series resistors.

![Assembled board](images/radio-carte.jpg)

---

## Schematic and pinout

![Radio schematic](hardware/radio/schema-radio.png)

### ATmega328P

| Physical pin | Name | Arduino | Connection |
| --- | --- | --- | --- |
| 1 | PC6 / RESET | — | 10 kΩ pull-up and RESET button to GND |
| 4 | PD2 | D2 | **F+** button (10 kΩ pull-down) |
| 5 | PD3 | D3 | **F−** button (10 kΩ pull-down) |
| 6 | PD4 | D4 | **V+** button (10 kΩ pull-down) |
| 11 | PD5 | D5 | **V−** button (10 kΩ pull-down) |
| 27 | PC4 / SDA | A4 | RDA5807M SDA |
| 28 | PC5 / SCL | A5 | RDA5807M SCL |
| 7, 20 | VCC, AVCC | — | VCC (100 nF on each in the schematic) |
| 8, 22 | GND | — | GND |
| 9, 10 | XTAL1, XTAL2 | — | Unconnected (8 MHz internal oscillator) |

The buttons are **active high with pull-down resistors**. At rest, the 10 kΩ resistor holds the input at `LOW`. Pressing the button connects the input to VCC (`HIGH`).

### RDA5807M module

| Pin | Signal | Connection |
| --- | --- | --- |
| 1 | SDA | PC4 (pin 27) |
| 2 | SCL | PC5 (pin 28) |
| 3, 4 | GPIO1, GPIO2 | Unconnected |
| 5 | VCC | VCC (with 100 µF and 100 nF capacitors) |
| 6 | GND | GND |
| 7 | Left Out | R2 → C6 → jack |
| 8 | Right Out | R3 → C5 → jack |
| 9 | RCK | Unconnected (the module has its own crystal) |
| 10 | Antenna | Antenna wire |

The module I used has built-in **I²C pull-up resistors**. If your module lacks them, add two 4.7 kΩ resistors to VCC, one on SDA and one on SCL. You can check between SDA and VCC with an ohmmeter when the module is powered off.

---

## What the components do

### Power supply decoupling

A digital circuit draws short bursts of current as its clock and internal circuits switch. The resistance and inductance of the traces and the cell cause brief local voltage drops, creating noise that can spread to other components. **Decoupling capacitors** act as **small reservoirs close to the power pins**. They supply current during those brief peaks and help reduce noise.

**ATmega328P — C1 and C2 (100 nF ceramic)**

- C1 goes between **VCC (pin 7) and GND (pin 8)**. C2 goes between **AVCC (pin 20) and GND (pin 22)**.
- They supply current during brief peaks, helping prevent **unexpected resets** and erratic behavior.
- AVCC powers the analog-to-digital converter (ADC). C2 is less critical here because the project does not use the ADC. AVCC must still be connected to VCC.
- Place each capacitor **as close as possible** to its pair of pins. A long trace adds inductance and reduces its effectiveness.

**RDA5807M — C4 (100 µF electrolytic) and C3 (100 nF ceramic) in parallel**

| Capacitor | Type | Effective at | Purpose |
| --- | --- | --- | --- |
| C4 — 100 µF | Electrolytic | Lower frequencies | Stores more energy to smooth slower voltage changes and meet larger current demands |
| C3 — 100 nF | Ceramic | Higher frequencies | Reduces fast noise where the electrolytic capacitor becomes less effective |

An electrolytic capacitor has a high capacitance, while its internal inductance and resistance limit its response to very fast changes. A small ceramic capacitor responds quickly and stores less energy. Together they cover a wider range of frequencies, which matters for a radio receiver sensitive to power supply noise.

### Differences between the schematic and the assembled board

> On my board, the **radio works without C2**. If you reproduce the board, **I recommend fitting this 100 nF decoupling capacitor between AVCC and GND, as close to AVCC as possible**.

---

### Audio output

**C5 and C6 (4.7 µF electrolytic) — coupling capacitors**

The RDA5807M produces an audio signal superimposed on a DC voltage. C5 and C6 block the DC component and pass the changing part of the signal to the speaker input. Their **positive terminals** face the RDA5807M, on the side with the positive DC bias.

**Effect on bass**

Imagine sweeping a tone from high to low while keeping its level constant at the source. At the output, the tone gradually gets quieter as it moves into the bass range. This is the effect of the **high-pass filter** formed by the coupling capacitor and the resistances in the circuit.

The **cutoff frequency** is a point on that gradual decline. At the cutoff, the level is **3 dB** below the level at higher frequencies, or about **71% of the audio voltage at those frequencies**. The signal still comes through and gets weaker as the frequency falls further.

Take a low tone at **50 Hz**. With **4.7 µF** capacitors and a **10 kΩ** powered speaker input, the cutoff is about **3.4 Hz**. The tone is well above the cutoff and passes almost unchanged.

Plugging in **32 Ω headphones** in place of the speaker, with the same **4.7 µF** capacitors, raises the cutoff to about **257 Hz**. The 50 Hz tone is now well below the cutoff and is strongly attenuated. Keeping the headphones and changing the capacitors to **100 µF** lowers the cutoff to about **12 Hz**, so that same tone comes through much better.

The cutoff frequency is given by the following formula.

f<sub>c</sub> = 1 / (2π × R × C)

`C` is the coupling capacitance in farads. `R` is the sum, in ohms, of the series resistor (R2 or R3) and the input resistance of the connected device. The calculation ignores the output impedance of the RDA5807M.

Well below the cutoff, attenuation increases by about 6 dB each time the frequency is halved.

| Connected device | Total R | C | f<sub>c</sub> | Result |
| --- | --- | --- | --- | --- |
| Powered speaker input (10 kΩ) | 100 Ω + 10 kΩ | 4.7 µF | ≈ 3.4 Hz | Very little bass attenuation |
| 32 Ω headphones | 100 Ω + 32 Ω | 4.7 µF | ≈ 257 Hz | Strong bass attenuation |
| 32 Ω headphones | 100 Ω + 32 Ω | 100 µF | ≈ 12 Hz | Lower cutoff, with the level still reduced by the series resistor |
| 32 Ω headphones | 100 Ω + 32 Ω | 220 µF | ≈ 5.5 Hz | Lower cutoff, with the level still reduced by the series resistor |

The datasheet's application circuit uses **125 µF** capacitors for 32 Ω headphones. Its output circuit differs from the one used here.

**R2 and R3 (100 Ω) — series resistors**

- They limit the current drawn from the RDA5807M outputs, including if contacts in the jack touch briefly during insertion.
- With a 10 kΩ speaker input, they reduce the level very little. With 32 Ω headphones, the series resistor and the headphones divide the voltage. At frequencies where the coupling capacitor passes the signal well, the headphones receive about a quarter of the audio voltage (`32 / (100 + 32) ≈ 24 %`).

### Pull-up and pull-down resistors

- **R1 (10 kΩ) — RESET pull-up.** It holds RESET high. The button connects RESET to GND to restart the microcontroller. The external pull-up helps keep RESET steady in the presence of noise.
- **R4–R7 (10 kΩ) — button pull-downs.** All four buttons are wired the same way. Here is F+ as an example.

  ```
          VCC
           │
        [F+ button]   ← pins 4 and 1 of the B3F-4055
           │
  PD2 ─────●──────── node (red dot on the schematic)
  (pin 4)  │
          [R4 10 kΩ]
           │
          GND
  ```

  - **At rest (button open).** The node is connected to GND through R4. The ATmega input draws practically no current, so there is practically no voltage drop across R4. The node stays near 0 V, and the input reads **`LOW`**.
  - **With the button pressed.** The button connects the node directly to VCC and the input reads **`HIGH`**. A small current flows from VCC to GND through the button and R4. I = V / R ≈ 3.3 V / 10 kΩ ≈ **0.33 mA**.
  - **Why use a resistor?** A wire in place of R4 would connect VCC straight to GND when the button is pressed, shorting the cell. The resistor holds the input low at rest and limits current when the button is pressed.
  - **What happens without R4?** The input floats at rest and can pick up interference. The program may register false presses.

### Antenna

The antenna is a wire about **75 cm** long, one quarter of a wavelength at 100 MHz (λ = 300 / 100 = 3 m). It works better stretched out or hanging freely than coiled close to the circuit.

---

## Power supply and LiFePO4 cell

The radio runs **directly from the cell, without a regulator**.

| | LiFePO4 (used here) | Conventional Li-ion |
| --- | --- | --- |
| Nominal voltage | 3.2 V | 3.7 V |
| Fully charged voltage | 3.6 V | 4.2 V |

I chose LiFePO4 because its voltage is closer to the range the RDA5807M accepts. A Li-ion cell at 4.2 V can damage the tuner.

> **Supply voltage limit.** The RDA5807M datasheet specifies a recommended supply of **1.8 to 3.3 V** (3.0 V typical) and an **absolute maximum of 3.3 V** for the interface supply (VIO, tied to VDD on the module). A freshly charged LiFePO4 cell can reach **3.6 V**, taking the tuner **outside its specifications**.
>
> **In practice, my radio has worked this way for nearly three years.**
>
> According to its datasheet, the ATmega328P can run at up to 4 MHz from 1.8 to 5.5 V, 10 MHz from 2.7 to 5.5 V, and 20 MHz from 4.5 to 5.5 V. At around 3.2 V, the **8 MHz internal oscillator** is within those limits with some margin. This is why the radio board uses no external crystal.
>
> ⚠️ **Never use a 3.7 V Li-ion cell in this radio.**

LiFePO4 cells have low self-discharge. After a year without use, my cell **in another project** had lost only about 2% of its charge.

### Charging with a MiBoxer C4

The charger does not distinguish LiFePO4 from Li-ion automatically and defaults to charging to 4.2 V. Select the cell type for each occupied slot.

1. Press **SLOT once** to select the slot.
2. **Press MODE twice briefly** and select **LiFePO4**.
3. Press **SLOT again** to confirm.
4. Repeat for each occupied slot.

![Charger in LiFePO4 mode](images/chargeur-lifepo4.jpg)

---

## The sketch

File: [`firmware/RDA5807M_4_boutons_V4/RDA5807M_4_boutons_V4.ino`](firmware/RDA5807M_4_boutons_V4/RDA5807M_4_boutons_V4.ino)

### Libraries

| Library | Purpose | Tested version |
| --- | --- | --- |
| `Wire` | I²C bus (included with the Arduino IDE) | — |
| [Radio](https://github.com/mathertel/Radio) by Matthias Hertel | Controls the RDA5807M (`radio.h`, `RDA5807M.h`) | **2.0.0** |

> ⚠️ **Install version 2.0.0** through Library Manager → *Radio* → *Select version*. Version 3 introduces breaking changes, including `radio.initWire(Wire)` in place of `radio.init()`. The sketch requires changes to compile with version 3.

### Constants

```cpp
constexpr byte recherchePlus  {2};  // pin 4 (D2)
constexpr byte rechercheMoins {3};  // pin 5 (D3)
constexpr byte volumePlus     {4};  // pin 6 (D4)
constexpr byte volumeMoins    {5};  // pin 11 (D5)

constexpr unsigned long DELAI_ANTIREBOND {30};  // ms
constexpr int rtl {10130};    // startup frequency: 101.30 MHz
constexpr int VOLUME_MAX {15};
int volume {3};
```

- The pin numbers, debounce interval, startup frequency and maximum volume are known at compile time. They are declared as `constexpr`, allowing the compiler to use the values directly.
- Brace initialization rejects narrowing conversions. For example, `byte x {300};` produces an error instead of truncating the value.
- `volume` is a regular variable because its value changes while the program runs.
- The frequency is expressed in **units of 10 kHz**. A value of `10130` means 101.30 MHz. Change it to a station in your area.

### Initialization in `setup()`

```cpp
delay(500);

radio.init();
radio.setBandFrequency(RADIO_BAND_FM, rtl);
radio.setVolume(volume);
radio.setMono(true);
radio.setMute(false);

pinMode(recherchePlus,  INPUT);
pinMode(rechercheMoins, INPUT);
pinMode(volumePlus,     INPUT);
pinMode(volumeMoins,    INPUT);
```

0. **Wait 500 ms** to give the RDA5807M time to start (see below).
1. Initialize the RDA5807M over I²C.
2. Select the FM band and startup frequency.
3. Set the initial volume to 3 out of 15.
4. Force **mono** reception for a more stable signal when reception is weak. With good reception and stereo speakers, `setMono(false)` allows stereo reception.
5. Turn off mute.
6. Configure the four button pins as **plain inputs** (`INPUT`). The external pull-down resistors are on the board, so use `INPUT`.

> **Why `delay(500)`?** Without a bootloader, the ATmega328P starts almost immediately. When it called `radio.init()` within a few tens of milliseconds after power-on, the tuner was still starting up. Initialization failed and the radio missed its startup station. Pressing RESET fixed it because the tuner was already powered and ready by then.
>
> If 500 ms is too short for your module, try 1000 ms.

### Button handling in `loop()`

```cpp
void loop() {
  if (appuiDetecte(bRechMoins)) radio.seekDown();
  if (appuiDetecte(bRechPlus))  radio.seekUp();

  if (appuiDetecte(bVolPlus)) {
    if (volume < VOLUME_MAX) radio.setVolume(++volume);
  }
  if (appuiDetecte(bVolMoins)) {
    if (volume > 0) radio.setVolume(--volume);
  }
}
```

- `seekUp()` and `seekDown()` start an automatic search for the next or previous station.
- The volume stays between 0 and `VOLUME_MAX`.
- **Pre-increment.** In `radio.setVolume(++volume)`, `volume` is incremented first and the new value is then sent to the module. Using `volume++` in the call would send the old value, leaving the module one step behind. To use post-increment, put the two operations on separate lines.

  ```cpp
  volume++;
  radio.setVolume(volume);
  ```

---

## Button debouncing explained

### The problem

A mechanical button can bounce when it changes from `LOW` to `HIGH`. For a few milliseconds, the contacts make and break repeatedly, so the input fluctuates rapidly. Without debouncing, a single press can register several times and raise the volume two or three steps at once. The contacts can also bounce **on release**.

### How it works

The code accepts a state change once the input has been **stable for 30 ms**. Each new transition restarts the timer. The debounce function checks on each pass through `loop()` whether the interval has elapsed, without using `delay()`.

### The `Bouton` struct

```cpp
struct Bouton {
  byte pin;                        // button pin
  bool etatStable;                 // last accepted state after debouncing
  bool dernierLu;                  // last raw reading
  unsigned long dernierChangement; // time (millis) of the last raw transition
};
```

Each button has its own instance, which retains its state between calls.

```cpp
Bouton bRechPlus  {recherchePlus,  LOW, LOW, 0};
Bouton bRechMoins {rechercheMoins, LOW, LOW, 0};
Bouton bVolPlus   {volumePlus,     LOW, LOW, 0};
Bouton bVolMoins  {volumeMoins,    LOW, LOW, 0};
```

At startup, all buttons are treated as released (`LOW`).

### The `appuiDetecte()` function

```cpp
bool appuiDetecte(Bouton &b) {
  bool lu = digitalRead(b.pin);
  unsigned long maintenant = millis();

  if (lu != b.dernierLu) {          // input changed: restart the timer
    b.dernierLu = lu;
    b.dernierChangement = maintenant;
  }

  if ((maintenant - b.dernierChangement) >= DELAI_ANTIREBOND && lu != b.etatStable) {
    b.etatStable = lu;              // accept the state after it has stayed stable
    return lu == HIGH;              // true only on a press (rising edge)
  }
  return false;
}
```

**Step by step**

1. **Read the input.** Store the pin state (`HIGH` or `LOW`) in `lu` and the current time in `maintenant`.
2. **Detect a transition.** If `lu` differs from the previous reading (`b.dernierLu`), store the new reading and the time of the change (`b.dernierChangement`). This **restarts the timer** on every bounce.
3. **Accept a new state.** Both conditions must be met.
   - The input has stayed unchanged for at least `DELAI_ANTIREBOND` (30 ms).
   - The stable reading differs from the last accepted state (`lu != b.etatStable`).
   
   The code then accepts the new state (`b.etatStable = lu`). The function returns `true` only when that new state is `HIGH`, which marks a press.
4. **In all other cases**, the function returns `false`.

### Why it works

- **Bounce is ignored.** While the input fluctuates, step 2 keeps restarting the timer, so the 30 ms interval never elapses.
- **One action per press.** Once a press is accepted, `etatStable` is `HIGH`. While the button stays pressed, `lu` also remains `HIGH`. The condition `lu != b.etatStable` is false, so holding the button for several seconds still produces only one action.
- **Releasing the button prepares it for the next press.** After 30 ms at `LOW`, `etatStable` returns to `LOW` and the function returns `false`. Short bounces during release do not register as another press.
- **Debouncing is non-blocking.** `loop()` calls the function repeatedly. Each of the four buttons is checked in turn and the sketch remains responsive.

### Two details worth noting

- **`Bouton &b` (pass by reference).** The function works with the original button object, so changes to `dernierLu`, `etatStable` and `dernierChangement` persist between calls. Without the `&`, the function would work on a copy discarded after each call, and debouncing would fail.
- **`millis()` rollover.** The counter wraps to zero after about 49 days. With `unsigned long` values, `maintenant - b.dernierChangement` still gives the correct elapsed time across the rollover for these short intervals.

### Reusing the algorithm

To add another button:

1. Declare its pin (`constexpr byte ...`).
2. Create a `Bouton` instance for it.
3. Set its pin to `INPUT` in `setup()`.
4. Check `appuiDetecte()` in `loop()`.

If your buttons bounce for longer, increase `DELAI_ANTIREBOND` to 50 ms, for example.

---

## Programming the ATmega328P

I program the ATmega328P **outside the radio**, then insert it in the radio board. It runs on its **8 MHz internal oscillator** without a bootloader.

### Arduino IDE setup (MiniCore)

1. Install the [MiniCore](https://github.com/MCUdude/MiniCore) boards package. Add its URL under *Preferences → Additional Boards Manager URLs*. See the MiniCore project page for the URL.
2. Choose the following settings in the *Tools* menu.
   - **Board** — ATmega328
   - **Variant** — 328P / 328PA
   - **Clock** — Internal 8 MHz
   - **BOD** — 2.7 V
   - **Bootloader** — No bootloader
   - **Programmer** — AVRISP mkII, USBasp or Arduino as ISP, depending on your method
3. Select **Burn Bootloader** to set the fuses for the internal 8 MHz clock.
4. Select **Sketch → Upload Using Programmer** (Ctrl + Shift + U).

> **New chip.** The ATmega328P ships configured to run at **1 MHz** (its internal 8 MHz clock divided by 8). Setting the fuses as above configures it to run at 8 MHz.

### Method A — AVRISP mkII or USBasp with a programming board

This is the method I use, **with an AVRISP mkII clone** and a small board I made. The board has a socket for the ATmega328P, a 16 MHz crystal (useful when the chip's fuses are configured for an external crystal), decoupling capacitors, a RESET pull-up resistor, and headers for access to all the ports.

![Programming board](images/carte-programmation.jpg)

The schematic and the Gerber files for PCB fabrication are in [`hardware/programmateur/`](hardware/programmateur/).

| Signal | AVRISP mkII (6-pin ISP) | USBasp (10-pin) | Programming board | ATmega328P |
| --- | --- | --- | --- | --- |
| MISO | 1 | 9 | P3 “MISO” (D12) | Pin 18 |
| VCC | 2 | 2 | H2 pin 1 | Pins 7, 20 |
| SCK | 3 | 7 | P3 “SCK” (D13) | Pin 19 |
| MOSI | 4 | 1 | P3 “MOSI” (D11) | Pin 17 |
| RESET | 5 | 5 | H2 pin 3 | Pin 1 |
| GND | 6 | 4, 6, 8 or 10 | H2 pin 2 | Pins 8, 22 |

The same wiring can be used with the ATmega328P on a breadboard. Add a 10 kΩ resistor between RESET and VCC and a 100 nF capacitor between VCC and GND.

In the IDE, select **Tools → Programmer → AVRISP mkII** (or **USBasp**). The error `cannot find USB device` often means the selected programmer differs from the one connected.

#### Powering the target

- **Original AVRISP mkII (Atmel/Microchip).** The VCC pin on the ISP connector senses the target voltage. Power the programming board separately and connect its ground to the programmer ground.
- **Clone used for this project.** My unit, which has a blue LED, powers the programming board directly through the ISP connector.
- **Checking your programmer.** Consult its documentation. You can also measure the voltage between VCC and GND on the ISP connector with the programmer connected to the PC and the target disconnected. If your programmer is designed to power the target, use it as the sole power source for the board.

### Method B — Arduino UNO as an ISP programmer

1. In the IDE, open **File → Examples → 11.ArduinoISP → ArduinoISP** and upload it to the UNO using the standard upload command.
2. Place the ATmega328P on a breadboard and wire it as follows.

   | Arduino UNO | Signal | ATmega328P |
   | --- | --- | --- |
   | D10 | RESET | Pin 1 |
   | D11 | MOSI | Pin 17 |
   | D12 | MISO | Pin 18 |
   | D13 | SCK | Pin 19 |
   | 5V | VCC | Pins 7, 20 |
   | GND | GND | Pins 8, 22 |

3. Add a 10 kΩ resistor between RESET and VCC and a 100 nF capacitor between VCC and GND.
4. Select **Programmer → Arduino as ISP (MiniCore)**.
5. Select **Burn Bootloader** to set the fuses for the internal 8 MHz clock.
6. Select **Sketch → Upload Using Programmer** (Ctrl + Shift + U).

---

## Repository layout

```
radio-fm-rda5807m/
├── README.md
├── README_FR.md
├── firmware/
│   └── RDA5807M_4_boutons_V4/
│       └── RDA5807M_4_boutons_V4.ino
├── hardware/
│   ├── radio/
│   │   ├── schema-radio.png
│   └── programmateur/
│       ├── schema-programmateur.png
│       └── gerber-programmateur.zip
└── images/
    ├── radio-boitier.jpg
    ├── radio-carte.jpg
    ├── carte-programmation.jpg
    └── chargeur-lifepo4.jpg
```

---

## Documentation

- Radio library by Matthias Hertel — <https://github.com/mathertel/Radio>
- MiniCore by MCUdude — <https://github.com/MCUdude/MiniCore>
- MiBoxer C4 charger manual — <https://www.manualslib.com/manual/1345390/Miboxer-C4.html>
- RDA5807M datasheet — *RDA5807M – Single-Chip Broadcast FM Radio Tuner*, RDA Microelectronics, Rev. 1.0, May 2011. The manufacturer marks this document “Confidential,” so I have left it out of the repository. It can be found online by its title.
- ATmega328P datasheet — *ATmega48A/PA/88A/PA/168A/PA/328/P* (Microchip, DS40002061A), under “Documents” on the product page — <https://www.microchip.com/en-us/product/atmega328p>
- Microchip application note **AN2519**, *AVR® Microcontroller Hardware Design Considerations* (DS00002519B), covers power and decoupling, the RESET connection, programmer connections, and crystals. Search for “AN2519” on Microchip's website.

---

## Possible improvements

- Use a power supply that keeps the tuner and its I²C lines within their electrical limits across the cell's full voltage range.
- Measure the cell voltage using the ATmega's internal 1.1 V reference to indicate a low battery and help avoid deep discharge.
- Store the last station and volume in EEPROM.
- Allow the volume to keep changing while a button is held down.
- Add a standard 2×3 ISP connector to the programming board for connecting the USBasp without jumper wires.

---

*Project by Philippe Costes*

> Thanks to ChatGPT for reviewing the README and helping clarify the explanation of the high-pass filter.
