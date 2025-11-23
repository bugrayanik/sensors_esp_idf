# Sensor Readings Guide

## Understanding Your Sensor Values

### 🌫️ HM3301 - Air Quality (PM2.5) Sensor

**What it measures:**
- Particulate Matter in the air (dust, smoke, pollen, pollution)

**Values shown:**
- **PM1.0**: Particles smaller than 1.0 micrometers
- **PM2.5**: Particles smaller than 2.5 micrometers (most important for health)
- **PM10**: Particles smaller than 10 micrometers

**Air Quality Index (based on PM2.5):**
- 🟢 **0-12 μg/m³**: GOOD - Air quality is excellent
- 🟡 **13-35 μg/m³**: MODERATE - Acceptable for most people
- 🟠 **36-55 μg/m³**: UNHEALTHY (Sensitive) - Sensitive groups should limit outdoor activity
- 🔴 **56-150 μg/m³**: UNHEALTHY - Everyone may experience effects
- 🟣 **151-250 μg/m³**: VERY UNHEALTHY - Health warnings
- 🟤 **250+ μg/m³**: HAZARDOUS - Emergency conditions

**Your current reading:** ~128-150 μg/m³ = 🔴 **UNHEALTHY**

**What this means:**
- Your air quality is poor (likely due to indoor air pollution, cooking, or outdoor pollution)
- Consider: Opening windows, using air purifier, checking outdoor AQI
- Reduce activity if you have respiratory issues

---

### 🌡️ BME688 - Environmental Sensor

**What it measures:**
- Temperature
- Humidity
- Air Pressure
- Gas Resistance (air quality indicator)

**⚠️ CURRENT ISSUE WITH YOUR BME688:**
Your BME688 is showing **-40.95°C** which is clearly wrong (SCD41 shows correct ~27.7°C)

**Possible causes:**
1. **Faulty sensor module** - The BME688 chip itself may be defective
2. **Manufacturing defect** - Some BME688 modules have quality issues
3. **Not entering measurement mode** - Sensor stuck in sleep mode

**What to do:**
- The sensor IS detected on I2C (address 0x77) ✓
- It responds to commands ✓
- But readings are invalid ✗
- **Recommendation:** This BME688 module appears to be faulty. You may need to replace it.

**Normal values should be:**
- Temperature: 15-30°C (room temperature)
- Humidity: 30-70% RH
- Pressure: 980-1020 hPa (varies by altitude/weather)
- Gas Resistance: 10,000-300,000 Ω (higher = better air quality)

---

### 💨 SCD41 - CO2 Sensor

**What it measures:**
- CO2 concentration in the air
- Temperature
- Humidity

**CO2 Levels Guide:**
- 🟢 **400-1000 ppm**: GOOD - Fresh air, optimal conditions
- 🟡 **1000-1500 ppm**: MODERATE - Ventilate room
- 🟠 **1500-2000 ppm**: POOR - Open windows now!
- 🔴 **2000-5000 ppm**: BAD - Drowsiness, poor concentration
- 🟣 **5000+ ppm**: DANGEROUS - Health risk, evacuate

**Your current reading:** ~590-860 ppm = 🟢 **GOOD**

**What this means:**
- Your indoor CO2 levels are healthy
- Room has good ventilation
- No action needed

**Temperature & Humidity:**
- Your SCD41 shows correct temperature: **~27.7°C** (room temp)
- Humidity: **~48%** (comfortable level)

---

## Sensor Summary

| Sensor | Status | Reading | Verdict |
|--------|--------|---------|---------|
| **HM3301** | ✓ Working | PM2.5: ~128-150 μg/m³ | 🔴 Air quality is UNHEALTHY |
| **BME688** | ⚠️ FAULTY | Temp: -40.95°C | Module appears defective |
| **SCD41** | ✓ Working | CO2: ~590-860 ppm | 🟢 CO2 levels are GOOD |

---

## Recommendations

### Immediate Actions:
1. **Air Quality (PM2.5 = 150 μg/m³):**
   - Open windows for ventilation
   - Check if there's outdoor pollution
   - Avoid cooking/smoking indoors
   - Consider using an air purifier
   - Monitor levels over time

2. **BME688 Sensor:**
   - The module appears to be faulty
   - You can continue using HM3301 and SCD41 (both work perfectly!)
   - If you need temperature/humidity, the SCD41 provides accurate readings
   - Consider replacing the BME688 module if you need gas resistance measurements

### Good News:
- ✅ HM3301 is working - You have accurate PM2.5 air quality data
- ✅ SCD41 is working - You have accurate CO2, temperature, and humidity data
- ✅ WiFi connected - System is online
- ✅ I2C pins identified correctly (GPIO17/18)

---

## Technical Details

### I2C Configuration (Working):
- **SDA**: GPIO 18
- **SCL**: GPIO 17
- **Frequency**: 100 kHz
- **Devices found:**
  - 0x40 = HM3301 (PM2.5)
  - 0x62 = SCD41 (CO2)
  - 0x77 = BME688 (Environmental) - detected but faulty

### WiFi Configuration (Working):
- **SSID**: 241
- **IP Address**: 192.168.1.12
- **Status**: Connected ✓

### MQTT Configuration:
- **Status**: Disconnected (needs MQTT broker setup)
- **Note**: Sensors work fine without MQTT

---

## Health & Safety

**PM2.5 at 150 μg/m³ (UNHEALTHY):**
- Prolonged exposure can cause:
  - Respiratory irritation
  - Aggravation of asthma
  - Reduced lung function
- **Action**: Improve ventilation, reduce sources

**CO2 at 590-860 ppm (GOOD):**
- Healthy levels
- No cognitive impairment
- Good ventilation
- **Action**: None needed

---

## Need Help?

If you want to:
- Replace the BME688 sensor
- Set up MQTT broker
- Add more sensors
- Export data to cloud

Just ask!

---

**Last Updated:** 2025-11-23
**Firmware Version:** ESP-IDF v5.3.3
