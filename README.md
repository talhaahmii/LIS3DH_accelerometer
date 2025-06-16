# 🧭 LIS3DH / LIS2DH12 Accelerometer Driver for Zephyr

This repository contains a lightweight SPI driver and example application for the **LIS3DH / LIS2DH12** 3-axis accelerometer using the **Zephyr RTOS**. It is built using direct register access for maximum control and minimal overhead — no Zephyr sensor framework is used.

## 🚀 Features

- ✅ Acceleration readout (X, Y, Z) in raw, g, or mg
- ✅ Runtime detection of resolution (8-bit, 10-bit, 12-bit)
- ✅ Runtime configuration of full-scale range (±2g, ±4g, ±8g, ±16g)
- ✅ Data-ready check using `STATUS_REG`
- ✅ Internal temperature sensor readout (8-bit, relative)
- ✅ Motion detection with interrupt on `INT1`
- ✅ Output Data Rate (ODR) change at runtime
- ✅ Clean modular driver structure (`.c/.h`)

## 📁 Project Structure

├── CMakeLists.txt
├── README.md
├── src/
│   ├── main.c               # Zephyr application code
│   └── LIS3DH/
│       ├── lis3dh.c         # Custom LIS3DH/LIS2DH12 driver
│       └── lis3dh.h         # Header with APIs and register defs
├── boards/
│   └── your\_board.overlay   # SPI + interrupt GPIO config


## 🔧 Hardware & Wiring

- LIS3DH/LIS2DH12 must be connected via **SPI**:
  - CS → GPIO (e.g. `P1.04`)
  - SCK, MISO, MOSI → SPI bus pins
- `INT1` (interrupt) connected to any GPIO (e.g. `P0.10`)

## ✍️ Example Output

LIS2DH12 Demo Start
WHO_AM_I value: 0x33
Xg: 0.012, Yg: -0.004, Zg: 0.998
Temp raw: 4
[INT] Motion detected!

## 🧪 Tested With

* **Board**: nRF52840 DK
* **Sensor**: LIS3DH over SPI

## 🤝 Contributing

Pull requests and issues are welcome! Feel free to fork this repo, improve it, and submit your changes.


Let me know if you'd like:
- A GitHub Actions CI workflow
- A markdown badge (build status, license, etc.)
- To convert this to a reusable Zephyr module (`zephyr/module.yml` style)
```
