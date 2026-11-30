# DAQ Module — Sensor Data Logger

A compact sensor logging board for the **Gaucho Rocket Project (2026–27)**, designed by **Andrew Liu** at UC Santa Barbara. It replaces a perfboard-based logging system with a dedicated PCB for collecting rocket temperature and pressure data, with connections for future telemetry and sensor expansion.

![3D render of the Gaucho Rocket Project sensor data logger PCB](docs/images/daq-board.png)

## Key features

| Feature | Details |
| --- | --- |
| Microcontroller | STM32L496RET6 |
| Temperature | Four MAX31856 thermocouple interfaces |
| Pressure | Four 4–20 mA inputs with 130 Ω shunts and ADC protection |
| Storage | microSD via SDMMC |
| Connectivity | SPI expansion, two UART headers, USB-C, and SWD |
| Expansion | 4-to-16 decoder for SPI chip selection |
| Power | 9–12.6 V LiPo input; 15 V, 5 V, and 3.3 V rails; USB/battery power mux |
| Protection | Reverse-polarity protection, TVS/ESD protection, and a soft-start eFuse on the sensor supply |
| PCB | Four layers, approximately 78.68 × 71.02 mm |

## Design files

- [KiCad project](hotfire-board/Hotfire-Board.kicad_pro), [schematic](hotfire-board/Hotfire-Board.kicad_sch), and [PCB layout](hotfire-board/Hotfire-Board.kicad_pcb)
- [Custom symbols, footprints, and 3D models](hotfire-board/Project%20Libraries/)
- [Production exports](hotfire-board/production/): fabrication ZIP, BOM, and component placement files
- [Full design write-up](docs/Sensor_Data_Logger_Write_up.pdf): design rationale, power architecture, sensor interfaces, and PCB layout

Open the project in KiCad 10 or a compatible newer version. Keep the bundled libraries alongside the project so its relative library paths resolve.

## Firmware

The [firmware](firmware/) is a Zephyr C++ application for the STM32L496RE. It
acquires four pressure channels at a 1 kHz frame target and four MAX31856
thermocouple channels at a 10 Hz frame target, buffers samples in RAM, and
writes RTC-timestamped CSV sessions to microSD. A USB CDC shell provides sensor,
storage, timing, and system diagnostics. USART1 carries RTC commands and a
heartbeat; USART3/J4 provides an optional 115200-baud computer monitor at 100 Hz
pressure and 10 Hz temperature after the computer sends `START`.

The application uses the `nucleo_l496zg` build target with a custom board
overlay. See the [firmware README](firmware/README.md) for environment setup,
wiring, live-monitor format, build commands, and flashing through an ST-LINK/SWD
probe.
