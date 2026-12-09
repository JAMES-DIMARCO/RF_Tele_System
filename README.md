# RF Telemetry System

A small flight board reads motion data from an accelerometer/gyroscope and sends it over a 915 MHz LoRa radio link. A ground station receives the data, shows it on a small screen, and passes it to a PC program that draws the board's orientation in 3D and plots acceleration over time.

> **[TODO: photo of the flight board and ground station side by side]**

> **[TODO: screenshot or short video of the 3D orientation view and acceleration plot running]**

---

## How it works

```
 Flight board                                   Ground station                    PC
┌──────────────────────────┐   915 MHz LoRa   ┌─────────────────────────┐  USB  ┌──────────────────────┐
│ MPU-6050 ──I2C──► STM32  │ ───────────────► │ LilyGO TTGO LoRa32      │ ────► │ MPUdisplay.py        │
│ (accel + gyro)   F103C8  │   20-byte packets│ (ESP32 + LoRa + OLED)   │serial │ 3D view + accel plot │
│                  ──SPI──►│                  │ converts to m/s², deg/s │       │                      │
│                  SX1276  │                  │ shows values on OLED    │       │                      │
└──────────────────────────┘                  └─────────────────────────┘       └──────────────────────┘
```

### Flight board (`firmware/`)

An STM32F103C8 ("Blue Pill") runs bare-metal C written with ST's HAL library. There is no LoRa driver library: the firmware talks to the SX1276 radio by reading and writing its registers directly over SPI.

On startup it:

1. Resets the SX1276 by pulsing its reset pin.
2. Wakes the MPU-6050 and sets its digital low-pass filter.
3. Puts the SX1276 in LoRa mode and sets it to 915 MHz, spreading factor 8, CRC on, and +17 dBm output on the PA_BOOST pin.

Then it loops forever:

1. Reads 14 bytes of sensor registers from the MPU-6050 over I2C.
2. Packs the X/Y/Z acceleration and X/Y/Z rotation rate into a 20-byte packet: six 16-bit values, high byte first, followed by 8 spare bytes set to zero.
3. Writes the packet into the radio's FIFO buffer and starts a transmit.
4. Polls the radio's interrupt register until it reports "transmit done", clears the flag, and repeats.

Pin assignments (from `RF_tele_system.ioc`):

| STM32 pin | Use |
|---|---|
| PA5 / PA6 / PA7 | SPI1 SCK / MISO / MOSI to SX1276 |
| PA4 | SX1276 chip select (driven manually) |
| PB8 | SX1276 reset |
| PB6 / PB7 | I2C1 SCL / SDA to MPU-6050 |
| PA9 / PA10 | USART1 TX / RX for the GPS module (115200 baud) |

The firmware also has a function for reading one NMEA sentence from the GPS over UART.

### Ground station (`ground-station/Ground Arduino/Arduino_Main/`)

An Arduino sketch for a LilyGO TTGO LoRa32 board (ESP32 with an on-board LoRa radio and a 128×64 OLED). It listens on 915 MHz at spreading factor 8. When a packet arrives, it rebuilds the six 16-bit values and converts them to physical units, using the MPU-6050's default ranges:

- acceleration: raw ÷ 16384 × 9.81 → m/s² (±2 g range)
- rotation rate: raw ÷ 131 → degrees/second (±250 °/s range)

It shows the latest values on the OLED and prints them over USB serial at 115200 baud, once every 20 ms.

The `For_Testing/` folder has smaller sketches I used to bring up parts one at a time: reading raw GPS sentences, converting GPS `$GPRMC` sentences to decimal latitude/longitude, and parsing accelerometer/gyro text sent over a wired serial link.

### PC display (`ground-station/Ground Python/MPUdisplay.py`)

A Python script that reads lines of six comma-separated values (ax, ay, az, gx, gy, gz) from the serial port and:

1. **Calibrates the gyro.** Averages the first 200 samples while the board sits still, and subtracts that average from all later readings.
2. **Estimates orientation.** Uses a complementary filter: pitch and roll come 90% from integrating the gyro and 10% from the tilt implied by the accelerometer. Yaw comes from the gyro alone.
3. **Draws the result.** Rotates a 3D box in a VPython window to match, with a button that re-zeros the orientation.
4. **Plots acceleration.** Shows the last 200 X/Y/Z acceleration readings in a live matplotlib plot.

### PCB (`hardware/PCBproject/`)

A 2-layer KiCad board for the flight side. The microcontroller and sensors are plug-in modules, not individual chips, so the board has footprints for:

- the STM32F103C8 "Blue Pill" board
- a GY-521 (MPU-6050) module
- a GY-NEO6MV2 (NEO-6M) GPS module
- a 6-pin header (J1) that the SX1276 LoRa module plugs into
- two through-hole resistors

The custom symbols and footprints for these modules are in `PCBsymbols.kicad_sym` and `PCBfootprints.pretty/`.

> **[TODO: screenshot of the schematic and a 3D render or photo of the PCB]**

> **[TODO: SX1276 module part number/vendor, and the resistor values and their purpose]**

---

## Results

> **[TODO: radio range tested (distance, environment, antenna used)]**

> **[TODO: packets per second received at the ground station, and packet loss if measured]**

> **[TODO: flight board current draw / supply voltage, if measured]**

> **[TODO: any other test results — e.g. orientation accuracy against a known angle]**

---

## How to build it

### Parts

- STM32F103C8 "Blue Pill" board
- SX1276 LoRa module, 915 MHz **[TODO: exact module]**
- GY-521 MPU-6050 module
- GY-NEO6MV2 GPS module (optional; not needed for accel/gyro telemetry)
- LilyGO TTGO LoRa32 board, 915 MHz **[TODO: board version]**
- ST-Link programmer for the STM32
- Antennas for both radios **[TODO: antenna type]**
- The PCB from `hardware/PCBproject/`, or jumper wires using the pin table above

### 1. Flight board firmware

1. Install STM32CubeIDE. The project was generated with STM32Cube FW_F1 V1.8.7.
2. **File → Open Projects from File System** and select `firmware/RF_tele_system`.
3. Build: **Project → Build Project**.
4. Connect the ST-Link to the Blue Pill's SWD pins and run the included `RF_tele_system Debug` launch configuration to flash it.

### 2. Ground station

1. Install the Arduino IDE and add ESP32 board support.
2. Install these libraries: **Adafruit GFX**, **Adafruit SSD1306**, **Adafruit Unified Sensor**, and **LoRa** (by Sandeep Mistry, which provides `LoRa.h`).
3. Open `ground-station/Ground Arduino/Arduino_Main/Arduino_Main.ino`, select your LoRa32 board, and upload.
4. The OLED should show acceleration and gyro values once packets arrive.

### 3. PC display

1. Install Python 3 and the packages it imports:
   ```
   pip install pyserial vpython matplotlib
   ```
2. In `MPUdisplay.py`, change `'COM5'` on line 8 to the serial port of your ground station.
3. Run it with the flight board powered and sitting still, so the gyro calibration is clean:
   ```
   python MPUdisplay.py
   ```
   VPython opens the 3D view in a browser tab, and matplotlib opens the acceleration plot in its own window.

### 4. PCB

Open `hardware/PCBproject/PCBproject.kicad_pro` in KiCad 10. Fabrication files are not in the repo yet.

> **[TODO: add Gerber files to `hardware/gerbers/` and note the fab house / board specs used]**

---

## Repository layout

```
firmware/RF_tele_system/     STM32CubeIDE project for the flight board (code is in Core/Src/main.c)
ground-station/
  Ground Arduino/            Ground station sketch and bring-up test sketches
  Ground Python/             PC orientation display
hardware/
  PCBproject/                KiCad schematic and PCB
  datasheets/                STM32F103C8, SX1276, MPU-6000/6050, NEO-6 datasheets
```
