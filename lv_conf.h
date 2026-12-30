/*
  lv_conf.h แบบปรับจูนขนาดเล็กสำหรับ LVGL 9.1+ บน ESP32 (รองรับ OTA 1.9MB)
  วางไว้ในโฟลเดอร์ Arduino/libraries (ข้างๆ โฟลเดอร์ lvgl ไม่ใช่ข้างใน)
*/

#if 1

#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_DEPTH 16

/* ใช้ malloc จาก heap แทน static 64 KB ใน DRAM เพื่อให้ลิงก์ร่วมกับ BLE + WiFi ผ่าน */
#define LV_USE_STDLIB_MALLOC LV_STDLIB_CLIB

#define LV_USE_LOG 0
#define LV_USE_ASSERT_NULL          0
#define LV_USE_ASSERT_MALLOC        0
#define LV_USE_ASSERT_STYLE         0
#define LV_USE_ASSERT_MEM_INTEGRITY 0
#define LV_USE_ASSERT_OBJ           0

/* ฟอนต์ที่ sketch ใช้ */
#define LV_FONT_MONTSERRAT_10 1
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 0
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_24 1
#define LV_FONT_DEFAULT &lv_font_montserrat_12

/* ปิดฟีเจอร์และ layout ที่ไม่ได้ใช้ (sketch วางตำแหน่งแบบ absolute) */
#define LV_USE_FLEX         0
#define LV_USE_GRID         0
#define LV_USE_OBSERVER     0
#define LV_USE_SNAPSHOT     0
#define LV_USE_MONKEY       0
#define LV_USE_BIDI         0
#define LV_USE_ARABIC_PERSIAN_CHARS 0
#define LV_USE_FLOAT        0
#define LV_USE_MATRIX       0
#define LV_USE_VECTOR_GRAPHIC 0
#define LV_USE_SYSMON       0
#define LV_USE_PROFILER     0
#define LV_USE_IME_PINYIN   0
#define LV_USE_FILE_EXPLORER 0

/* ปิด widget / theme ที่ไม่ได้ใช้ เพื่อประหยัด Flash (~300+ KB) และลงช่อง OTA 1.9MB ได้ */
#define LV_USE_ANIMIMG      0
#define LV_USE_ARC          0
#define LV_USE_ARCLABEL     0
#define LV_USE_BAR          0
#define LV_USE_BUTTON       0
#define LV_USE_BUTTONMATRIX 0
#define LV_USE_CALENDAR     0
#define LV_USE_CANVAS       0
#define LV_USE_CHART        0
#define LV_USE_CHECKBOX     0
#define LV_USE_DROPDOWN     0
#define LV_USE_IMAGEBUTTON  0
#define LV_USE_KEYBOARD     0
#define LV_USE_LED          0
#define LV_USE_LIST         0
#define LV_USE_LOTTIE       0
#define LV_USE_MENU         0
#define LV_USE_MSGBOX       0
#define LV_USE_ROLLER       0
#define LV_USE_SCALE        0
#define LV_USE_SLIDER       0
#define LV_USE_SPAN         0
#define LV_USE_SPINBOX      0
#define LV_USE_SPINNER      0
#define LV_USE_SWITCH       0
#define LV_USE_TABLE        0
#define LV_USE_TABVIEW      0
#define LV_USE_TEXTAREA     0
#define LV_USE_TILEVIEW     0
#define LV_USE_WIN          0

#define LV_USE_THEME_DEFAULT 0
#define LV_USE_THEME_SIMPLE  0
#define LV_USE_THEME_MONO    0

#endif /* LV_CONF_H */

#endif
