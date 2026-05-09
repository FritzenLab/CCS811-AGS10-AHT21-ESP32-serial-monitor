# CCS811 + AGS10 + AHT21 Air Quality Monitor with Xiao ESP32-C3

A simple environmental monitoring project using the Seeed Studio Xiao ESP32-C3 and three I2C sensors:

* Seeed Studio Xiao ESP32-C3
* CCS811 — eCO₂ sensor
* AGS10 — TVOC sensor
* AHT21 — Temperature and humidity sensor

The sketch performs:

* Periodic sensor acquisition every 5 seconds
* Moving average filtering for smoother visualization
* Serial output formatted for logging or plotting
* Basic fault handling and CRC validation for the AGS10
* Environmental compensation for the CCS811 using AHT21 temperature and humidity data

---

# Features

* Reads:

  * Temperature
  * Humidity
  * eCO₂
  * TVOC
* Implements moving average smoothing on all measurements
* Designed for long-term serial visualization/logging
* Uses low I2C clock speed (10 kHz) for AGS10 compatibility
* Includes heartbeat LED to detect firmware lockups

---

# Hardware Used

| Component     | Purpose                         |
| ------------- | ------------------------------- |
| Xiao ESP32-C3 | Main microcontroller            |
| CCS811        | eCO₂ air quality sensor         |
| AGS10         | TVOC gas sensor                 |
| AHT21         | Temperature and humidity sensor |

---

# Wiring

## I2C Pins

| Xiao ESP32-C3 | Function |
| ------------- | -------- |
| GPIO 6        | SDA      |
| GPIO 7        | SCL      |

All sensors share the same I2C bus.

---

# Libraries Required

Install the following Arduino libraries:

* [Adafruit CCS811 Library](https://github.com/adafruit/Adafruit_CCS811?utm_source=chatgpt.com)
* [Adafruit AHTX0 Library](https://github.com/adafruit/Adafruit_AHTX0?utm_source=chatgpt.com)
* [Adafruit Unified Sensor Library](https://github.com/adafruit/Adafruit_Sensor?utm_source=chatgpt.com)

---

# Serial Output Format

The firmware prints one line every 5 seconds:

```text
Temperature:24.52,Humidity:58.31,CCS811:612.00,AGS10:145.00
```

This format is convenient for:

* Serial Plotter
* Python logging scripts
* MQTT gateways
* CSV capture
* Data visualization tools

---

# Moving Average Filter

The project implements a custom `MovingAverage` class to smooth noisy sensor data.

Current configuration:

| Sensor      | Window Size |
| ----------- | ----------- |
| Temperature | 6 samples   |
| Humidity    | 6 samples   |
| CCS811      | 6 samples   |
| AGS10       | 6 samples   |

Since readings occur every 5 seconds, the smoothing window represents approximately:

```text
6 × 5 seconds = 30 seconds
```

of averaged sensor history.

---

# AGS10 Notes

The AGS10 sensor requires:

* A low I2C frequency (10 kHz)
* CRC validation
* A register write before requesting data

This project includes:

* CRC8 checking
* Sensor-ready verification
* Read failure handling

---

# CCS811 Environmental Compensation

The CCS811 sensor can improve eCO₂ readings when temperature and humidity are provided.

This sketch automatically feeds:

* AHT21 humidity
* AHT21 temperature

into:

```cpp
ccs.setEnvironmentalData(smoothHum, smoothTemp);
```

for better compensated measurements.

---

# Heartbeat LED

GPIO 2 toggles every 200 ms.

If the LED stops blinking, the firmware likely:

* blocked,
* crashed,
* or got stuck during sensor communication.

---

# Example Applications

* Indoor air quality monitoring
* VOC experiments
* Environmental logging
* MQTT sensor nodes
* Home automation
* Sensor comparison testing
* Data visualization experiments

---

# Possible Improvements

Ideas for future expansion:

* Wi-Fi dashboard
* MQTT publishing
* SD card logging
* OLED/e-paper display
* OTA firmware updates
* Web interface
* Deep sleep support
* Sensor calibration routines

---

# License

This project is released under the MIT License.

---

# Author

Created by Clóvis Fritzen

* [FritzenLab.net](https://fritzenlab.net?utm_source=chatgpt.com)
* [FritzenLab Brasil](https://fritzenlab.com.br?utm_source=chatgpt.com)
