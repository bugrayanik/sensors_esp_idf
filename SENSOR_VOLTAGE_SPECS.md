# Sensor Voltage Specifications

## Official Datasheet Information

### HM3301 (PM2.5 Sensor)
**Official Datasheet:** http://www.seeedstudio.com/document/HM-3300%263600%20manual.pdf
- **Operating Voltage:** 3.3V - 5.5V DC
- **Typical:** 5V
- **Current:** 80mA (active), 3mA (sleep)
- **I2C Voltage:** 3.3V or 5V tolerant
- ✅ **Safe on 3.3V:** YES (works but 5V recommended)
- ✅ **Safe on 5V:** YES (optimal)

### BME688 (Environmental Sensor)
**Official Datasheet:** https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme688-ds000.pdf
- **Operating Voltage (VDDIO):** 1.2V - 3.6V DC
- **Typical:** 3.3V
- **Current:** 2.1mA (typical), 350µA (lowest power)
- **I2C Voltage:** 1.8V or 3.3V
- ✅ **Safe on 3.3V:** YES (optimal)
- ❌ **Safe on 5V:** NO (will damage sensor!)

### SCD41 (CO2 Sensor)
**Official Datasheet:** https://sensirion.com/media/documents/48C4B7FB/64C134E7/Sensirion_SCD4x_Datasheet.pdf
- **Operating Voltage (VDD):** 2.4V - 5.5V DC
- **Typical:** 3.3V
- **Current:** 205mA (peak measurement), 15mA (average)
- **I2C Voltage:** 1.8V or 3.3V
- ✅ **Safe on 3.3V:** YES (optimal)
- ✅ **Safe on 5V:** YES (safe)

---

## Summary Table

| Sensor | Min | Typ | Max | 3.3V Safe? | 5V Safe? |
|--------|-----|-----|-----|------------|----------|
| HM3301 | 3.3V | 5V | 5.5V | ✅ YES | ✅ YES (better) |
| BME688 | 1.2V | 3.3V | 3.6V | ✅ YES | ❌ NO! |
| SCD41 | 2.4V | 3.3V | 5.5V | ✅ YES | ✅ YES |

---

## ⚠️ CRITICAL WARNING

**Your BME688 MUST be powered by 3.3V!**
- If you're powering it with 5V → **This is why it's broken!**
- BME688 max voltage is 3.6V
- 5V will damage the internal circuitry
- This could explain the -40.95°C readings!

---

## ESP32-S3 Voltage Outputs

**T-Display S3 Provides:**
- **3V3 pin:** 3.3V output (regulated)
- **5V pin:** 5V output (from USB)
- **I2C pins (GPIO17/18):** 3.3V logic

**Most Grove sensors use:** 3.3V or 5V (sensor-dependent)

---

## How to Check What Voltage You're Using

We'll add voltage detection code to check if sensors are getting correct power.
