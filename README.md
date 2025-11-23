# T-Display S3 Multi-Sensor MQTT System

ESP32-S3 based environmental monitoring system with MQTT support for Raspberry Pi 5 home server integration.

## Hardware

### Components
- **T-Display S3** (ESP32-S3)
- **Grove Hub** with 3 I2C sensors:
  - **HM3301** v1.0 - Laser PM2.5 Particle Sensor (I2C: 0x40)
  - **BME688** - Environmental Sensor (I2C: 0x77)
  - **SCD41** - CO2 Sensor (I2C: 0x62)

### Wiring (Grove 4-pin to T-Display S3)
```
Grove Pin 1 (VCC/Yellow)  → 3.3V
Grove Pin 2 (GND/Black)   → GND
Grove Pin 3 (SDA/White)   → GPIO 43
Grove Pin 4 (SCL/Red)     → GPIO 44
```

## Software Setup

### 1. Configure WiFi Credentials

Edit `components/wifi_manager/wifi_config.h`:
```c
#define WIFI_SSID               "YOUR_WIFI_SSID"
#define WIFI_PASS               "YOUR_WIFI_PASSWORD"
```

### 2. Configure MQTT Broker

Edit `components/mqtt_manager/mqtt_client.h`:
```c
#define MQTT_BROKER_URI     "mqtt://192.168.1.100:1883"  // Your Raspberry Pi IP
#define DEVICE_ID           "esp32_sensor_01"             // Unique device ID
```

Optional authentication:
```c
#define MQTT_USERNAME       "your_username"
#define MQTT_PASSWORD       "your_password"
```

### 3. Build and Flash

```bash
# Open ESP-IDF v5.3.3 Command Prompt
cd C:\Users\BugraY\Desktop\sensors

# Build the project
idf.py build

# Flash to ESP32
idf.py -p COM# flash monitor
```

## MQTT Topics

The ESP32 publishes sensor data to the following topics:

### Individual Sensor Topics
```
home/sensors/esp32_sensor_01/hm3301/pm1_0          (μg/m³)
home/sensors/esp32_sensor_01/hm3301/pm2_5          (μg/m³)
home/sensors/esp32_sensor_01/hm3301/pm10           (μg/m³)

home/sensors/esp32_sensor_01/bme688/temperature    (°C)
home/sensors/esp32_sensor_01/bme688/humidity       (%RH)
home/sensors/esp32_sensor_01/bme688/pressure       (hPa)
home/sensors/esp32_sensor_01/bme688/gas_resistance (Ω)

home/sensors/esp32_sensor_01/scd41/co2             (ppm)
home/sensors/esp32_sensor_01/scd41/temperature     (°C)
home/sensors/esp32_sensor_01/scd41/humidity        (%RH)

home/sensors/esp32_sensor_01/status                (online/offline)
```

### Combined JSON Topic
```
home/sensors/esp32_sensor_01/all
```

**JSON Payload Example:**
```json
{
  "device_id": "esp32_sensor_01",
  "hm3301": {
    "pm1_0": 5,
    "pm2_5": 12,
    "pm10": 18
  },
  "bme688": {
    "temperature": 22.50,
    "humidity": 45.30,
    "pressure": 1013.25,
    "gas_resistance": 125000
  },
  "scd41": {
    "co2": 650,
    "temperature": 22.80,
    "humidity": 44.50
  }
}
```

## Raspberry Pi 5 Server Setup

### 1. Install MQTT Broker (Mosquitto)

```bash
sudo apt update
sudo apt install mosquitto mosquitto-clients -y
sudo systemctl enable mosquitto
sudo systemctl start mosquitto
```

### 2. Test MQTT Connection

Subscribe to all sensor topics:
```bash
mosquitto_sub -h localhost -t "home/sensors/#" -v
```

### 3. Optional: Enable Authentication

Edit `/etc/mosquitto/mosquitto.conf`:
```
allow_anonymous false
password_file /etc/mosquitto/passwd
```

Create user:
```bash
sudo mosquitto_passwd -c /etc/mosquitto/passwd your_username
sudo systemctl restart mosquitto
```

### 4. Install Node-RED (for Web Portal)

```bash
bash <(curl -sL https://raw.githubusercontent.com/node-red/linux-installers/master/deb/update-nodejs-and-nodered)
sudo systemctl enable nodered
sudo systemctl start nodered
```

Access Node-RED at: `http://<raspberry_pi_ip>:1880`

#### Node-RED Dashboard Flow Example

1. Install dashboard nodes:
```bash
cd ~/.node-red
npm install node-red-dashboard
```

2. Create a simple flow:
   - Add MQTT input nodes for each sensor topic
   - Add gauge/chart nodes for visualization
   - Connect to dashboard UI nodes

### 5. Alternative: Python Script for Data Logging

```python
# mqtt_logger.py
import paho.mqtt.client as mqtt
import json
from datetime import datetime

def on_connect(client, userdata, flags, rc):
    print(f"Connected with result code {rc}")
    client.subscribe("home/sensors/+/all")

def on_message(client, userdata, msg):
    try:
        data = json.loads(msg.payload.decode())
        timestamp = datetime.now().isoformat()

        # Log to file or database
        with open('sensor_data.log', 'a') as f:
            f.write(f"{timestamp},{json.dumps(data)}\n")

        print(f"[{timestamp}] Received data from {data['device_id']}")

    except Exception as e:
        print(f"Error: {e}")

client = mqtt.Client()
client.on_connect = on_connect
client.on_message = on_message

client.connect("localhost", 1883, 60)
client.loop_forever()
```

Run the logger:
```bash
python3 mqtt_logger.py
```

## Sensor Reading Interval

Default: **5 seconds**

To change, edit `main/main.c`:
```c
#define SENSOR_READ_INTERVAL_MS     5000  // Change to your preferred interval
```

## Troubleshooting

### WiFi Not Connecting
- Check SSID and password in `main/wifi_config.h`
- Ensure 2.4GHz WiFi is enabled (ESP32 doesn't support 5GHz)
- Check serial monitor for error messages

### MQTT Not Connecting
- Verify Raspberry Pi IP address
- Check Mosquitto is running: `sudo systemctl status mosquitto`
- Test with mosquitto_sub on RPi
- Check firewall allows port 1883

### Sensor Not Detected
- Verify I2C wiring
- Check I2C address matches your sensor variant
- Use I2C scanner to detect devices
- Ensure 3.3V power supply is adequate

## Project Structure

```
sensors/
├── main/
│   ├── main.c                      # Main application
│   └── CMakeLists.txt
├── components/
│   ├── i2c_config/                 # I2C bus configuration
│   │   ├── i2c_config.c
│   │   ├── i2c_config.h
│   │   └── CMakeLists.txt
│   ├── hm3301/                     # HM3301 PM2.5 sensor driver
│   │   ├── hm3301.c
│   │   ├── hm3301.h
│   │   └── CMakeLists.txt
│   ├── bme688/                     # BME688 environmental sensor driver
│   │   ├── bme688.c
│   │   ├── bme688.h
│   │   └── CMakeLists.txt
│   ├── scd41/                      # SCD41 CO2 sensor driver
│   │   ├── scd41.c
│   │   ├── scd41.h
│   │   └── CMakeLists.txt
│   ├── wifi_manager/               # WiFi connection handler
│   │   ├── wifi_config.c
│   │   ├── wifi_config.h
│   │   └── CMakeLists.txt
│   └── mqtt_manager/               # MQTT client and publishing
│       ├── mqtt_client.c
│       ├── mqtt_client.h
│       └── CMakeLists.txt
├── CMakeLists.txt
├── sdkconfig.defaults
├── README.md
└── raspberry_pi_setup.sh
```

## License

This project is open source.
