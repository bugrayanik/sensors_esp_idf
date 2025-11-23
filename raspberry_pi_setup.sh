#!/bin/bash
# Raspberry Pi 5 Home Server Setup Script
# Run this on your Raspberry Pi to set up MQTT broker and monitoring

echo "=================================================="
echo "ESP32 Sensor Home Server Setup"
echo "=================================================="
echo ""

# Update system
echo "[1/5] Updating system packages..."
sudo apt update && sudo apt upgrade -y

# Install Mosquitto MQTT Broker
echo "[2/5] Installing Mosquitto MQTT Broker..."
sudo apt install mosquitto mosquitto-clients -y
sudo systemctl enable mosquitto
sudo systemctl start mosquitto

# Test MQTT
echo "[3/5] Testing Mosquitto installation..."
sleep 2
if sudo systemctl is-active --quiet mosquitto; then
    echo "✓ Mosquitto is running"
    echo "  Listening on port 1883"
else
    echo "✗ Mosquitto failed to start"
    exit 1
fi

# Install Node-RED (optional, for web portal)
echo "[4/5] Installing Node-RED (this may take a few minutes)..."
read -p "Install Node-RED for web dashboard? (y/n): " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    bash <(curl -sL https://raw.githubusercontent.com/node-red/linux-installers/master/deb/update-nodejs-and-nodered)
    sudo systemctl enable nodered
    sudo systemctl start nodered

    # Install Node-RED Dashboard
    cd ~/.node-red
    npm install node-red-dashboard

    echo "✓ Node-RED installed and running"
    echo "  Access at: http://$(hostname -I | awk '{print $1}'):1880"
fi

# Create Python monitoring script
echo "[5/5] Creating Python MQTT monitoring script..."
cat > ~/sensor_monitor.py << 'EOF'
#!/usr/bin/env python3
"""
Simple MQTT Sensor Monitor for ESP32 Multi-Sensor
Subscribe to all sensor topics and display in terminal
"""

import paho.mqtt.client as mqtt
import json
from datetime import datetime
import os

def clear_screen():
    os.system('clear' if os.name == 'posix' else 'cls')

def on_connect(client, userdata, flags, rc):
    if rc == 0:
        print("✓ Connected to MQTT Broker")
        client.subscribe("home/sensors/#")
    else:
        print(f"✗ Connection failed with code {rc}")

def on_message(client, userdata, msg):
    timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")

    # Handle combined JSON payload
    if msg.topic.endswith("/all"):
        try:
            data = json.loads(msg.payload.decode())
            clear_screen()
            print("=" * 60)
            print(f"  ESP32 Sensor Dashboard - {timestamp}")
            print("=" * 60)
            print(f"\nDevice: {data['device_id']}\n")

            if 'hm3301' in data:
                pm = data['hm3301']
                print("┌─ Air Quality (HM3301) ──────────────────────")
                print(f"│  PM1.0:  {pm['pm1_0']:4d} μg/m³")
                print(f"│  PM2.5:  {pm['pm2_5']:4d} μg/m³")
                print(f"│  PM10:   {pm['pm10']:4d} μg/m³")
                print("└─────────────────────────────────────────────\n")

            if 'bme688' in data:
                env = data['bme688']
                print("┌─ Environment (BME688) ──────────────────────")
                print(f"│  Temperature:    {env['temperature']:6.2f} °C")
                print(f"│  Humidity:       {env['humidity']:6.2f} %RH")
                print(f"│  Pressure:       {env['pressure']:7.2f} hPa")
                print(f"│  Gas Resistance: {env['gas_resistance']:8.0f} Ω")
                print("└─────────────────────────────────────────────\n")

            if 'scd41' in data:
                co2 = data['scd41']
                print("┌─ CO2 Sensor (SCD41) ────────────────────────")
                print(f"│  CO2:         {co2['co2']:5d} ppm")
                print(f"│  Temperature: {co2['temperature']:6.2f} °C")
                print(f"│  Humidity:    {co2['humidity']:6.2f} %RH")
                print("└─────────────────────────────────────────────\n")

        except json.JSONDecodeError:
            print(f"Error decoding JSON from {msg.topic}")
        except Exception as e:
            print(f"Error: {e}")

    # Handle status messages
    elif msg.topic.endswith("/status"):
        status = msg.payload.decode()
        print(f"[{timestamp}] Device status: {status}")

def main():
    client = mqtt.Client()
    client.on_connect = on_connect
    client.on_message = on_message

    print("Starting MQTT Sensor Monitor...")
    print("Connecting to localhost:1883...")

    try:
        client.connect("localhost", 1883, 60)
        client.loop_forever()
    except KeyboardInterrupt:
        print("\nShutting down...")
        client.disconnect()
    except Exception as e:
        print(f"Error: {e}")

if __name__ == "__main__":
    main()
EOF

chmod +x ~/sensor_monitor.py

# Install Python MQTT client
sudo apt install python3-paho-mqtt -y

echo ""
echo "=================================================="
echo "Setup Complete!"
echo "=================================================="
echo ""
echo "Your Raspberry Pi IP: $(hostname -I | awk '{print $1}')"
echo ""
echo "Next steps:"
echo "1. Update ESP32 wifi_config.h with your WiFi credentials"
echo "2. Update ESP32 mqtt_client.h with this Raspberry Pi IP"
echo "3. Flash the ESP32 and power it on"
echo ""
echo "To monitor sensor data:"
echo "  $ python3 ~/sensor_monitor.py"
echo ""
echo "To view raw MQTT messages:"
echo "  $ mosquitto_sub -h localhost -t 'home/sensors/#' -v"
echo ""
if [[ $REPLY =~ ^[Yy]$ ]]; then
    echo "Node-RED Dashboard: http://$(hostname -I | awk '{print $1}'):1880"
fi
echo ""
