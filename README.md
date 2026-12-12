# esp32_plant_monitor
Automatic plant monitor that detects moisture in the soil, then evaluates if the plant needs water. If the plant needs water, it will send a message to the user via Telegram and automatically water the plant using the ESP32 and the IRLZ44N MOSFET transistor to send signals to the water pump.

## Demo

[Link to demo video (youtube)]

[Finished build photo]

## How it works

1. A capacitive soil moisture sensor is read on an ESP32 analog pin and converted to a 0-100% moisture value using two calibration points (dry and wet).
2. When moisture drops below a threshold, an LED turns on and a Telegram message is sent. Only one alert is sent per dry spell, and the alert re-arms once the soil recovers.
3. The ESP32 switches a 5V pump through an IRLZ44N MOSFET, runs it for 3 seconds, then waits a minute for the water to soak in before it can run again.

## Hardware

| Part                                             | Notes                                                 |
|--------------------------------------------------|-------------------------------------------------------|
| Freenove ESP32-WROVER board                      | Any ESP32 with WiFi should work                       |
| Capacitive soil moisture sensor v1.2             | Capacitive, not resistive, so it doesn't corrode      |
| IRLZ44N logic-level N-channel MOSFET             | Switches the pump. An IRFZ44N will not work from 3.3V |
| 1N4007 diode                                     | Flyback protection across the pump                    |
| 5V mini submersible pump (3W)                    | Draws about 600 mA                                    |
| 5V USB charger and USB-A screw-terminal breakout | Powers the pump separately from the ESP32             |
| LED, 220 ohm resistor                            | Dry indicator                                         |
| 220 ohm and 10k ohm resistors                    | MOSFET gate resistor and pull-down                    |
| Breadboard and jumper wires                      |                                                       |

## Wiring

| From                | To                                                       |
|---------------------|----------------------------------------------------------|
| Sensor VCC          | ESP32 3V3                                                |
| Sensor GND          | ESP32 GND                                                |
| Sensor signal       | GPIO32                                                   |
| GPIO13              | 220 ohm resistor, then LED long leg. LED short leg to GND|
| GPIO27              | 220 ohm resistor, then MOSFET gate                       |
| MOSFET gate         | 10k ohm resistor to GND (keeps the pump off during boot) |
| MOSFET source       | GND                                                      |
| MOSFET drain        | Pump negative wire                                       |
| Pump positive wire  | +5V from the external USB supply                         |
| 1N4007 diode        | Across the pump, striped end toward +5V                  |
| External supply GND | Same GND as the ESP32 (shared ground is required)        |

The pump runs from its own 5V supply, not from the ESP32. Never connect the +5V of the external supply to the ESP32's own 5V pin.

[Digital schematic of circuit]

## Setup

1. Install the [Arduino IDE](https://www.arduino.cc/en/software) and add ESP32 support (Boards Manager, search "esp32" by Espressif).
2. Create a Telegram bot with @BotFather and copy the bot token. Message your new bot once, then open `https://api.telegram.org/bot<YOUR_TOKEN>/getUpdates` in a browser (replace `<YOUR_TOKEN>` with your token, without the angle brackets) to find your chat ID.
3. Copy `secrets.example.h` to a new file named `secrets.h` in the same folder and fill in your WiFi name, WiFi password, bot token, and chat ID. The ESP32 needs a **2.4 GHz** network. `secrets.h` is listed in `.gitignore`, so it is never uploaded.
4. Put `Plant_Monitor.ino` in a folder named `Plant_Monitor`, open it in the Arduino IDE, select **ESP32 Wrover Module**, and upload.
5. Open the Serial Monitor at 115200 baud to see readings.

## Calibration

Edit these constants at the top of `Plant_Monitor.ino`:

| Constant      | Meaning                                               |
|---------------|-------------------------------------------------------|
| `DRY`         | Sensor reading in dry soil (0%)                       |
| `WET`         | Sensor reading in freshly watered soil (100%)         |
| `THRESHOLD`   | Moisture percentage below which the plant needs water |
| `PUMP_RUN_MS` | How long the pump runs each time                      |
| `COOLDOWN_MS` | Minimum time between waterings                        |

My readings: about 2350 in open air and about 500 with the sensor tip in water. Calibrating in real soil gives better results, since soil never gets as wet as a glass of water.

## What I learned

While testing the ADC pin, I used a potentiometer as a stand-in for the sensor and touched a jumper from the pin to 3V3. That created a near short across part of the pot, and it overheated and smoked. I unplugged everything, traced the cause, and changed my test procedure so the pin is only ever connected to a sensor signal line.

Other lessons: I applied what I learned in my Introduction to Electronics class about switching a motor with a MOSFET and a flyback diode. I also found that the pump needs its own supply with a shared ground, and that breadboard rail labels can't be trusted until you check what they're actually wired to.

## Notes

- Keep your bot token and WiFi password out of version control. If a token leaks, revoke it with `/revoke` in @BotFather.
- Use only the sensor's signal wire on the ADC pin. Never connect a power rail directly to it.
