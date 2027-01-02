# Gear Indicator + TPMS Monitor (`v2.0.3-ota`)

### 🛡️ ปรับจูนความเสถียรระดับใช้งานจริงในรถ (`v2.0.3-ota`)
- **Zero Heap Fragmentation (`hState`):** เปลี่ยน `/api/state` มาใช้ `static char[2048]` แทน `String` dynamic allocation + ส่ง `Connection: close` คืน TCP socket ทันที เปิดหน้าปัด Live ทิ้งไว้ได้ทั้งวันไม่รั่วไม่ค้าง
- **กรองสัญญาณรบกวนในรถ (Trimmed Mean ADC):** `readAvg()` อ่าน 16 ตัวอย่าง ตัดค่าสูงสุด 2 + ต่ำสุด 2 ทิ้งแล้วเฉลี่ย 12 ค่ากลาง กัน spike จากระบบจุดระเบิด/ไดชาร์จ
- **แยก Core BLE ↔ LVGL:** ปักหมุด `scanTask` (NimBLE) ไว้ **Core 0** แยกจาก `loop()`/LVGL/WebServer บน **Core 1** และหยุด BLE ทันทีเมื่อเริ่มอัปเดต OTA
- **ปกป้อง NVS & WDT:** เปิด/ปิด `prefsTpms` เฉพาะตอนบันทึก และป้อน Watchdog ระหว่างส่งออกไฟล์ Log JSON/CSV

### 🔧 แก้ไขก่อนหน้าใน `v2.0.2-ota`
- **แก้บอร์ดค้าง/กดปุ่ม MENU ไม่ได้ตอนต่อ WiFi:** ถอด Wildcard `DNSServer` ที่ดักทุกโดเมนจากแอปพื้นหลังในมือถือมาถล่ม port 80 ของ ESP32 (ทำให้ `WebServer` บล็อก `loop()` จนปุ่มบนบอร์ดค้างและ WiFi หลุด)
- **แก้หน้า "เรียนรู้เกียร์" ค้างและลบหน้าอื่น:** แก้ `id="cnt"` ซ้ำกับแท็ก `<main>` ทำให้กดเข้าหน้าเรียนรู้เกียร์และสลับไปทุกเมนูได้ลื่น 100%
- **แก้ตัวเลขเกียร์บนจอแอนดรอยด์ติดรถให้ใหญ่เต็มตา:** ถอด `clamp()` ออกจาก `font:` shorthand (เบราว์เซอร์จอแอนดรอยด์รุ่นเก่าไม่รองรับ `clamp()`) ใช้ขนาด `150px` (มือถือ) / `210px–240px` (แท็บเล็ต & จอแอนดรอยด์)

### 🔧 แก้ไขก่อนหน้าใน `v2.0.1-ota`
- **แก้หน้าจอดำบนจอแอนดรอยด์ติดรถ & เวลากดเปลี่ยนแท็บบนมือถือ:** ถอด Optional Chaining (`?.`) ที่ทำให้ WebView รุ่นเก่าบนจอแอนดรอยด์หยุดทำงาน และเปลี่ยนโครงสร้าง CSS จาก `overflow: hidden` + `100dvh` เป็น `position: fixed` + normal scroll เพื่อให้ทุกแท็บแสดงผลครบ 100% ทุกเบราว์เซอร์
- **แก้การเพิ่มลงหน้าจอหลัก (Web App) & Captive Portal:** เพิ่ม `<meta name="mobile-web-app-capable" content="yes">`, เสิร์ฟไอคอน `/icon.svg` จริงใน `manifest.json` และตอบ `204` บน `/generate_204` เพื่อให้มือถือค้างอยู่บน WiFi `GearTPMS` และเปิดใน Chrome จริงได้ (กด `⋮ → เพิ่มลงหน้าจอหลัก` เพื่อเปิดเต็มจอเหมือนแอป)

---

อัปเกรดใหญ่รอบเดียวจบ: ยกเครื่อง **Web App (PWA)** รองรับมือถือ แท็บเล็ต และจอแอนดรอยด์ติดรถ, แก้ปัญหา WiFi หลุดด้วย **NimBLE-Arduino**, เพิ่ม **Local Web OTA** อัปเดตเฟิร์มแวร์ผ่าน WiFi ในรถได้เลยโดยไม่ต้องต่อเน็ต และปรับปรุงหน้าจอ LVGL 480×320 ให้คมชัดและเตือนลมยางชัดเจนยิ่งขึ้น

---

## 🖥️ ตัวอย่างหน้าจอ ESP32 (ILI9488 480×320 · LVGL 9)
![TFT Display Preview](https://raw.githubusercontent.com/BellBKT/Gear-Indicator-TPMS-Monitor/main/docs/images/tft-display.svg)

## 📱 ตัวอย่าง Web App โฉมใหม่ (จอแอนดรอยด์ · แท็บเล็ต · มือถือ)
![Web App UI Preview](https://raw.githubusercontent.com/BellBKT/Gear-Indicator-TPMS-Monitor/main/docs/images/web-ui-preview.svg)

## 🔌 แผนผังการต่อวงจร (Wiring Diagram)
![Wiring Diagram](https://raw.githubusercontent.com/BellBKT/Gear-Indicator-TPMS-Monitor/main/docs/images/wiring-diagram.svg)

---

## ✨ สิ่งที่ปรับปรุงในเวอร์ชันนี้

- **Web App (PWA) ใหม่ทั้งหมด:**
  - รองรับ **Add to Home Screen** เปิดเต็มจอเหมือนแอปจริง
  - ปรับเมนูอัตโนมัติ: **Bottom Tab Bar** บนมือถือ และ **Left Navigation Rail** บนจอแอนดรอยด์ติดรถ (1024×600 Zero-Scroll)
  - เส้น H-Pattern บางคมพร้อมเส้นเรืองแสงตามเกียร์ปัจจุบัน
  - **รวมปุ่มเก็บเกียร์ไว้ใต้แผนผัง H** บนมือถือจิ้มเกียร์แล้วกดเก็บได้ทันทีโดยไม่ต้องเลื่อนจอ
  - เพิ่ม **Night Dimmer** (หรี่แสง 100% / 60% / 30%), **เสียงเตือน Web Audio**, และ **สำรอง / กู้คืนค่าเกียร์ (JSON Import/Export)**
- **แก้ WiFi หลุด & ลดขนาดเฟิร์มแวร์:**
  - เปลี่ยน BLE เป็น **NimBLE-Arduino 2.x** (Passive Scan) ลดการแย่งคลื่น 2.4GHz และลดขนาด Flash ~500 KB (เหลือ ~1.67 MB ลงช่อง OTA 1.96 MB ได้สบายๆ)
  - ปิด WiFi Modem Sleep, ลด TX Power เป็น `15 dBm` กันไฟกระชาก, เพิ่ม Captive Portal DNS + `http://geartpms.local`
- **จอ LVGL & ความเสถียรระยะยาว:**
  - ใช้พื้นหลังลายคาร์บอนแบบ Tile 512 ไบต์ (ลดจาก 307 KB), การ์ดยางย้อมสีพื้นหลังแดง/เหลืองเมื่อลมยางผิดปกติ, แสดงป้ายสถานะ WiFi บนจอหลัก
  - ป้องกัน Race Condition (BLE ↔ loop), เก็บ Heartbeat ใน RTC RAM ลดการสึกหรอของ Flash/NVS, คาบอ่าน Hall คงที่ 100 Hz และปรับกฎทางผ่าน N ให้สับเกียร์เร็วไม่หน่วง

---

## 📦 เลือกดาวน์โหลดไฟล์ `.bin` ให้ตรงกับการใช้งาน

| ไฟล์ | ขนาด | ใช้สำหรับ |
| :--- | :---: | :--- |
| **`gear_tpms_lvgl-ota.bin`** | ~1.67 MB | **อัปเดตผ่าน WiFi (Local Web OTA)** — โหลดลงมือถือแล้วอัปผ่านหน้าเว็บ `http://192.168.50.1` แท็บ **ระบบ** *(ค่าเกียร์และ TPMS ไม่หาย)* |
| **`gear_tpms_lvgl-usb-merged.bin`** | 4.00 MB | **แฟลชครั้งแรกผ่าน USB** บนบอร์ดใหม่ที่ยังไม่เคยแบ่ง Partition OTA (แฟลชที่ offset `0x0`) |

> **หมายเหตุ:** หากอัปเกรดจากเวอร์ชันเก่า (`Huge APP`) เป็นครั้งแรก ต้องแฟลชผ่าน USB 1 รอบเพื่อแบ่ง Partition `Minimal SPIFFS (1.9MB APP with OTA)` (แนะนำกด Export JSON สำรองค่าเกียร์เก็บไว้ก่อน) หลังจากนั้นสามารถอัปเดตไฟล์ `gear_tpms_lvgl-ota.bin` ผ่าน WiFi ในรถได้ตลอดครับ
