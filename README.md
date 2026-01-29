# 🌡️ ESP32 Temperature Monitor + Webhook

A WiFi-enabled temperature monitoring system using ESP32 that sends data directly to [HiveFlow](https://hiveflow.ai) webhooks.

![License](https://img.shields.io/badge/license-MIT-blue.svg)
![ESP32](https://img.shields.io/badge/ESP32-DevKit%20V1-E7352C?logo=espressif)
![Arduino](https://img.shields.io/badge/Arduino-Core%203.x-00979D?logo=arduino)

## 📋 Overview

This project enables:
- Real-time temperature and humidity monitoring with DHT11 sensor
- Live data display on OLED screen
- Visual alerts using RGB LED (Green = Normal, Red = Alert)
- Direct HTTP POST to HiveFlow webhooks every 30 seconds
- Auto WiFi reconnection
- No additional bridge required (unlike Arduino UNO)

![Hardware Setup](images/setup.jpg)
*ESP32 with DHT11 sensor, OLED display, and RGB LED connected*

## 🔧 Hardware Requirements

| Component | Model | Description |
|-----------|-------|-------------|
| Microcontroller | ESP32 DevKit V1 | Main board with WiFi |
| Display | SSD1306 OLED | 0.96" 128x64 I2C |
| Temp/Humidity Sensor | HW-507 (DHT11) | Digital sensor |
| LED | HW-478 (RGB SMD 5050) | Visual indicator (common cathode) |
| Resistors | 220Ω x3 | For RGB LED |

## 📊 Architecture

```
┌─────────────────┐              ┌─────────────────┐
│  ESP32 DevKit   │    WiFi      │    HiveFlow     │
│                 │◄────────────►│    Webhook      │
│  • DHT11        │  HTTP POST   │                 │
│  • OLED 0.96"   │  (every 30s) │    Trigger      │
│  • RGB LED      │              │    → Flow       │
│  • Built-in WiFi│              │    → Action     │
└─────────────────┘              └─────────────────┘
```

## 🔌 Wiring Diagram

### OLED SSD1306 (I2C)
| OLED Pin | ESP32 Pin |
|----------|-----------|
| VCC | 3.3V |
| GND | GND |
| SCL | GPIO 22 |
| SDA | GPIO 21 |

### DHT11 (HW-507)
| Sensor Pin | ESP32 Pin |
|------------|-----------|
| S (Data) | GPIO 4 |
| + | 3.3V |
| - | GND |

### RGB LED (HW-478)
| LED Pin | ESP32 Pin |
|---------|-----------|
| R | GPIO 25 + 220Ω resistor |
| G | GPIO 26 + 220Ω resistor |
| B | GPIO 27 + 220Ω resistor |
| - (cathode) | GND |

> ⚠️ **Important**: ESP32 uses 3.3V logic. DO NOT connect 5V to GPIO pins!

## 🚀 Installation

### 1. Install Arduino IDE & ESP32 Board

1. Open Arduino IDE
2. Go to **File → Preferences**
3. Add to "Additional Board Manager URLs":
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. Go to **Tools → Board → Boards Manager**
5. Search for "ESP32" and install **esp32 by Espressif Systems**

### 2. Install Required Libraries

Go to **Sketch → Include Library → Manage Libraries** and install:
- **Adafruit GFX Library**
- **Adafruit SSD1306**
- **DHT sensor library** (by Adafruit)
- **Adafruit Unified Sensor** (dependency)

### 3. Configure the Code

Open `esp32/esp32_temp_monitor.ino` and edit:

```cpp
// WiFi credentials
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// HiveFlow webhook URL
const char* API_URL = "https://api.hiveflow.ai/api/triggers/flow/YOUR_FLOW_ID/YOUR_TOKEN";
```

### 4. Upload to ESP32

1. Connect ESP32 via USB
2. Select **Tools → Board → ESP32 Dev Module**
3. Select the correct **Port**
4. Click **Upload**

## 📡 JSON Format

The ESP32 sends data every 30 seconds:

```json
{
  "temperature": 25.50,
  "humidity": 60.00,
  "alert": false,
  "threshold": 30.0,
  "device": "ESP32-Monitor"
}
```

## 📊 Viewing Data in HiveFlow

Once configured, your temperature data will appear in the HiveFlow dashboard:

![HiveFlow Dashboard](images/hiveflow_screenshot.jpg)
*Real-time temperature monitoring in HiveFlow with webhook integration*

## ⚙️ Configuration

### Change Temperature Threshold

```cpp
const float TEMP_THRESHOLD = 30.0;  // Change value (°C)
```

### Change Send Interval

```cpp
const unsigned long API_INTERVAL = 30000;  // Milliseconds (30 seconds)
```

### Change Sensor Read Interval

```cpp
const unsigned long READ_INTERVAL = 2000;  // Milliseconds (2 seconds)
```

## 🔍 Serial Monitor Output

Open Serial Monitor at **115200 baud** to see:

```
=== ESP32 IoT Monitor ===
Connecting to WiFi: YourNetwork
.....
WiFi Connected!
IP: 192.168.1.100
DHT11 OK
System ready!
Threshold: 30.0 C
T: 25.5C | H: 60% | OK
Sending: {"temperature": 25.50, "humidity": 60.00, ...}
HTTP: 200
```

## 🐛 Troubleshooting

### OLED not displaying
- Check I2C connections (SDA → GPIO 21, SCL → GPIO 22)
- Try address `0x3D` instead of `0x3C`
- Run I2C scanner sketch to find address

### DHT11 sensor error
- Check wiring (Data → GPIO 4)
- Ensure 3.3V power supply
- Wait 2 seconds after power on

### WiFi not connecting
- Verify SSID and password (case sensitive)
- Check WiFi signal strength
- Ensure 2.4GHz network (ESP32 doesn't support 5GHz)

### LED not working
- Verify common cathode type (- pin to GND)
- Check 220Ω resistors on each color pin
- Test with simple digitalWrite first

### Upload failed
- Hold BOOT button while uploading
- Try different USB cable
- Install CP2102/CH340 USB driver

## 📁 Project Structure

```
esp32-temp-webhook/
├── esp32/
│   └── esp32_temp_monitor.ino    # Main ESP32 code
├── docs/
│   └── WIRING.txt                # Wiring diagram
├── README.md
└── LICENSE
```

## 🔄 ESP32 vs Arduino UNO

| Feature | ESP32 | Arduino UNO |
|---------|-------|-------------|
| WiFi | Built-in ✅ | Requires module |
| Direct HTTP | Yes ✅ | No (needs bridge) |
| Voltage | 3.3V | 5V |
| RAM | 520KB | 2KB |
| Speed | 240MHz | 16MHz |
| Price | ~$5-10 | ~$3-5 |

The ESP32 can send data directly to webhooks without needing a Raspberry Pi bridge!

## 🤝 Contributing

1. Fork the repository
2. Create a branch (`git checkout -b feature/new-feature`)
3. Commit your changes (`git commit -am 'Add new feature'`)
4. Push to the branch (`git push origin feature/new-feature`)
5. Open a Pull Request

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## 👤 Author

**John Olven**
- GitHub: [@johnolven](https://github.com/johnolven)
- Project: [HiveFlow](https://hiveflow.ai)

## 🔗 Related Projects

- [Arduino Temperature Monitor + Webhook](https://github.com/johnolven/hiveflow-iot-arduino-uno-r3) - Arduino UNO version with Raspberry Pi bridge

---

⭐ If you found this project useful, please give it a star on GitHub!
