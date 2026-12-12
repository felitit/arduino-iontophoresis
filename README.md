# Arduino Iontophoresis Device

> Battery-powered iontophoresis controller with a treatment timer, automatic polarity reversal and a live current readout.

<!-- Add a photo or demo GIF: docs/assets/demo.gif -->

**Safety notice:** this circuit passes current through the body. It is an educational prototype, not a certified medical device. Do not use it without medical advice, never connect it to a person while it is charging or powered from mains, and verify the current limit with a multimeter and a dummy load before anything else.

## Overview

An Arduino Nano runs the user interface and timing. A rotary encoder sets the treatment time, an SSD1306 OLED shows the countdown, and a two-channel relay module switches the output polarity. An INA219 measures the output current for display.

The firmware does not regulate or limit the output current. That has to be set in hardware on the XL4015 CC/CV module.

## Key Features

- **Adjustable timer:** 1 to 40 minutes, 20 by default.
- **Polarity reversal:** at the halfway point both relays are opened for 50 ms before the reverse direction is enabled.
- **Live readout:** remaining time, current in mA, current direction and a progress bar.
- **Battery check:** charge level of a 4S pack is shown as a percentage, and treatment does not start at 12.8 V or below.
- **Manual stop:** pressing the encoder button during treatment opens both relays.

The on-screen text is in Turkish.

## Tech Stack / Bill of Materials

### Software

- Arduino (C++)
- Adafruit GFX Library
- Adafruit SSD1306
- Adafruit INA219

### Hardware

| Component | Specification / Model | Quantity | Notes |
| :--- | :--- | :---: | :--- |
| Microcontroller | Arduino Nano | 1 | Main controller |
| Display | 128x64 I2C OLED (SSD1306) | 1 | Address 0x3C |
| Current sensor | INA219 breakout | 1 | Current readout |
| Input | KY-040 rotary encoder | 1 | Time setting, start/stop |
| Relay module | 2-channel, 5 V | 1 | Output polarity |
| Voltage sensor | 0-25 V module | 1 | Battery voltage |
| CC/CV converter | XL4015 | 1 | Output voltage and current limit |
| Buck converter | LM2596 | 1 | Voltage step-down |
| Battery protection | 4S BMS | 1 | For a 4S lithium pack |
| Charger module | TP4056 | 1 | |
| Switch | SPST toggle | 1 | Power |

## Wiring

The Fritzing source is in [hardware/iontophoresis.fzz](hardware/iontophoresis.fzz).

<!-- Add an exported diagram: docs/assets/diagram.png -->

Arduino connections used by the firmware:

| Arduino pin | Connected to |
| :--- | :--- |
| D2 | Encoder CLK |
| D3 | Encoder DT |
| D4 | Encoder SW |
| D5 | Relay IN1 (forward) |
| D6 | Relay IN2 (reverse) |
| A0 | Voltage sensor output |
| A4 (SDA) | OLED and INA219 SDA |
| A5 (SCL) | OLED and INA219 SCL |

## Getting Started

### Prerequisites

- Arduino IDE or `arduino-cli`
- An Arduino Nano and a USB cable

### Installation & Setup

1. Clone the repository:

   ```bash
   git clone https://github.com/felitit/arduino-iontophoresis.git
   cd arduino-iontophoresis
   ```

2. Install the libraries:

   ```bash
   arduino-cli core install arduino:avr
   arduino-cli lib install "Adafruit GFX Library" "Adafruit SSD1306" "Adafruit INA219"
   ```

3. Compile and upload, replacing `<port>` with your serial port:

   ```bash
   arduino-cli compile --fqbn arduino:avr:nano firmware/iontophoresis
   arduino-cli upload --fqbn arduino:avr:nano --port <port> firmware/iontophoresis
   ```

   Some Nano clones need `--fqbn arduino:avr:nano:cpu=atmega328old`.

## Usage

1. Turn the encoder to set the treatment time.
2. Press the encoder button to start.
3. Press it again to stop early. Otherwise the relays open when the timer reaches zero.

### Calibration

- The battery voltage multiplier (`22.553` in `pilBilgisiGuncelle()`) depends on the voltage sensor and the Arduino's 5 V reference. Compare the reading with a multimeter and adjust it.
- The firmware assumes relay inputs are active-high. Many relay modules are active-low; check yours before connecting a load.

Serial output at 9600 baud reports battery voltage and percentage every 5 seconds.

## Known Limitations

- [ ] No firmware cut-off on overcurrent
- [ ] Battery voltage is only checked when a treatment starts
- [ ] The timer setting is not kept after power-off

## License

This project is licensed under the MIT License. See [LICENSE](LICENSE).
