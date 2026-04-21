# 🌱 Smart Garden - Sistem Penyiram Otomatis Tanaman

Sistem penyiram tanaman pintar berbasis ESP8266 dengan kontrol melalui aplikasi Blynk. Menggabungkan sensor kelembaban tanah, pompa air otomatis, dan layar LCD untuk monitoring real-time.

---

## 📋 Daftar Isi
- [Fitur Utama](#fitur-utama)
- [Spesifikasi Hardware](#spesifikasi-hardware)
- [Instalasi & Setup](#instalasi--setup)
- [Konfigurasi](#konfigurasi)
- [Cara Kerja](#cara-kerja)
- [Mode Operasi](#mode-operasi)
- [Serial Log Reference](#serial-log-reference)
- [Troubleshooting](#troubleshooting)
- [Kontak & Support](#kontak--support)

---

## 🎯 Fitur Utama

✅ **Mode Otomatis**
- Deteksi kelembaban tanah real-time
- Trigger pompa otomatis saat tanah kering
- Limit watering cycle (max 3x per jam)
- Reset cycle saat tanah kembali basah

✅ **Mode Manual**
- Kontrol pompa langsung via Blynk app
- Auto-timeout 60 detik (kembali ke AUTO)
- Safety protection 7 detik

✅ **Monitoring**
- LCD 16x2 untuk tampilan lokal
- Serial logging lengkap dengan timestamp
- Blynk cloud integration
- WiFi reconnection otomatis

✅ **Optimasi**
- Efisiensi memori (39% RAM usage)
- LCD update selective (hanya area berubah)
- Throttled WiFi reconnect (5 detik interval)
- Blynk sync on startup

---

## 🔧 Spesifikasi Hardware

### Microcontroller
- **ESP8266** (NodeMCU / Wemos D1 Mini)
- Flash: 1MB
- RAM: 80KB

### Sensor & Aktuator
| Komponen | Pin | Fungsi |
|----------|-----|--------|
| Soil Moisture Sensor | A0 | Analog input |
| Water Pump Relay | D3 | Digital output |
| LCD I2C (0x27) | D1/D2 | I2C (SDA/SCL) |
| WiFi Antenna | Built-in | 2.4GHz |

### Library yang Dibutuhkan
```
- Blynk @ 1.3.2
- LiquidCrystal_I2C @ 1.1.4
- ESP8266WiFi @ 1.0
- Wire @ 1.0
```

---

## 🔌 Instalasi & Setup

### 1. Clone Repository
```bash
cd ~/PlatformIO/Projects/memek
```

### 2. Konfigurasi WiFi
Edit `src/main.cpp` baris 17-18:
```cpp
char ssid[] = "YOUR_WIFI_NAME";      // Ganti dengan SSID WiFi
char pass[] = "YOUR_WIFI_PASSWORD"; // Ganti dengan password WiFi
```

### 3. Konfigurasi Blynk
Dapatkan Auth Token dari Blynk App:
```cpp
#define BLYNK_AUTH_TOKEN "YOUR_AUTH_TOKEN"    // Baris 5
#define BLYNK_TEMPLATE_ID "TEMPLATE_ID"       // Baris 3
#define BLYNK_TEMPLATE_NAME "TEMPLATE_NAME"   // Baris 4
```

### 4. Compile & Upload
```bash
platformio run                    # Compile
platformio run --target upload    # Upload ke ESP8266
platformio device monitor         # Monitor serial output
```

### 5. Hardware Connection
Hubungkan sensor dan pompa sesuai pinout di atas, pastikan:
- Sensor soil moisture: 5V power + A0 analog
- Relay pompa: 5V + D3 (active LOW)
- LCD I2C: VCC/GND + D1(SDA)/D2(SCL)

---

## ⚙️ Konfigurasi

### Parameter Utama (src/main.cpp)
```cpp
// SYSTEM
uint8_t moistureThreshold = 50;      // Threshold kelembaban (0-100%)
unsigned long pumpLimit = 7000;      // Max pompa nyala (ms)

// SMART WATERING
unsigned long restTime = 5000;       // Delay antar watering (ms)
uint8_t maxWatering = 3;             // Max watering per jam

// AUTO MODE
uint8_t dryThreshold = 3;            // Dry count trigger (6 detik)
unsigned long manualTimeout = 60000; // Manual mode timeout (ms)
```

### Blynk Virtual Pins
| Pin | Fungsi | Tipe | Range |
|-----|--------|------|-------|
| V0 | Soil Moisture | Number | 0-100% |
| V1 | Pump Control | Switch | ON/OFF |
| V2 | Auto Mode | Switch | ON/OFF |
| V3 | Moisture Threshold | Slider | 0-100 |
| V4 | Max Watering | Slider | 1-10 |
| V5 | Mode Status | Labeled Button | AUTO/MANUAL/OFF |

---

## 🔄 Cara Kerja

### Startup Sequence
```
1. Inisialisasi Hardware (I2C, Serial, GPIO)
   ↓
2. Koneksi WiFi (timeout 10 detik)
   ↓
3. Koneksi Blynk & Sync Config (V2, V3, V4)
   ↓
4. Timer Start (Sensor 2x/detik, Protection 2x/detik)
   ↓
5. Ready → Tunggu sensor input
```

### Watering Logic
```
soilMoistureSensor() dipanggil setiap 2 detik:

IF AutoMode OFF
  → Pompa dimatikan
  
IF AutoMode ON
  → First Run?
     YES: Trigger jika moisture < threshold
     NO: Count dry detections
         Jika dryCount >= 3:
           └─ Trigger pompa
           
IF Soil Wet (moisture > threshold + 5)
  → Reset counter & cycle
  
IF Manual Timeout
  → Kembali ke AUTO mode
  
IF Pump Running > 7 detik
  → Safety shutoff (pumpProtection)
```

---

## 📟 Mode Operasi

### AUTO Mode (Default)
- Pompa ON: saat kelembaban < threshold
- Pompa OFF: manual / timeout 7 detik / cycle limit tercapai
- Monitor: Serial logs + LCD + Blynk

### MANUAL Mode
- Kontrol pompa ON/OFF via V1 (Blynk)
- Auto-timeout 60 detik → kembali ke AUTO
- Cycle counter tetap berjalan

### OFF Mode
- Pompa tidak akan menyala
- Sensor tetap aktif (monitoring)
- Bisa switch ke AUTO/MANUAL kapan saja

---

## 📡 Serial Log Reference

### Log Format
```
[timestamp(s)] [TYPE]: message
```

### Log Types & Artinya

#### INIT - Initialization
```
[0s] INIT: Initializing hardware...
[2s] INIT: System ready!
[5s] INIT: Syncing configurations from Blynk...
[6s] INIT: Configs synced - Mode: AUTO, Threshold: 50, MaxWater: 3
```

#### WIFI - Network Status
```
[1s] WIFI: Connected!
[120s] WIFI: Connection timeout!
[300s] WIFI: Attempting reconnection...
```

#### BLYNK - Cloud Connection
```
[3s] BLYNK: Connected!
[4s] BLYNK: Connection failed - using default settings
```

#### SENSOR - Soil Data
```
[30s] SENSOR: Moisture: 35% | DryCount: 3 | Mode: AUTO
[40s] SENSOR: Moisture: 42% | DryCount: 0 | Mode: MANUAL
```

#### AUTO_DEBUG - Auto Mode Diagnostic
```
[20s] AUTO_DEBUG: autoMode=T manual=F dryCount=2 threshold=3 
      pumpState=F timeDiff=2500/5000 waterCount=0/3
```
**Penjelasan:**
- `autoMode=T` → Auto mode aktif
- `manual=F` → Manual tidak aktif
- `dryCount=2` → 2x detection kering (trigger di 3)
- `threshold=3` → Trigger threshold 3
- `pumpState=F` → Pompa OFF
- `timeDiff=2500/5000` → 2500ms dari 5000ms rest time
- `waterCount=0/3` → 0 dari 3 max watering

#### PUMP - Aktuator Control
```
[25s] PUMP: ON - Starting watering cycle
[30s] PUMP: OFF - Watering count: 1/3
```

#### MODE - Mode Changes
```
[15s] MODE: AUTO mode enabled
[120s] MODE: Manual mode timeout - back to AUTO
[45s] MODE: AUTO mode disabled
```

#### AUTO - First Run Trigger
```
[5s] AUTO: First run - pump triggered
```

#### CYCLE - Watering Cycle Management
```
[60s] CYCLE: Soil wet - watering cycle reset
```

#### SAFETY - Protection System
```
[35s] SAFETY: Pump timeout - safety shutoff activated!
```

#### CONFIG - Configuration Changes
```
[50s] CONFIG: Moisture threshold changed to: 55
[45s] CONFIG: Max watering cycles changed to: 4
```

#### MANUAL - Manual Control
```
[40s] MANUAL: Pump turned ON
[45s] MANUAL: Pump turned OFF
```

---

## 🐛 Troubleshooting

### Pompa Tidak Nyala (Auto Mode)
**Masalah:** Sistem berjalan tapi pompa tidak menyala

**Solusi:**
1. Cek serial log → lihat moisture value
2. Jika moisture > threshold: turunkan `moistureThreshold` (baris 25)
3. Jika dryCount tidak naik: sensor mungkin rusak
4. Jika semua OK tapi pompa tetap OFF: cek relay wiring di D3

**Debug Tips:**
```
Monitor serial output 8 detik sekali → cari [AUTO_DEBUG]
Pastikan semua condition = TRUE:
- autoMode=T
- manual=F  
- dryCount >= threshold
- pumpState=F
- timeDiff > restTime
- waterCount < maxWatering
```

### WiFi Disconnect
**Masalah:** Serial log menunjukkan WiFi timeout

**Solusi:**
1. Cek SSID & Password yang benar
2. Pastikan ESP8266 dalam jangkauan WiFi
3. Sistem akan retry setiap 5 detik otomatis
4. Jika masih gagal, restart device

### Blynk Connection Failed
**Masalah:** BLYNK: Connection failed - using default settings

**Solusi:**
1. Cek WiFi sudah terhubung dulu
2. Verify Auth Token pada baris 5 (src/main.cpp)
3. Check internet connection stabil
4. Jika offline: sistem tetap jalan dengan default config

### LCD Tidak Menampilkan
**Masalah:** Serial log OK tapi LCD blank

**Solusi:**
1. Cek wire I2C (SDA=D1, SCL=D2)
2. Cek address I2C dengan scan: `i2cdetect` (0x27 expected)
3. Pastikan LCD power 5V
4. Cek backlight on/off via rotary

### Pompa Terus Menyala (Tidak Mati)
**Masalah:** PUMP ON tapi tidak OFF

**Solusi:**
1. Check safety timer → seharusnya OFF dalam 7 detik
2. Jika tidak: mungkin relay terjebak, cek manual OFF via V1
3. Restart device

---

## 📊 Performance Metrics

### Resource Usage
```
RAM: 39.1% (31,996 bytes dari 81,920 bytes)
Flash: 28.0% (292,907 bytes dari 1,044,464 bytes)
```

### Update Timing
```
Sensor reading: Setiap 2 detik
LCD update: Selective (hanya area berubah)
Serial log: Setiap 10 detik (SENSOR) + Event-based
Blynk sync: Saat connected + V0 update jika berubah
WiFi retry: Setiap 5 detik jika disconnect
```

### Current Draw (Estimasi)
```
Idle: ~60-80 mA
Pump ON: ~400-500 mA (tergantung motor)
Peak: ~600 mA
```

---

## 📱 Blynk App Setup

### Virtual Pins Configuration

**V0 - Soil Moisture (Number)**
- Label: "Soil Moisture"
- Pin: Virtual 0
- Range: 0-100
- Unit: %
- Read-only

**V1 - Pump Control (Button)**
- Label: "Pump"
- Pin: Virtual 1
- OnLabel: "ON"
- OffLabel: "OFF"
- Color: Green/Red

**V2 - Auto Mode (Switch)**
- Label: "Auto Mode"
- Pin: Virtual 2

**V3 - Threshold (Slider)**
- Label: "Moisture Threshold"
- Pin: Virtual 3
- Min: 0 | Max: 100

**V4 - Max Watering (Slider)**
- Label: "Max Cycles"
- Pin: Virtual 4
- Min: 1 | Max: 10

**V5 - Mode Status (Labeled Button)**
- Label: "Mode Status"
- Pin: Virtual 5
- Read-only

---

## 🔐 Security Notes

⚠️ **Important:**
- Jangan share Auth Token
- Ubah WiFi password secara berkala
- Pastikan connection aman (WPA2 minimal)
- Ganti default SSID/Password setelah setup

---

## 📝 Changelog

### v1.0.0 (Current)
- ✅ Auto watering mode dengan delay customizable
- ✅ Manual mode dengan timeout
- ✅ Blynk integration + config sync
- ✅ Serial logging dengan timestamp
- ✅ LCD optimization (selective update)
- ✅ Pump safety protection (7 sec timeout)
- ✅ WiFi throttled reconnection
- ✅ First-run trigger untuk quick start

### Future Improvements
- [ ] EEPROM save untuk config persistent
- [ ] Multiple sensor support
- [ ] Scheduling via Blynk
- [ ] Push notification alerts
- [ ] Data logging SD card

---

## 👨‍💻 Development Info

**IDE:** PlatformIO (VS Code)
**Framework:** Arduino
**Platform:** ESP8266
**Memory:** 1MB Flash, 80KB RAM

### Build & Deploy
```bash
# Build
platformio run

# Upload
platformio run --target upload

# Monitor Serial
platformio device monitor

# Clean
platformio run --target clean
```

---

## ❓ FAQ

**Q: Pompa hanya boleh nyala berapa kali?**
A: Default 3x per jam (configurable di maxWatering V4)

**Q: Bisa ganti sensor moisture?**
A: Ya, hanya ubah pin A0 & mapping logic di `map(value, 1023, 300, 0, 100)`

**Q: Apa bedanya AutoMode vs ManualMode?**
A: Auto = sistem kontrol otomatis. Manual = kontrol manual + timeout 60s ke Auto

**Q: Jika WiFi down, sistem tetap jalan?**
A: Ya, dengan default config (Threshold 50, Max 3)

**Q: Serial log format bisa di-customize?**
A: Ya, edit `logEvent()` function di baris 70-76

---

## 📞 Kontak & Support

**Project:** Smart Garden Watering System
**Platform:** ESP8266 + Blynk
**Created:** 2026
**License:** MIT

Untuk issue atau pertanyaan, check serial logs terlebih dahulu dengan monitor PlatformIO.

---

## 📐 Wiring Diagram

```
ESP8266 (NodeMCU)
├─ A0 ────────── Soil Moisture Sensor (Analog)
├─ D3 ────────── Relay Pompa (Digital, Active LOW)
├─ D1 (SDA) ──── LCD I2C (0x27)
├─ D2 (SCL) ──── LCD I2C (0x27)
├─ 3V3 ────────── WiFi Antenna
└─ GND

LCD I2C (0x27)
├─ VCC ────────── 5V
├─ GND ────────── GND
├─ SDA ────────── D1
└─ SCL ────────── D2

Relay Module
├─ VCC ────────── 5V
├─ GND ────────── GND
├─ IN  ────────── D3
└─ COM/NC/NO ──── Pompa 5V

Soil Moisture
├─ VCC ────────── 5V
├─ GND ────────── GND
└─ A0 ─────────── A0
```

---

**Last Updated:** April 2026  
**Status:** ✅ Production Ready
