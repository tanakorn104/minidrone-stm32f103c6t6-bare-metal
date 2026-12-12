# Mini drone from scratch & Bare-Metal Flight Firmware

> **Work in Progress (Active Development)**  
> This repository is currently under active development. Hardware iterations, firmware modules, and documentation are being updated continuously.

---

##  Overview
An end-to-end custom drone development project combining **3D-printed mechanical frame design in SolidWorks**, **custom motor driver circuitry**, and **bare-metal C++ embedded firmware** (built without high-level HAL abstractions, utilizing custom linker scripts and direct register-level peripheral control).

---

##  Repository Structure

```text
├── cad/
│   └── droneprintdemo1.STL    # 3D printable drone frame prototype
├── docs/
│   ├── Assem1.jpg             # 3D CAD assembly overview (View 1)
│   ├── Assem2.jpg             # 3D CAD assembly overview (View 2)
│   ├── circuiteSchema.jpg     # Hardware & motor driver schematic
│   ├── drone.jpg              # Physical prototype build
│   └── motordriver.jpg        # Motor driver hardware setup
├── main.cpp                   # Main control loop and system entry point
├── tkinit.hpp                 # System clock and core hardware initialization
├── tim2.hpp                   # Timer 2 peripheral driver (PWM / timing control)
├── usart1.hpp                 # USART1 serial communication driver (telemetry/debug)
├── linker.ld                  # Custom memory layout and linker script
└── Makefile                   # Automated build system (ARM GCC toolchain)
```

---

##  Hardware & Mechanical Design

### 3D CAD & Frame Prototype
* **Interactive 3D Model:** View the printable frame directly in GitHub via [`cad/droneprintdemo1.STL`](cad/droneprintdemo1.STL).
* **Assembly & Prototype:**

| CAD Assembly (View 1) | CAD Assembly (View 2) | Physical Prototype |
| :---: | :---: | :---: |
| ![Assembly 1](docs/Assem1.jpg) | ![Assembly 2](docs/Assem2.jpg) | ![Drone Prototype](docs/drone.jpg) |

### Electronics & Motor Control
* **Circuit Schematic:** ![`docs/circuiteSchema.jpg`](docs/circuiteSchema.jpg)
* **Motor Driver Setup:** ![`docs/motordriver.jpg`](docs/motordriver.jpg)


### Final Drone Weight 
- **Weight Optimization:** Removed non-essential sections from the frame geometry, reducing total frame weight by approximately **6 g**.
* ![`docs/droneweight.jpg`](docs/droneweight.jpg)

---

## Bill of Materials (BOM)

### 1. Flight Controller, Sensors 
| Component | Qty | Role / Engineering Notes |
| :--- | :---: | :--- |
| **STM32F103C6T6** | 1 | Main ARM Cortex-M3 microcontroller running bare-metal C++ flight firmware |
| **ST-Link V2** | 1 | SWD programmer and hardware debugger for flashing firmware |
| **MPU6050** | 1 | 6-axis IMU (3-axis gyroscope + 3-axis accelerometer) for attitude estimation |
| **BMP280** | 1 | Barometric pressure sensor for altitude hold and vertical velocity tracking |
| **AA102 RF Module (No External Antenna)** | 1 | Compact 2.4 GHz wireless transceiver on the drone side for RC commands and telemetry |

### 2. Brushed Motor Driver Circuit (4-Channel)
| Component | Qty | Role / Engineering Notes |
| :--- | :---: | :--- |
| **AO3400 N-Channel MOSFET** | 4 | Low-side PWM power switching for each motor channel |
| **SS34 / 1N5822 Schottky Diode** | 4 | Freewheeling (flyback) diode across motor terminals to suppress inductive voltage spikes |
| **200 Ω Resistor (1206 SMD)** | 4 | Gate series resistor to limit inrush current and protect STM32 GPIO pins |
| **10 kΩ Resistor (1206 SMD)** | 4 | Gate pull-down resistor to keep MOSFETs off during MCU reset or boot |

### 3. Power System & Wiring
| Component | Qty | Role / Engineering Notes |
| :--- | :---: | :--- |
| **GNB 1S 550mAh 100C LiHV Battery** | 1 | High-discharge 1S LiHV pack (3.8 V nominal / 4.35 V max) |
| **TPS63020 Buck-Boost Converter** | 1 | Regulates a stable 3.3 V rail for the MCU and sensors despite 1S battery voltage sag under load |
| **TP4056 Charger Module** | 1 | Dedicated 1S LiPo/LiHV battery charging board |
| **XT30 Battery Connector** | 1 | Main power connector (adapted manually from an A30 connector due to local stock availability) |
| **24 AWG Silicone Wire** | — | High-current power bus wiring for the motor driver stage |
| **28 AWG Silicone Wire** | — | Low-current signal lines (I2C/UART/PWM) and 3.3 V sensor rails |

### 4. Airframe, Propulsion & Mechanical Hardware
| Component | Qty | Role / Engineering Notes |
| :--- | :---: | :--- |
| **Custom 3D-Printed Frame** | 1 | Designed in SolidWorks; trimmed non-essential geometry to cut weight by ~6 g |
| **8520 Coreless DC Motors (1.0 mm Shaft)** | 4 | High-RPM 8.5 × 20 mm brushed motors (2 CW + 2 CCW) driving the propulsion system |
| **65 mm Propellers (2 CW + 2 CCW) (1.0 mm Shaft)** | 4 | Planned upgrade from the 55 mm propellers shown in prototype photos; fits directly with zero frame modification |
| **M2.5 × 3 × 4 mm Brass Heat-Set Inserts** | 4 | Threaded brass inserts embedded into the 3D-printed frame |
| **M2.5 × 5 mm Screws** | 4 | Fasteners for securing the airframe and mounting hardware |

### 5. Ground Control / Custom RC Transmitter
| Component | Qty | Role / Engineering Notes |
| :--- | :---: | :--- |
| **ESP32-WROOM-32** | 1 | Transmitter microcontroller for reading analog stick inputs and packetizing control frames |
| **AA102 RF Module (With External Antenna)** | 1 | Ground-station 2.4 GHz transceiver with external antenna for stronger link range |
| **Repurposed Analog Joystick / Gamepad** | 1 | Salvaged dual-axis analog gimbals/potentiometers for manual flight control |


##  Firmware Architecture (Bare-Metal C++)
The flight firmware is written from scratch in C++ targeting ARM Cortex-M architecture, focusing on deterministic execution and low-level hardware control:
* **Memory Management (`linker.ld`):** Custom section definitions for Flash and SRAM allocation.
* **Core Initialization (`tkinit.hpp`):** Low-level clock tree and peripheral bus setup.
* **Actuator Control (`tim2.hpp`):** Hardware timer configuration for PWM signal generation.
* **Communication (`usart1.hpp`):** Register-level UART driver for telemetry output and debugging.

---

##  Build Instructions

### Prerequisites
* `arm-none-eabi-gcc` toolchain
* `make`
* Flashing tool (e.g., ST-Link V2,STM32CubeProgrammer)

### Compiling the Firmware
```bash
# Build .elf and .bin binaries
make

# Clean build artifacts
make clean
```


---

##  Development Roadmap
- [x] Initial 3D frame prototype design (`droneprintdemo1.STL`)
- [x] Custom linker script (`linker.ld`) and `Makefile` build pipeline
- [x] Low-level peripheral drivers (`TIM2`, `USART1`, system init)
- [x] Motor driver circuit integration and bench testing
- [ ] IMU sensor integration (I2C/SPI driver implementation)
- [ ] PID attitude stabilization control loop
- [ ] Flight test telemetry logging & frame weight optimization

---

##  License
* **Firmware & Build Scripts:** Licensed under the [MIT License](LICENSE).
* **3D CAD Models & Hardware Documentation:** Licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).