# IoT-Based Cold Chain Monitoring System for Vaccines

- A portable IoT-based cold chain monitoring system for temperature-sensitive medical products.

- Continuously monitors the internal temperature of the carrier and ensure it remains within the 2–8°C range.

- Provides real-time alerts when the temperature exceeds safe limits.

- Detects and records lid opening events during transportation.

- Maintains a temperature history and transport log for each trip.

- Displays important information such as temperature, and system status.

- Generates a transport compliance report containing maximum/minimum temperature, violations, and overall PASS/FAIL status.

#### Tech stack:

| Category               | Technology                                                    |
| ---------------------- | ------------------------------------------------------------- |
| Microcontroller        | ESP32                                                         |
| Programming Language   | C/C++                                                         |
| IDE                    | Arduino IDE                                                   |
| Temperature Sensor     | DS18B20                                                       |
| Display                | 16x2 I2C LCD                                                  |
| Connectivity           | WiFi                                                          |
| Communication Protocol | HTTPS                                                         |
| Remote Monitoring      | Telegram Bot API                                              |
| Libraries              | OneWire, DallasTemperature, UniversalTelegramBot, ArduinoJson |
| Output Indicators      | LEDs                                                          |
| Power Supply           | Batteries                                                     |
