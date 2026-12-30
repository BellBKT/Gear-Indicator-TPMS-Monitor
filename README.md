# Gear Indicator + TPMS Monitor (`v2.0-ota`)

ระบบแสดงตำแหน่งเกียร์รถยนต์แบบ **Hall Sensor 3 ตัว (N, 1–5, R)** รวมกับระบบตรวจวัดแรงดันลมยาง **BLE TPMS 4 ล้อ** บน **ESP32** พร้อมจอสี **ILI9488 3.5" (480×320 · LVGL 9.1+)**, ไฟ **WS2812B 7 ดวงปรับแสงอัตโนมัติตาม LDR**, **Web App (PWA)** รองรับ **มือถือ / แท็บเล็ต / จอแอนดรอยด์ติดรถ** และ **Local Web OTA** อัปเดตเฟิร์มแวร์ผ่าน WiFi โดยไม่ต้องต่อเน็ต

---

## ✨ มีอะไรใหม่ใน v2.0-ota

- **Web App โฉมใหม่ (PWA):** รองรับ Add to Home Screen เปิดเต็มจอไม่มีแถบ URL, เมนู Bottom Bar บนมือถือ / Left Rail บนจอแอนดรอยด์ติดรถ (1024×600 Zero-Scroll), เส้น H-Pattern บางคมเรืองแสง, รวมปุ่มเก็บเกียร์ไว้ใต้แผนผัง H (ไม่ต้องเลื่อนจอบนมือถือ), โหมดหรี่แสงกลางคืน (Night Dimmer), เสียงเตือน Web Audio และปุ่มสำรอง/กู้คืนค่าเกียร์ JSON
- **WiFi เสถียรขึ้นมาก:** เปลี่ยน BLE เป็น **NimBLE-Arduino** (Passive Scan) ลดการแย่งคลื่น 2.4GHz, ปิด WiFi Modem Sleep, ลด TX Power เป็น `15 dBm` กันไฟกระชาก, เพิ่ม Captive Portal DNS + `http://geartpms.local`
- **Local Web OTA + GitHub Releases `.bin`:** ขนาดเฟิร์มแวร์ลดเหลือ ~1.68 MB (85% ของช่อง OTA 1.96 MB) พร้อม GitHub Actions สร้างไฟล์ `.bin` ลงหน้า Releases อัตโนมัติ
- **จอ LVGL ปรับปรุงใหม่:** ใช้พื้นหลังลายคาร์บอนแบบ Tile 512 ไบต์ (ลดจาก 307 KB), การ์ดยางย้อมสีพื้นหลังแดง/เหลืองเมื่อลมยางผิดปกติ, แสดงป้ายสถานะ WiFi บนจอหลัก และซ่อนค่า Hall อัตโนมัติเมื่อล็อกการเรียนรู้แล้ว
- **ความเสถียรระยะยาว:** ป้องกัน Race Condition ระหว่าง BLE กับ loop หลัก, เก็บ Heartbeat ใน RTC RAM ลดรอบเขียน Flash/NVS, คุมคาบอ่าน Hall คงที่ 100 Hz และปรับกฎทางผ่าน N ให้สับเกียร์เร็วไม่หน่วง

---

## 🖥️ ตัวอย่างการแสดงผล

### หน้าจอแสดงผลบน ESP32 (ILI9488 480×320 · LVGL 9)
![TFT Display Preview](docs/images/tft-display.svg)

### Web App Console (จอแอนดรอยด์ติดรถ · แท็บเล็ต · มือถือ)
![Web App UI Preview](docs/images/web-ui-preview.svg)

---

## 🔄 โครงสร้างการทำงานของระบบ

```mermaid
flowchart LR
  Hall["3x Hall Sensors<br/>(GPIO 34/35/32)"] --> ESP["ESP32<br/>Gear + TPMS + LVGL"]
  BLE["4x BLE TPMS Sensors"] -.->|"NimBLE Passive Scan"| ESP
  LDR["LDR Light Sensor<br/>(GPIO 26)"] --> ESP
  BTN["3x Buttons<br/>MENU / NEXT / OK"] --> ESP
  ESP --> TFT["ILI9488 3.5&quot; TFT<br/>480x320 LVGL 9"]
  ESP --> LED["WS2812B 7-LED<br/>(GPIO 13)"]
  ESP <-->|"WiFi AP 192.168.50.1<br/>PWA + Web OTA"| Client["Phone / Tablet /<br/>Android Head Unit"]
```

---

## 🔌 การต่อวงจร (Wiring Diagram)

![Wiring Diagram](docs/images/wiring-diagram.svg)

| อุปกรณ์ | ขาบนโมดูล | ขา ESP32 | หมายเหตุ |
| :--- | :--- | :--- | :--- |
| **ILI9488 3.5" SPI TFT** | MOSI / SCLK / CS / DC / RST | `23` / `18` / `5` / `2` / `4` | MISO ไม่ต้องต่อ (`-1`), SPI 27 MHz ตาม `User_Setup.h` |
| **Hall Sensor (3 ตัว)** | H0 (บน) / H1 (กลาง) / H2 (ล่าง) | `34` / `35` / `32` | ใช้ขา ADC1 (อ่านได้แม้เปิด WiFi) |
| **WS2812B (7 ดวง)** | DIN | `13` | แนะนำต่อตัวต้านทาน 330Ω อนุกรมที่ขา DIN |
| **LDR Light Sensor** | AO (หรือ DO) | `26` | ปรับความสว่างไฟ WS2812B อัตโนมัติ (ค้างค่าตอนเปิด WiFi) |
| **ปุ่มกด 3 ตัว** | MENU / NEXT / OK | `27` / `25` / `33` | ต่อระหว่างขา GPIO กับ GND (ใช้ Pull-up ในตัว) |
| **วัดไฟ 5V (ไม่บังคับ)** | Voltage Divider 10k+10k | `36` หรือ `39` | ตั้งค่า `VSENSE_PIN` ในโค้ด (`-1` = ปิด) |

ดูแผนผังการต่อสายแบบละเอียดเพิ่มเติมได้ที่ `Gear TPMS Wiring.html` และ `คู่มือการติดตั้งและการต่อระบบ Gear Indicator + TPMS Monitor.pdf`

---

## 🛠 การติดตั้งและอัปโหลด (Arduino IDE)

1. ติดตั้งบอร์ด **esp32 by Espressif Systems** (รองรับ Core 2.x และ 3.x)
2. ติดตั้งไลบรารีจาก Library Manager:
   - `lvgl` (เวอร์ชัน 9.1 ขึ้นไป)
   - `TFT_eSPI` (by Bodmer)
   - `Adafruit NeoPixel`
   - `NimBLE-Arduino` (เวอร์ชัน 2.x)
3. คัดลอกไฟล์ตั้งค่า:
   - วาง `lv_conf.h` ไว้ใน `Documents/Arduino/libraries/lv_conf.h` (ข้างๆ โฟลเดอร์ `lvgl`)
   - วาง `User_Setup.h` ทับใน `Documents/Arduino/libraries/TFT_eSPI/User_Setup.h`
4. ตั้งค่าใน Arduino IDE:
   - **Board:** `ESP32 Dev Module`
   - **Partition Scheme:** `Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)`
5. เปิด `gear_tpms_lvgl/gear_tpms_lvgl.ino` แล้วอัปโหลดผ่าน USB (ครั้งแรกเพื่อแบ่ง Partition OTA)

---

## 🌐 เว็บ UI ผ่าน WiFi & อัปเดตเฟิร์มแวร์ผ่าน OTA

| รายการ | ค่า |
| :--- | :--- |
| **ชื่อ WiFi** | `GearTPMS` |
| **รหัสผ่าน** | `12345678` *(เปลี่ยนได้ใน `WIFI_PASS`)* |
| **ที่อยู่ Web App** | `http://192.168.50.1` หรือ `http://geartpms.local` |

### อัปเดตเฟิร์มแวร์ในรถไม่ต้องต่อเน็ต (Local Web OTA)
1. ดาวน์โหลดไฟล์ `gear_tpms_lvgl-ota.bin` จากหน้า **[Releases](../../releases)** ลงมือถือ
2. เปิด WiFi บนบอร์ด (`MENU → WiFi`) แล้วเชื่อม WiFi **`GearTPMS`**
3. เปิดหน้าเว็บ → แท็บ **ระบบ** → เลือกไฟล์ `.bin` → กด **อัปเดตเฟิร์มแวร์** (ค่าเกียร์และ TPMS ที่ตั้งไว้ไม่หาย)

### สำรอง & กู้คืนค่าเกียร์ (Backup / Restore)
- ในแท็บ **ระบบ** กด **สำรอง JSON** (`geartpms-log.json`) เก็บไว้ได้ และกด **กู้คืนค่าเกียร์** เพื่อนำค่าทั้ง 7 เกียร์กลับเข้าบอร์ดใหม่ได้ในคลิกเดียว

---

## 📂 โครงสร้างไฟล์ในโปรเจกต์

| ไฟล์ / โฟลเดอร์ | คำอธิบาย |
| :--- | :--- |
| `gear_tpms_lvgl/gear_tpms_lvgl.ino` | เฟิร์มแวร์หลัก (Gear + NimBLE TPMS + LVGL + WiFi + OTA) |
| `gear_tpms_lvgl/web_ui.h` | Web App (PWA) ฝังในเฟิร์มแวร์ |
| `gear_tpms_lvgl/bg_img.c` | ลายคาร์บอนพื้นหลังแบบ Tile `16×16` (512 ไบต์) |
| `lv_conf.h` | ตั้งค่า LVGL 9 (ปิด widget ที่ไม่ใช้ให้ลงช่อง OTA 1.9MB) |
| `User_Setup.h` | ตั้งค่าขาจอ ILI9488 สำหรับ TFT_eSPI |
| `.github/workflows/build-release.yml` | GitHub Actions คอมไพล์ `.bin` ลง Releases อัตโนมัติ |
| `Gear TPMS Wiring.html` | แผนผังการต่อสายแบบโต้ตอบ |
| `คู่มือการใช้งาน ... .pdf` / `คู่มือการติดตั้ง ... .pdf` | คู่มือผู้ใช้และติดตั้ง |

---

## 📸 ภาพการทำงานจริง & วิดีโอสาธิต

<details>
<summary>คลิกเพื่อดูรูปภาพการติดตั้งและการแสดงผลจริง</summary>

![Preview 0](images/0.jpg)
![Preview 1](images/1.png)
![Preview 2](images/2.png)
![Preview 3](images/3.png)
![Preview 4](images/4.png)
![Preview 5](images/5.png)
![Preview 6](images/6.png)

</details>

| Video 1 | Video 2 | Video 3 | Video 4 |
| :---: | :---: | :---: | :---: |
| [![Watch Video 1](https://img.youtube.com/vi/pbdVgF2p8Eg/0.jpg)](https://youtube.com/shorts/pbdVgF2p8Eg) | [![Watch Video 2](https://img.youtube.com/vi/tdm1FWJE6bg/0.jpg)](https://youtube.com/shorts/tdm1FWJE6bg) | [![Watch Video 3](https://img.youtube.com/vi/YCmBvR1Jriw/0.jpg)](https://youtube.com/shorts/YCmBvR1Jriw) | [![Watch Video 4](https://img.youtube.com/vi/AtAV9vgeeW0/0.jpg)](https://youtube.com/shorts/AtAV9vgeeW0) |
