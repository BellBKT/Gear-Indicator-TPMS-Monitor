/*
  Gear Indicator + TPMS Monitor (v2.0-ota)
  บอร์ด: ESP32 (รุ่นคลาสสิก)   จอ: ILI9488 3.5" 480x320 แนวนอน   กราฟิก: LVGL 9.1+

  ซ้ายจอ  = ตัวเลขเกียร์ใหญ่ (N, 1-5, R)
  ขวาจอ   = แผนผังเกียร์ H + แถบเกียร์ + สถานะ WiFi / ค่าฮอลล์
  ล่างจอ  = แถบ TPMS 4 ล้อ (FL / FR / RL / RR) พร้อมแถบสีเตือนเมื่อลมยางผิดปกติ
  ไฟ WS2812B 7 ดวงแสดงเกียร์ ปรับความสว่างอัตโนมัติตาม LDR

  ----- ไลบรารีที่ต้องติดตั้ง (Library Manager) -----
    lvgl (9.1+)   TFT_eSPI (by Bodmer)   Adafruit NeoPixel   NimBLE-Arduino (2.x)
  วางไฟล์ lv_conf.h ไว้ในโฟลเดอร์ Arduino/libraries (ข้างๆ โฟลเดอร์ lvgl)
  วางไฟล์ User_Setup.h ทับในโฟลเดอร์ Arduino/libraries/TFT_eSPI/

  ----- ตั้งค่า Arduino IDE -----
    Board: "ESP32 Dev Module"
    Partition Scheme: "Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)"
    (อัปโหลดผ่าน USB ครั้งแรกเพื่อแบ่ง Partition หลังจากนั้นอัปเดตผ่าน WiFi OTA ได้เลย)
*/

/* ================= OPTIONS ================= */
#define DEMO_DEFAULT     1
#define USE_TFT          1
#define USE_LED          1
#define DEBUG_MODE       1
#define USE_BACKGROUND   1
#define TFT_ROTATION     1          // 1 = แนวนอน (ถ้ากลับหัวเปลี่ยนเป็น 3)
#define WIFI_SSID        "GearTPMS"
#define WIFI_IP          "192.168.50.1"
#define WIFI_PASS        "12345678"
#define WIFI_IDLE_MS     (15UL * 60UL * 1000UL)
#define WIFI_MIN_HEAP    55000
#define BOOT_STEP_MS     240
#define FW_VERSION       "v2.0.6-ota"
#define WDT_TIMEOUT_MS   10000
#define VSENSE_PIN       -1         // ADC1: 36 หรือ 39 (-1 = ไม่ใช้)
#define VSENSE_RATIO     2.0f
#define LOG_BOOTS        12
#define LOG_EVENTS       96
#define LOG_SYSEVS       64
#define DIAG_SAVE_MS     (5UL * 60UL * 1000UL)   // บันทึกลง NVS ทุก 5 นาที (ลดการสึกหรอของ Flash)
#define MAX_RUNS         10
#define CAP_DEFAULT_S    10
#define RESET_SETTINGS   0

#include <WiFi.h>          // ต้องอยู่ก่อน TFT_eSPI
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#if USE_TFT
#include <lvgl.h>
#include <TFT_eSPI.h>
#endif
#include <Preferences.h>
#include <esp_system.h>
#include <esp_task_wdt.h>
#include <esp_idf_version.h>
#if USE_LED
#include <Adafruit_NeoPixel.h>
#endif
#include <NimBLEDevice.h>
#include "web_ui.h"

#define SCR_W 480
#define SCR_H 320

#if USE_TFT
TFT_eSPI tft = TFT_eSPI();
#endif
Preferences prefsGear;
Preferences prefsTpms;
Preferences prefsDiag;

/* ================= PINS ================= */
#define BTN_MENU  27
#define BTN_NEXT  25
#define BTN_OK    33
#define MENU_N     5

#define NH 3
#define HALL0_PIN 34    // ตัวบน
#define HALL1_PIN 35    // ตัวกลาง
#define HALL2_PIN 32    // ตัวล่าง
const uint8_t hallPin[NH] = {HALL0_PIN, HALL1_PIN, HALL2_PIN};

#define LED_PIN        13
#define LED_COUNT      7
#define LED_BRIGHT_MAX 255
#define LED_BRIGHT_MIN 25

#define LDR_PIN        26
#define LDR_ANALOG     1
#define LDR_INVERT     1
#define LDR_DARK_VAL   500
#define LDR_BRIGHT_VAL 3000

#if USE_LED
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
#endif

/* ================= GEAR CONFIG ================= */
#define ADC_ATTEN        ADC_11db
#define AVG_SAMPLES      16
#define HALL_INTERVAL_MS 10       // คาบอ่านฮอลล์คงที่ 100 Hz
#define FILTER_ALPHA     0.3f
#define LEARN_SAMPLES    40
#define GEAR_STABLE_MS   350
#define GEAR_WEAK_MS     700
#define PATH_N_DIST      115.0f   // ระยะถือว่าผ่านช่อง N (เช็คทั้งค่าดิบและค่ากรอง)
#define PATH_TIMEOUT_MS  2000     // ลดจาก 4000ms เพื่อไม่ให้ค้างนานตอนสับเกียร์เร็ว
#define GEAR_HYST        30.0f
#define UNKNOWN_DIST     250.0f
#define MIN_SEP          30.0f
#define DEBUG_INTERVAL   100
#define PANEL_INTERVAL   200

/* ================= TPMS CONFIG ================= */
const float PRESSURE_DIV = 1000.0f;
const char* SENSOR_MAC[4] = { "", "", "", "" };

const float DEF_LOW = 200.0f, DEF_WARN = 220.0f, DEF_HIGH = 320.0f;
float LOW_KPA  = DEF_LOW;
float WARN_KPA = DEF_WARN;
float HIGH_KPA = DEF_HIGH;
const float TEMP_HIGH_C = 70.0f;
const int BATT_LOW_PCT = 20;
const uint32_t STALE_MS = 5UL * 60UL * 1000UL;

/* ================= COLORS ================= */
#define COL_BG          0x080A0E
#define COL_PANEL       0x10141C
#define COL_GRAY        0x7B8392
#define COL_GREEN       0x22E564
#define COL_YELLOW      0xFFD43B
#define COL_RED         0xFF3B47
#define COL_WHITE       0xF2F4F8
#define COL_AMBER       0xFFB400
#define COL_G_ORANGE    0xFFB400
#define COL_G_CYAN      0x00E0FF
#define COL_G_YELLOW    0xFFD43B
#define COL_DESIGN_CYAN 0x00D9E0

/* ================= GLOBAL (GEAR) ================= */
int currentGear = 999;
int lastCand = 999;
unsigned long candSince = 0;
bool streamOn = false;
bool learnEnabled = true;

uint8_t ledBright = LED_BRIGHT_MAX;
float lightF = 0;

int16_t vecs[7][NH];
struct Run { int16_t mean[NH], lo[NH], hi[NH]; };
Run runs[7][MAX_RUNS];
struct LearnResult {
  int   spread[NH];
  int   nearIdx;
  float nearDist;
};

uint8_t runCnt[7] = {0, 0, 0, 0, 0, 0, 0};
uint8_t learnedMask = 0;
int   hraw[NH];
float hf[NH];

struct Match {
  bool  valid;
  int   gear;
  float d1;
  int   gear2;
  float d2;
};

/* ================= STRUCTS (DIAG) ================= */
struct Hb {
  uint16_t seq;
  uint32_t e0;
  uint32_t up;
  uint32_t heap, minHeap;
  uint16_t loopMax, stalls;
  uint16_t vMin, vMax, vLast;
  int8_t   gear;
  uint8_t  wifi;
};
struct BootRec { uint16_t seq; uint8_t reason; uint8_t pad; Hb prev; };
struct GearEv { uint16_t seq; uint16_t d1; uint32_t t; int8_t from, to; int16_t h[3]; };
struct GearStat { uint32_t n; float mean[3]; float m2[3]; int16_t mn[3], mx[3]; };
enum SysEvType {
  SE_WIFI_ON = 1,
  SE_WIFI_OFF = 2,
  SE_STA_CONN = 3,
  SE_STA_DISC = 4,
  SE_STALL = 5,
  SE_MARK_BTN = 6,
  SE_MARK_WEB = 7,
  SE_REV_BLOCK = 8
};
struct SysEv {
  uint16_t seq;
  uint16_t code;
  uint32_t t;
  uint8_t  type;
  int8_t   gear;
  int8_t   alt;
  uint8_t  wifi;
  int16_t  h[3];
};

/* RTC RAM สำหรับเก็บ Hb ล่าสุดข้ามการรีสตาร์ตจาก WDT/Panic โดยไม่เปลือง Flash */
#define RTC_HB_MAGIC 0x47545032UL
RTC_NOINIT_ATTR uint32_t rtcHbMagic;
RTC_NOINIT_ATTR Hb rtcHb;

/* ================= GLOBAL (TPMS + Thread-Safety) ================= */
portMUX_TYPE tpmsMux = portMUX_INITIALIZER_UNLOCKED;

struct Tire {
  float kpa = NAN;
  float tempC = NAN;
  int batt = -1;
  bool alarm = false;
  uint32_t last = 0;
  volatile bool dirty = true;
  char mac[18] = "";
};
Tire tires[4];
bool demoMode = DEMO_DEFAULT;
char oldMac[4][18];
bool useBar = false;

volatile int pairingSlot = -1;
volatile bool pairUiDirty = false;
volatile bool needSave = false;
volatile bool otaBusy = false;

const int PAIR_RSSI = -60;
const char* LABEL_LONG[4] = { "Front left", "Front right", "Rear left", "Rear right" };

enum { ST_NODATA, ST_OK, ST_WARN, ST_LOW, ST_HIGH, ST_HOT, ST_BATT, ST_ALARM };
const char* STATUS_TITLE[8] = { "No signal", "Normal", "Check", "Low press",
                                "High press", "High temp", "Low batt", "Alarm" };

int tireStatus(const Tire& t) {
  if (isnan(t.kpa) || millis() - t.last > STALE_MS) return ST_NODATA;
  if (t.alarm) return ST_ALARM;
  if (t.kpa > HIGH_KPA) return ST_HIGH;
  if (t.kpa < LOW_KPA) return ST_LOW;
  if (!isnan(t.tempC) && t.tempC > TEMP_HIGH_C) return ST_HOT;
  if (t.batt >= 0 && t.batt < BATT_LOW_PCT) return ST_BATT;
  if (t.kpa < WARN_KPA) return ST_WARN;
  return ST_OK;
}

uint32_t statusColor(int s) {
  switch (s) {
    case ST_OK: return COL_GREEN;
    case ST_WARN:
    case ST_BATT: return COL_YELLOW;
    case ST_LOW:
    case ST_HIGH:
    case ST_HOT:
    case ST_ALARM: return COL_RED;
    default: return COL_GRAY;
  }
}

uint32_t statusBgColor(int s) {
  switch (s) {
    case ST_LOW:
    case ST_HIGH:
    case ST_HOT:
    case ST_ALARM: return 0x3A080C;
    case ST_WARN:
    case ST_BATT:  return 0x2E2400;
    default:       return 0x000000;
  }
}

extern bool wifiOn;
bool wifiStart();
void wifiStop();
void markWrongGear(bool fromWeb, int8_t actualGear = 100);
uint32_t markToastUntil = 0;

/* ========================================================= */
/* ================= LVGL DISPLAY DRIVER + UI ============== */
/* ========================================================= */

#if USE_TFT

static uint8_t* drawBuf = nullptr;
static uint32_t drawBufBytes = 0;

static void flushCb(lv_display_t* disp, const lv_area_t* area, uint8_t* px) {
  uint32_t w = lv_area_get_width(area);
  uint32_t h = lv_area_get_height(area);
  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, w, h);
  tft.pushColors((uint16_t*)px, w * h, true);
  tft.endWrite();
  lv_display_flush_ready(disp);
}

static uint32_t tickCb() { return millis(); }

lv_obj_t* mkRect(lv_obj_t* parent, int x, int y, int w, int h, int radius, uint32_t color) {
  lv_obj_t* o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_radius(o, radius, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  return o;
}

lv_obj_t* mkLabel(lv_obj_t* parent, int x, int y, const char* text, const lv_font_t* font, uint32_t color) {
  lv_obj_t* l = lv_label_create(parent);
  lv_label_set_text(l, text);
  lv_obj_set_pos(l, x, y);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  return l;
}

static void textBack(lv_obj_t* l) {
  lv_obj_set_style_bg_color(l, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(l, LV_OPA_60, 0);
  lv_obj_set_style_pad_hor(l, 4, 0);
  lv_obj_set_style_pad_ver(l, 1, 0);
  lv_obj_set_style_radius(l, 3, 0);
}

struct PanelUI {
  lv_obj_t *box, *status, *press, *temp, *battBox, *battNub, *battFill;
};
PanelUI P[4];
lv_obj_t* unitLbl;
lv_obj_t* wifiLbl;
lv_obj_t *menuBox, *menuHi, *menuItem[MENU_N], *menuNote;

const int STRIP_Y = 256, STRIP_H = 58, STRIP_W = 110, STRIP_GAP = 8, STRIP_X0 = 8;
const int HG_X[3] = { 344, 396, 448 };
const int HG_Y[3] = { 34, 73, 112 };
const int NODE_C[7] = { 1, 0, 0, 1, 1, 2, 2 };
const int NODE_R[7] = { 1, 0, 2, 0, 2, 0, 2 };
const int LAD_X = 317, LAD_Y = 140, LAD_W = 19, LAD_H = 22, LAD_GAP = 4;

const int GCX = 150, GY0 = 22, G_HL = 84, G_T = 22, G_GAP = 4, G_VL = 72;
const int G_XL = GCX - G_HL / 2 - G_GAP - G_T;
const int G_XR = GCX + G_HL / 2 + G_GAP;
const int G_H  = 3 * G_T + 2 * G_VL + 4 * G_GAP;

lv_obj_t* seg[7];
lv_obj_t* unkBar;
lv_obj_t* nBarL; lv_obj_t* nBarR; lv_obj_t* nDiag;
lv_obj_t* rBar; lv_obj_t* rTop; lv_obj_t* rMid; lv_obj_t* rRight; lv_obj_t* rLeg;
lv_obj_t* hallLine;
lv_obj_t* hLit[8];
lv_obj_t* hNode[7]; lv_obj_t* ladBox[7]; lv_obj_t* ladTxt[7];
lv_obj_t* learnedLbl;

static const bool SEG_TABLE[6][7] = {
  {0, 0, 0, 0, 0, 0, 0},
  {0, 1, 1, 0, 0, 0, 0},
  {1, 1, 0, 1, 1, 0, 1},
  {1, 1, 1, 1, 0, 0, 1},
  {0, 1, 1, 0, 0, 1, 1},
  {1, 0, 1, 1, 0, 1, 1}
};

static lv_point_precise_t nDiagPts[2] = { {0, 0}, {104, 208} };
static lv_point_precise_t rLegPts[2]  = { {0, 0}, {80, 98} };
static lv_point_precise_t stripeA[2]  = { {89, 0}, {0, 244} };
static lv_point_precise_t stripeB[2]  = { {89, 0}, {0, 244} };

lv_obj_t* pairBox; lv_obj_t* pairTitle;

void buildTpms(lv_obj_t* scr) {
  static const char* const NAME[4] = { "FL", "FR", "RL", "RR" };
  for (int i = 0; i < 4; i++) {
    lv_obj_t* b = mkRect(scr, STRIP_X0 + i * (STRIP_W + STRIP_GAP), STRIP_Y, STRIP_W, STRIP_H, 9, 0x000000);
    lv_obj_set_style_bg_opa(b, LV_OPA_80, 0);
    lv_obj_set_style_border_width(b, 2, 0);
    lv_obj_set_style_border_color(b, lv_color_hex(COL_GRAY), 0);
    P[i].box = b;
    const int IW = STRIP_W - 4;

    lv_obj_t* nm = mkLabel(b, 6, 3, NAME[i], &lv_font_montserrat_12, COL_GRAY);
    lv_obj_set_style_text_letter_space(nm, 2, 0);

    P[i].status = mkLabel(b, 0, 4, "", &lv_font_montserrat_10, COL_GRAY);
    lv_obj_set_width(P[i].status, IW - 6);
    lv_label_set_long_mode(P[i].status, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_text_align(P[i].status, LV_TEXT_ALIGN_RIGHT, 0);

    P[i].press = mkLabel(b, 6, 18, "--", &lv_font_montserrat_24, COL_GRAY);

    P[i].temp = mkLabel(b, 0, 19, "--", &lv_font_montserrat_12, COL_WHITE);
    lv_obj_set_width(P[i].temp, IW - 6);
    lv_obj_set_style_text_align(P[i].temp, LV_TEXT_ALIGN_RIGHT, 0);

    const int bx = IW - 6 - 18;
    P[i].battBox = mkRect(b, bx, 37, 16, 9, 0, COL_PANEL);
    lv_obj_set_style_bg_opa(P[i].battBox, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(P[i].battBox, 1, 0);
    lv_obj_set_style_border_color(P[i].battBox, lv_color_hex(COL_GRAY), 0);
    P[i].battNub = mkRect(b, bx + 16, 40, 2, 3, 0, COL_GRAY);
    P[i].battFill = mkRect(b, bx + 2, 39, 12, 5, 0, COL_GRAY);
  }
}

static uint32_t gearCol(int idx)    { return idx == 0 ? COL_GREEN : (idx == 6 ? COL_G_CYAN : COL_G_ORANGE); }
static uint32_t gearColDim(int idx) { return idx == 0 ? 0x1C7A2E : (idx == 6 ? 0x12879E : 0x8A6A14); }

void buildGear(lv_obj_t* scr) {
  lv_obj_t* sa = lv_line_create(scr);
  lv_line_set_points(sa, stripeA, 2);
  lv_obj_set_pos(sa, 244, 0);
  lv_obj_set_style_line_width(sa, 10, 0);
  lv_obj_set_style_line_color(sa, lv_color_hex(0xFF4545), 0);
  lv_obj_set_style_line_opa(sa, LV_OPA_70, 0);
  lv_obj_t* sb = lv_line_create(scr);
  lv_line_set_points(sb, stripeB, 2);
  lv_obj_set_pos(sb, 262, 0);
  lv_obj_set_style_line_width(sb, 4, 0);
  lv_obj_set_style_line_color(sb, lv_color_hex(COL_G_ORANGE), 0);
  lv_obj_set_style_line_opa(sb, LV_OPA_70, 0);

  lv_obj_t* cap = mkLabel(scr, 8, 4, "GEAR  BY BELL", &lv_font_montserrat_12, 0xE6E8EC);
  lv_obj_set_style_text_letter_space(cap, 2, 0);
  textBack(cap);

  // แผนผัง H เส้นบาง
  mkRect(scr, HG_X[0] - 1, HG_Y[0], 3, HG_Y[2] - HG_Y[0], 1, 0x4A4F59);
  mkRect(scr, HG_X[1] - 1, HG_Y[0], 3, HG_Y[2] - HG_Y[0], 1, 0x4A4F59);
  mkRect(scr, HG_X[2] - 1, HG_Y[0], 3, HG_Y[2] - HG_Y[0], 1, 0x4A4F59);
  mkRect(scr, HG_X[0], HG_Y[1] - 1, HG_X[2] - HG_X[0], 3, 1, 0x4A4F59);

  for (int k = 0; k < 8; k++) {
    int x, y, w, h;
    if (k < 2) { x = HG_X[k]; y = HG_Y[1] - 2; w = HG_X[k + 1] - HG_X[k]; h = 5; }
    else {
      int col = (k - 2) / 2, up = ((k - 2) % 2) == 0;
      x = HG_X[col] - 2; w = 5;
      y = up ? HG_Y[0] : HG_Y[1];
      h = HG_Y[1] - HG_Y[0];
    }
    hLit[k] = mkRect(scr, x, y, w, h, 2, COL_G_ORANGE);
    lv_obj_add_flag(hLit[k], LV_OBJ_FLAG_HIDDEN);
  }
  for (int i = 0; i < 7; i++) {
    hNode[i] = mkRect(scr, HG_X[NODE_C[i]] - 8, HG_Y[NODE_R[i]] - 8, 16, 16, LV_RADIUS_CIRCLE, 0x0B0C0F);
    lv_obj_set_style_border_width(hNode[i], 2, 0);
    lv_obj_set_style_border_color(hNode[i], lv_color_hex(gearColDim(i)), 0);
  }

  static const char* const LAD[7] = { "N", "1", "2", "3", "4", "5", "R" };
  for (int i = 0; i < 7; i++) {
    ladBox[i] = mkRect(scr, LAD_X + i * (LAD_W + LAD_GAP), LAD_Y, LAD_W, LAD_H, 3, 0x15161A);
    ladTxt[i] = mkLabel(ladBox[i], 0, 2, LAD[i], &lv_font_montserrat_16, 0x9A9EA8);
    lv_obj_set_width(ladTxt[i], LAD_W);
    lv_obj_set_style_text_align(ladTxt[i], LV_TEXT_ALIGN_CENTER, 0);
  }

  learnedLbl = mkLabel(scr, 316, 170, "LEARNED 0/7", &lv_font_montserrat_12, COL_RED);
  textBack(learnedLbl);
  unitLbl = mkLabel(scr, 316, 190, "PSI", &lv_font_montserrat_12, 0xD0D4DA);
  textBack(unitLbl);
  wifiLbl = mkLabel(scr, 316, 210, "", &lv_font_montserrat_12, COL_DESIGN_CYAN);
  textBack(wifiLbl);
  lv_obj_add_flag(wifiLbl, LV_OBJ_FLAG_HIDDEN);

  hallLine = mkLabel(scr, 316, 230, "0 / 0 / 0", &lv_font_montserrat_12, 0xB8C0CC);
  textBack(hallLine);

  int xa = GCX - G_HL / 2;
  int yA = GY0;
  int yUpV = yA + G_T + G_GAP;
  int yG = yUpV + G_VL + G_GAP;
  int yLoV = yG + G_T + G_GAP;
  int yD = yLoV + G_VL + G_GAP;
  seg[0] = mkRect(scr, xa, yA, G_HL, G_T, 4, COL_G_ORANGE);
  seg[1] = mkRect(scr, G_XR, yUpV, G_T, G_VL, 4, COL_G_ORANGE);
  seg[2] = mkRect(scr, G_XR, yLoV, G_T, G_VL, 4, COL_G_ORANGE);
  seg[3] = mkRect(scr, xa, yD, G_HL, G_T, 4, COL_G_ORANGE);
  seg[4] = mkRect(scr, G_XL, yLoV, G_T, G_VL, 4, COL_G_ORANGE);
  seg[5] = mkRect(scr, G_XL, yUpV, G_T, G_VL, 4, COL_G_ORANGE);
  seg[6] = mkRect(scr, xa, yG, G_HL, G_T, 4, COL_G_ORANGE);

  unkBar = mkRect(scr, xa, yG, G_HL, G_T, 4, 0x3A404D);

  int gw = G_XR + G_T - G_XL;
  nBarL = mkRect(scr, G_XL, GY0, G_T, G_H, 3, COL_GREEN);
  nBarR = mkRect(scr, G_XL + gw - G_T, GY0, G_T, G_H, 3, COL_GREEN);
  nDiag = lv_line_create(scr);
  lv_line_set_points(nDiag, nDiagPts, 2);
  lv_obj_set_pos(nDiag, G_XL + G_T + 2, GY0 + 6);
  lv_obj_set_style_line_width(nDiag, 22, 0);
  lv_obj_set_style_line_rounded(nDiag, false, 0);
  lv_obj_set_style_line_color(nDiag, lv_color_hex(COL_GREEN), 0);

  int bowlMidY = GY0 + (G_H - G_T) / 2 - 10;
  rBar   = mkRect(scr, G_XL, GY0, G_T, G_H, 3, COL_G_CYAN);
  rTop   = mkRect(scr, G_XL, GY0, gw, G_T, 3, COL_G_CYAN);
  rMid   = mkRect(scr, G_XL, bowlMidY, gw, G_T, 3, COL_G_CYAN);
  rRight = mkRect(scr, G_XL + gw - G_T, GY0, G_T, bowlMidY + G_T - GY0, 3, COL_G_CYAN);
  rLeg   = lv_line_create(scr);
  lv_line_set_points(rLeg, rLegPts, 2);
  lv_obj_set_pos(rLeg, G_XL + G_T + 24, bowlMidY + G_T + 4);
  lv_obj_set_style_line_width(rLeg, 22, 0);
  lv_obj_set_style_line_rounded(rLeg, false, 0);
  lv_obj_set_style_line_color(rLeg, lv_color_hex(COL_G_CYAN), 0);
}

void buildMenu(lv_obj_t* scr) {
  menuBox = mkRect(scr, 100, 50, 280, 224, 10, COL_PANEL);
  lv_obj_set_style_bg_opa(menuBox, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(menuBox, 2, 0);
  lv_obj_set_style_border_color(menuBox, lv_color_hex(COL_DESIGN_CYAN), 0);
  mkLabel(menuBox, 12, 6, "MENU", &lv_font_montserrat_16, COL_DESIGN_CYAN);
  menuHi = mkRect(menuBox, 8, 32, 260, 28, 5, 0x2A3A3A);
  for (int i = 0; i < MENU_N; i++)
    menuItem[i] = mkLabel(menuBox, 18, 36 + i * 30, "", &lv_font_montserrat_16, COL_WHITE);
  menuNote = mkLabel(menuBox, 12, 190, "", &lv_font_montserrat_12, COL_GRAY);
  lv_obj_set_width(menuNote, 256);
  lv_obj_add_flag(menuBox, LV_OBJ_FLAG_HIDDEN);
}

void buildPairOverlay(lv_obj_t* scr) {
  pairBox = mkRect(scr, 110, 110, 260, 90, 10, COL_PANEL);
  lv_obj_set_style_border_width(pairBox, 2, 0);
  lv_obj_set_style_border_color(pairBox, lv_color_hex(COL_AMBER), 0);
  pairTitle = mkLabel(pairBox, 0, 10, "", &lv_font_montserrat_24, COL_AMBER);
  lv_obj_set_width(pairTitle, 256);
  lv_obj_set_style_text_align(pairTitle, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_t* h1 = mkLabel(pairBox, 0, 46, "hold sensor near screen", &lv_font_montserrat_12, COL_WHITE);
  lv_obj_set_width(h1, 256);
  lv_obj_set_style_text_align(h1, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_t* h2 = mkLabel(pairBox, 0, 62, "NEXT = skip    MENU = cancel", &lv_font_montserrat_12, COL_GRAY);
  lv_obj_set_width(h2, 256);
  lv_obj_set_style_text_align(h2, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_add_flag(pairBox, LV_OBJ_FLAG_HIDDEN);
}

void buildUI() {
  lv_obj_t* scr = lv_screen_active();
  lv_obj_set_style_bg_color(scr, lv_color_hex(COL_BG), 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
#if USE_BACKGROUND
  LV_IMAGE_DECLARE(bg_img);
  lv_obj_set_style_bg_image_src(scr, &bg_img, 0);
  lv_obj_set_style_bg_image_tiled(scr, true, 0);
#endif
  buildTpms(scr);
  buildGear(scr);
  buildMenu(scr);
  buildPairOverlay(scr);
}

void uiInit() {
  tft.init();
  tft.setRotation(TFT_ROTATION);
  tft.fillScreen(TFT_BLACK);

  lv_init();
  lv_tick_set_cb(tickCb);
  lv_display_t* disp = lv_display_create(SCR_W, SCR_H);
  lv_display_set_flush_cb(disp, flushCb);
  uint32_t rows = 30;
  while (rows >= 8 && !(drawBuf = (uint8_t*)malloc(SCR_W * rows * 2))) rows /= 2;
  if (!drawBuf) {
#if DEBUG_MODE == 1
    Serial.println("แรมไม่พอสำหรับบัฟเฟอร์จอ กำลังรีสตาร์ต...");
#endif
    delay(1000);
    ESP.restart();
  }
  drawBufBytes = SCR_W * rows * 2;
  lv_display_set_buffers(disp, drawBuf, nullptr, drawBufBytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
  buildUI();
}

void uiTick() { lv_timer_handler(); }

void uiUnitLabel() {
  char b[20];
  snprintf(b, sizeof(b), "%s%s", useBar ? "BAR" : "PSI", demoMode ? "  DEMO" : "");
  lv_label_set_text(unitLbl, b);
  lv_obj_set_style_text_color(unitLbl, lv_color_hex(demoMode ? COL_YELLOW : 0xD0D4DA), 0);
}

void uiWifiBadge() {
  if (markToastUntil && (int32_t)(millis() - markToastUntil) < 0) {
    lv_label_set_text(wifiLbl, "MARKED!");
    lv_obj_set_style_text_color(wifiLbl, lv_color_hex(COL_YELLOW), 0);
    lv_obj_remove_flag(wifiLbl, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  lv_obj_set_style_text_color(wifiLbl, lv_color_hex(COL_DESIGN_CYAN), 0);
  if (wifiOn) {
    char b[28];
    snprintf(b, sizeof(b), "WiFi %s", WIFI_IP);
    lv_label_set_text(wifiLbl, b);
    lv_obj_remove_flag(wifiLbl, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(wifiLbl, LV_OBJ_FLAG_HIDDEN);
  }
}

void uiMenuRender(int sel, const char* const* items, const char* note) {
  for (int i = 0; i < MENU_N; i++) {
    lv_label_set_text(menuItem[i], items[i]);
    lv_obj_set_style_text_color(menuItem[i], lv_color_hex(i == sel ? COL_WHITE : COL_GRAY), 0);
  }
  lv_obj_set_y(menuHi, 32 + sel * 30);
  lv_label_set_text(menuNote, note);
}

void uiMenuVisible(bool v) {
  if (v) lv_obj_remove_flag(menuBox, LV_OBJ_FLAG_HIDDEN);
  else   lv_obj_add_flag(menuBox, LV_OBJ_FLAG_HIDDEN);
}

void uiPairShow(int slot) {
  lv_label_set_text(pairTitle, LABEL_LONG[slot]);
  lv_obj_remove_flag(pairBox, LV_OBJ_FLAG_HIDDEN);
}

void uiPairHide() { lv_obj_add_flag(pairBox, LV_OBJ_FLAG_HIDDEN); }

void refreshPanel(int i) {
  Tire t;
  portENTER_CRITICAL(&tpmsMux);
  t = tires[i];
  tires[i].dirty = false;
  portEXIT_CRITICAL(&tpmsMux);

  int st = tireStatus(t);
  uint32_t c = statusColor(st);
  uint32_t vc = (st == ST_HOT || st == ST_BATT) ? COL_GREEN : c;

  lv_obj_set_style_border_color(P[i].box, lv_color_hex(c), 0);
  lv_obj_set_style_bg_color(P[i].box, lv_color_hex(statusBgColor(st)), 0);

  lv_label_set_text(P[i].status, st == ST_OK ? "" : STATUS_TITLE[st]);
  lv_obj_set_style_text_color(P[i].status, lv_color_hex(c), 0);

  char buf[16];
  if (isnan(t.kpa))  snprintf(buf, sizeof(buf), "--");
  else if (useBar)   snprintf(buf, sizeof(buf), "%.2f", t.kpa / 100.0f);
  else               snprintf(buf, sizeof(buf), "%.1f", t.kpa * 0.145038f);
  lv_label_set_text(P[i].press, buf);
  lv_obj_set_style_text_color(P[i].press, lv_color_hex(vc), 0);

  if (isnan(t.tempC)) snprintf(buf, sizeof(buf), "--");
  else                snprintf(buf, sizeof(buf), "%.0f\xC2\xB0" "C", t.tempC);
  lv_label_set_text(P[i].temp, buf);
  lv_obj_set_style_text_color(P[i].temp, lv_color_hex(st == ST_HOT ? COL_RED : COL_WHITE), 0);

  uint32_t bc = (t.batt >= 0 && t.batt < BATT_LOW_PCT) ? COL_YELLOW : COL_GRAY;
  lv_obj_set_style_border_color(P[i].battBox, lv_color_hex(bc), 0);
  lv_obj_set_style_bg_color(P[i].battNub, lv_color_hex(bc), 0);
  lv_obj_set_style_bg_color(P[i].battFill, lv_color_hex(bc), 0);
  if (t.batt > 0) {
    int w = constrain(t.batt, 0, 100) * 12 / 100;
    if (w < 1) w = 1;
    lv_obj_set_width(P[i].battFill, w);
    lv_obj_remove_flag(P[i].battFill, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(P[i].battFill, LV_OBJ_FLAG_HIDDEN);
  }
}

void hideGearParts() {
  for (int i = 0; i < 7; i++) lv_obj_add_flag(seg[i], LV_OBJ_FLAG_HIDDEN);
  lv_obj_t* all[] = { unkBar, nBarL, nBarR, nDiag, rBar, rTop, rMid, rRight, rLeg };
  for (lv_obj_t* o : all) lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static const uint8_t PATH_MASK[7] = {
  0,
  (1 << 0) | (1 << 2),
  (1 << 0) | (1 << 3),
  (1 << 4),
  (1 << 5),
  (1 << 1) | (1 << 6),
  (1 << 1) | (1 << 7)
};

static void markGear(int active) {
  for (int k = 0; k < 8; k++) {
    bool lit = active >= 0 && (PATH_MASK[active] & (1 << k));
    if (lit) {
      lv_obj_set_style_bg_color(hLit[k], lv_color_hex(gearCol(active)), 0);
      lv_obj_remove_flag(hLit[k], LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(hLit[k], LV_OBJ_FLAG_HIDDEN);
    }
  }
  for (int i = 0; i < 7; i++) {
    bool on = (i == active);
    bool lrn = (learnedMask >> i) & 1;
    int cx = HG_X[NODE_C[i]], cy = HG_Y[NODE_R[i]];
    int r = on ? 11 : 8;
    lv_obj_set_pos(hNode[i], cx - r, cy - r);
    lv_obj_set_size(hNode[i], r * 2, r * 2);
    lv_obj_set_style_bg_color(hNode[i], lv_color_hex(on ? gearCol(i) : 0x0B0C0F), 0);
    lv_obj_set_style_border_color(hNode[i], lv_color_hex(on ? gearCol(i) : (lrn ? gearColDim(i) : 0x6E1B22)), 0);
    lv_obj_set_style_bg_color(ladBox[i], lv_color_hex(on ? gearCol(i) : 0x15161A), 0);
    lv_obj_set_style_text_color(ladTxt[i], lv_color_hex(on ? 0x061008 : 0x9A9EA8), 0);
  }
}

void showGearUI(int g) {
  markGear(g == -1 ? 6 : (g >= 0 && g <= 5 ? g : -1));
  hideGearParts();
  if (g == -1) {
    lv_obj_t* r[] = { rBar, rTop, rMid, rRight, rLeg };
    for (lv_obj_t* o : r) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
  } else if (g == 0) {
    lv_obj_t* n[] = { nBarL, nBarR, nDiag };
    for (lv_obj_t* o : n) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
  } else if (g >= 1 && g <= 5) {
    for (int i = 0; i < 7; i++)
      if (SEG_TABLE[g][i]) lv_obj_remove_flag(seg[i], LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_remove_flag(unkBar, LV_OBJ_FLAG_HIDDEN);
  }
}

void updateLearnedLabel() {
  int n = __builtin_popcount(learnedMask);
  char b[32];
  snprintf(b, sizeof(b), "LEARNED %d/7%s", n, learnEnabled ? "" : " LOCK");
  lv_label_set_text(learnedLbl, b);
  lv_obj_set_style_text_color(learnedLbl, lv_color_hex(n == 7 ? COL_GREEN : (n == 0 ? COL_RED : COL_G_YELLOW)), 0);
  markGear(currentGear == -1 ? 6 : (currentGear >= 0 && currentGear <= 5 ? currentGear : -1));
}

void updateHallValues() {
  bool show = learnEnabled || wifiOn || (__builtin_popcount(learnedMask) < 7);
  if (!show) {
    lv_obj_add_flag(hallLine, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  lv_obj_remove_flag(hallLine, LV_OBJ_FLAG_HIDDEN);
  static unsigned long last = 0;
  if (millis() - last < PANEL_INTERVAL) return;
  last = millis();
  lv_label_set_text_fmt(hallLine, "H %d/%d/%d", hraw[0], hraw[1], hraw[2]);
}

#else
void uiInit() {}
void uiTick() {}
void uiUnitLabel() {}
void uiWifiBadge() {}
void uiMenuRender(int, const char* const*, const char*) {}
void uiMenuVisible(bool) {}
void uiPairShow(int) {}
void uiPairHide() {}
void refreshPanel(int) {}
void showGearUI(int) {}
void updateLearnedLabel() {}
void updateHallValues() {}
#endif

/* ========================================================= */
/* ================= GEAR HELPERS ========================== */
/* ========================================================= */

int gearIdx(int g) { return (g == -1) ? 6 : g; }
int idxToGear(int i) { return (i == 6) ? -1 : i; }

int gearColumn(int g) {
  if (g == 1 || g == 2) return 0;
  if (g == 3 || g == 4) return 1;
  return 2;
}

const char* gearName(int g) {
  static const char* const names[] = {"N", "1", "2", "3", "4", "5"};
  if (g == -1) return "R";
  if (g >= 0 && g <= 5) return names[g];
  return "?";
}

// Trimmed Mean: อ่าน 16 ตัวอย่าง เรียงแล้วตัดค่าสูงสุด 2 + ต่ำสุด 2 ทิ้ง เฉลี่ย 12 ค่ากลาง (กัน spike สัญญาณกวนในรถ)
int readAvg(int i) {
  int a[AVG_SAMPLES];
  for (int k = 0; k < AVG_SAMPLES; k++) a[k] = analogRead(hallPin[i]);
  for (int m = 1; m < AVG_SAMPLES; m++) {
    int v = a[m], j = m - 1;
    while (j >= 0 && a[j] > v) { a[j + 1] = a[j]; j--; }
    a[j + 1] = v;
  }
  long s = 0;
  for (int k = 2; k < AVG_SAMPLES - 2; k++) s += a[k];
  return (int)(s / (AVG_SAMPLES - 4));
}

void readHall() {
  for (int i = 0; i < NH; i++) {
    hraw[i] = readAvg(i);
    hf[i] = hf[i] * (1.0f - FILTER_ALPHA) + hraw[i] * FILTER_ALPHA;
  }
}

void loadLearned() {
  prefsGear.begin("gear", true);
  learnedMask = prefsGear.getUChar("mask", 0);
  size_t n = prefsGear.getBytes("vec", vecs, sizeof(vecs));
  learnEnabled = prefsGear.getBool("lrn", true);
  size_t nr = prefsGear.getBytes("runs", runs, sizeof(runs));
  size_t nc = prefsGear.getBytes("rc", runCnt, sizeof(runCnt));
  prefsGear.end();
  if (n != sizeof(vecs)) {
    learnedMask = 0;
    memset(vecs, 0, sizeof(vecs));
  }
  if (nr != sizeof(runs) || nc != sizeof(runCnt)) {
    memset(runs, 0, sizeof(runs));
    memset(runCnt, 0, sizeof(runCnt));
  }
  for (int i = 0; i < 7; i++) if (runCnt[i] > MAX_RUNS) runCnt[i] = 0;
}

void saveLearned() {
  prefsGear.begin("gear", false);
  prefsGear.putUChar("mask", learnedMask);
  prefsGear.putBytes("vec", vecs, sizeof(vecs));
  prefsGear.end();
}

void saveLearnFlag() {
  prefsGear.begin("gear", false);
  prefsGear.putBool("lrn", learnEnabled);
  prefsGear.end();
}

void saveRuns() {
  prefsGear.begin("gear", false);
  prefsGear.putBytes("runs", runs, sizeof(runs));
  prefsGear.putBytes("rc", runCnt, sizeof(runCnt));
  prefsGear.end();
}

void recomputeCenter(int idx) {
  int n = runCnt[idx];
  if (n == 0) {
    learnedMask &= ~(1 << idx);
    memset(vecs[idx], 0, sizeof(vecs[idx]));
    return;
  }
  for (int k = 0; k < NH; k++) {
    int a[MAX_RUNS];
    for (int r = 0; r < n; r++) a[r] = runs[idx][r].mean[k];
    for (int i = 1; i < n; i++) {
      int v = a[i], j = i - 1;
      while (j >= 0 && a[j] > v) { a[j + 1] = a[j]; j--; }
      a[j + 1] = v;
    }
    vecs[idx][k] = (n % 2) ? a[n / 2] : (int16_t)((a[n / 2 - 1] + a[n / 2]) / 2);
  }
  learnedMask |= (1 << idx);
}

void commitRuns(int idx) {
  recomputeCenter(idx);
  prefsGear.begin("gear", false);
  prefsGear.putUChar("mask", learnedMask);
  prefsGear.putBytes("vec", vecs, sizeof(vecs));
  prefsGear.putBytes("runs", runs, sizeof(runs));
  prefsGear.putBytes("rc", runCnt, sizeof(runCnt));
  prefsGear.end();
  updateLearnedLabel();
}

void addRun(int idx, const Run& r) {
  if (runCnt[idx] >= MAX_RUNS) {
    memmove(&runs[idx][0], &runs[idx][1], sizeof(Run) * (MAX_RUNS - 1));
    runCnt[idx] = MAX_RUNS - 1;
  }
  runs[idx][runCnt[idx]++] = r;
  commitRuns(idx);
}

void removeRun(int idx, int ri) {
  if (ri < 0 || ri >= runCnt[idx]) return;
  for (int r = ri; r < runCnt[idx] - 1; r++) runs[idx][r] = runs[idx][r + 1];
  runCnt[idx]--;
  commitRuns(idx);
}

void clearGear(int idx) {
  runCnt[idx] = 0;
  memset(runs[idx], 0, sizeof(runs[idx]));
  commitRuns(idx);
}

struct Cap {
  bool on;
  int idx;
  uint32_t t0, dur, n;
  double sum[NH];
  int mn[NH], mx[NH];
  uint16_t seq;
  bool lastOk;
  int lastIdx;
};
Cap cap = {};

bool capStart(int idx, uint32_t sec) {
  if (cap.on || !learnEnabled || idx < 0 || idx > 6) return false;
  if (sec < 3) sec = 3;
  if (sec > 30) sec = 30;
  cap.on = true;
  cap.idx = idx;
  cap.t0 = millis();
  cap.dur = sec * 1000UL;
  cap.n = 0;
  for (int k = 0; k < NH; k++) { cap.sum[k] = 0; cap.mn[k] = 99999; cap.mx[k] = -1; }
  return true;
}

void capCancel() { cap.on = false; }

void capSample() {
  if (!cap.on) return;
  for (int k = 0; k < NH; k++) {
    int v = hraw[k];
    cap.sum[k] += v;
    if (v < cap.mn[k]) cap.mn[k] = v;
    if (v > cap.mx[k]) cap.mx[k] = v;
  }
  cap.n++;
  if (millis() - cap.t0 >= cap.dur) {
    cap.on = false;
    cap.lastIdx = cap.idx;
    cap.lastOk = cap.n >= 20;
    if (cap.lastOk) {
      Run r;
      for (int k = 0; k < NH; k++) {
        r.mean[k] = (int16_t)(cap.sum[k] / cap.n + 0.5);
        r.lo[k] = (int16_t)cap.mn[k];
        r.hi[k] = (int16_t)cap.mx[k];
      }
      addRun(cap.idx, r);
    }
    cap.seq++;
  }
}

// Mean-Centered Euclidean Distance: ลบค่าเฉลี่ยของฮอลล์ 3 ตัวออกก่อนเทียบ
// ช่วยหักล้างการเลื่อนของแรงดันไฟ 3.3V/5V (ตอนเปิด/ปิด WiFi, รอบเครื่อง, แบตรถ) ได้ 100% โดยไม่ต้องเรียนรู้ใหม่
Match matchGear() {
  Match m;
  m.valid = false; m.gear = 0; m.d1 = 1e9f; m.gear2 = 0; m.d2 = 1e9f;
  float hm = (hf[0] + hf[1] + hf[2]) / 3.0f;
  for (int idx = 0; idx < 7; idx++) {
    if (!(learnedMask & (1 << idx))) continue;
    float vm = (vecs[idx][0] + vecs[idx][1] + vecs[idx][2]) / 3.0f;
    float d = 0;
    for (int i = 0; i < NH; i++) {
      float diff = (hf[i] - hm) - (vecs[idx][i] - vm);
      d += diff * diff;
    }
    d = sqrtf(d);
    if (d < m.d1) {
      m.d2 = m.d1; m.gear2 = m.gear;
      m.d1 = d; m.gear = idxToGear(idx);
      m.valid = true;
    } else if (d < m.d2) {
      m.d2 = d; m.gear2 = idxToGear(idx);
    }
  }
  return m;
}

float rawDistToN() {
  if (!(learnedMask & 1)) return 1e9f;
  float hm = (hraw[0] + hraw[1] + hraw[2]) / 3.0f;
  float vm = (vecs[0][0] + vecs[0][1] + vecs[0][2]) / 3.0f;
  float d = 0;
  for (int i = 0; i < NH; i++) {
    float diff = (hraw[i] - hm) - (vecs[0][i] - vm);
    d += diff * diff;
  }
  return sqrtf(d);
}

/* ========================================================= */
/* ================= LIGHT SENSOR + WS2812B ================ */
/* ========================================================= */

int readLight() {
#if LDR_ANALOG
  int v = analogRead(LDR_PIN);
#if LDR_INVERT
  v = 4095 - v;
#endif
  return v;
#else
  bool bright = digitalRead(LDR_PIN) ? true : false;
#if LDR_INVERT
  bright = !bright;
#endif
  return bright ? 4095 : 0;
#endif
}

uint8_t brightFromLight(float l) {
  float t = (l - LDR_DARK_VAL) / (float)(LDR_BRIGHT_VAL - LDR_DARK_VAL);
  if (t < 0) t = 0;
  if (t > 1) t = 1;
  return (uint8_t)(LED_BRIGHT_MIN + t * (LED_BRIGHT_MAX - LED_BRIGHT_MIN));
}

#if USE_LED
const bool LED_SEGMENT[6][7] = {
  {0, 0, 0, 0, 0, 0, 0},
  {0, 1, 1, 0, 0, 0, 0},
  {1, 1, 0, 1, 1, 0, 1},
  {1, 1, 1, 1, 0, 0, 1},
  {0, 1, 1, 0, 0, 1, 1},
  {1, 0, 1, 1, 0, 1, 1}
};

void renderLED(int g) {
  strip.setBrightness(ledBright);
  for (int i = 0; i < LED_COUNT; i++) strip.setPixelColor(i, 0);
  if (g == -1) {
    static const int s[] = {0, 1, 2, 4, 5, 6};
    for (int i : s) strip.setPixelColor(i, strip.Color(0, 150, 255));
  } else if (g == 0) {
    static const int s[] = {0, 1, 2, 4, 5};
    for (int i : s) strip.setPixelColor(i, strip.Color(0, 255, 0));
  } else if (g >= 1 && g <= 5) {
    uint32_t c = (g <= 3) ? strip.Color(255, 0, 0) : strip.Color(180, 0, 255);
    for (int i = 0; i < 7; i++)
      if (LED_SEGMENT[g][i]) strip.setPixelColor(i, c);
  }
  strip.show();
}
#endif

void updateBrightness() {
  if (wifiOn) return;
  static unsigned long last = 0;
  if (millis() - last < 50) return;
  last = millis();
  lightF = lightF * 0.9f + readLight() * 0.1f;
  int b = brightFromLight(lightF);
  int diff = abs(b - (int)ledBright);
  if (diff >= 4 || ((b == LED_BRIGHT_MIN || b == LED_BRIGHT_MAX) && b != (int)ledBright)) {
    ledBright = (uint8_t)b;
#if USE_LED
    renderLED(currentGear);
#endif
  }
}

void showGear(int g) {
  showGearUI(g);
#if USE_LED
  renderLED(g);
#endif
}

void bootSweep() {
  static const int ORDER[7] = { 0, 1, 2, 3, 4, 5, -1 };
  for (int i = 0; i < 7; i++) {
    showGear(ORDER[i]);
    for (int t = 0; t < BOOT_STEP_MS; t += 10) { uiTick(); delay(10); }
  }
  showGearUI(999);
#if USE_LED
  renderLED(999);
#endif
}

/* ========================================================= */
/* ================= TPMS: SETTINGS + PAIRING ============== */
/* ========================================================= */

void loadSettings() {
#if RESET_SETTINGS
  prefsTpms.begin("tpms", false);
  prefsTpms.clear();
  prefsTpms.end();
#endif
  prefsTpms.begin("tpms", true);
  LOW_KPA = prefsTpms.getFloat("lo", DEF_LOW);
  WARN_KPA = prefsTpms.getFloat("wa", DEF_WARN);
  HIGH_KPA = prefsTpms.getFloat("hi", DEF_HIGH);
  useBar = prefsTpms.getBool("bar", false);
  demoMode = prefsTpms.getBool("demo", DEMO_DEFAULT);
  for (int i = 0; i < 4; i++) {
    char k[4];
    snprintf(k, sizeof(k), "m%d", i);
    String s = prefsTpms.getString(k, "");
    strncpy(tires[i].mac, s.c_str(), sizeof(tires[i].mac) - 1);
    tires[i].mac[sizeof(tires[i].mac) - 1] = 0;
  }
  prefsTpms.end();
}

void saveThresholds() {
  prefsTpms.begin("tpms", false);
  prefsTpms.putFloat("lo", LOW_KPA);
  prefsTpms.putFloat("wa", WARN_KPA);
  prefsTpms.putFloat("hi", HIGH_KPA);
  prefsTpms.end();
}

void savePairs() {
  char macs[4][18];
  portENTER_CRITICAL(&tpmsMux);
  for (int i = 0; i < 4; i++) memcpy(macs[i], tires[i].mac, 18);
  portEXIT_CRITICAL(&tpmsMux);
  prefsTpms.begin("tpms", false);
  for (int i = 0; i < 4; i++) {
    char k[4];
    snprintf(k, sizeof(k), "m%d", i);
    prefsTpms.putString(k, macs[i]);
  }
  prefsTpms.end();
}

/* ================= ปุ่ม MENU / NEXT / OK ================= */
enum { B_MENU, B_NEXT, B_OK, NBTN };
const uint8_t btnPin[NBTN] = { BTN_MENU, BTN_NEXT, BTN_OK };
bool btnRaw[NBTN] = { false, false, false };
bool btnStable[NBTN] = { false, false, false };
uint32_t btnT[NBTN] = { 0, 0, 0 };

bool menuOpen = false;
int  menuSel = 0;
char menuMsg[48] = "";

void menuClose() { menuOpen = false; uiMenuVisible(false); }

bool startPairing() {
  if (demoMode) return false;
  if (menuOpen) menuClose();
  portENTER_CRITICAL(&tpmsMux);
  for (int i = 0; i < 4; i++) {
    memcpy(oldMac[i], tires[i].mac, 18);
    tires[i].mac[0] = 0;
    tires[i].kpa = NAN; tires[i].tempC = NAN;
    tires[i].batt = -1; tires[i].alarm = false;
    tires[i].last = 0; tires[i].dirty = true;
  }
  pairingSlot = 0;
  pairUiDirty = true;
  portEXIT_CRITICAL(&tpmsMux);
  return true;
}

void cancelPairing() {
  portENTER_CRITICAL(&tpmsMux);
  pairingSlot = -1;
  pairUiDirty = false;
  needSave = false;
  for (int i = 0; i < 4; i++) {
    memcpy(tires[i].mac, oldMac[i], 18);
    tires[i].dirty = true;
  }
  portEXIT_CRITICAL(&tpmsMux);
  savePairs();
  uiPairHide();
}

void setUnit(bool bar) {
  useBar = bar;
  prefsTpms.begin("tpms", false);
  prefsTpms.putBool("bar", useBar);
  prefsTpms.end();
  uiUnitLabel();
  portENTER_CRITICAL(&tpmsMux);
  for (int i = 0; i < 4; i++) tires[i].dirty = true;
  portEXIT_CRITICAL(&tpmsMux);
}

void menuRefresh() {
  static char l1[24], l2[24], l3[24];
  snprintf(l1, sizeof(l1), "Unit: %s", useBar ? "BAR" : "PSI");
  snprintf(l2, sizeof(l2), "Mode: %s", demoMode ? "DEMO" : "REAL");
  snprintf(l3, sizeof(l3), "WiFi: %s", wifiOn ? "ON" : "OFF");
  const char* items[MENU_N] = { "Pair TPMS sensors", l1, l2, l3, "Close" };
  uiMenuRender(menuSel, items, menuMsg);
}

void menuOpenNow() {
  menuOpen = true;
  menuSel = 0;
  snprintf(menuMsg, sizeof(menuMsg), "NEXT=move  OK=select  MENU=close");
  menuRefresh();
  uiMenuVisible(true);
}

void setModeAndRestart(bool demo) {
  prefsTpms.begin("tpms", false);
  prefsTpms.putBool("demo", demo);
  prefsTpms.end();
#if DEBUG_MODE == 1
  Serial.println(demo ? ">> โหมด DEMO กำลังรีสตาร์ท..." : ">> โหมด REAL กำลังรีสตาร์ท...");
#endif
  snprintf(menuMsg, sizeof(menuMsg), "Restarting...");
  if (menuOpen) menuRefresh();
  uiTick();
  delay(350);
  ESP.restart();
}

void menuActivate() {
  switch (menuSel) {
    case 0:
      if (demoMode) { snprintf(menuMsg, sizeof(menuMsg), "DEMO mode: set Mode to REAL first"); menuRefresh(); }
      else startPairing();
      break;
    case 1:
      setUnit(!useBar); menuMsg[0] = 0; menuRefresh();
      break;
    case 2:
      setModeAndRestart(!demoMode);
      break;
    case 3:
      if (wifiOn) { wifiStop(); menuMsg[0] = 0; }
      else if (!wifiStart()) snprintf(menuMsg, sizeof(menuMsg), "WiFi: not enough memory");
      else snprintf(menuMsg, sizeof(menuMsg), "%s / %s  %s", WIFI_SSID, WIFI_PASS, WIFI_IP);
      menuRefresh();
      break;
    default:
      menuClose();
      break;
  }
}

int pollButtons() {
  int ev = -1;
  uint32_t now = millis();
  for (int i = 0; i < NBTN; i++) {
    bool raw = (digitalRead(btnPin[i]) == LOW);
    if (raw != btnRaw[i]) { btnRaw[i] = raw; btnT[i] = now; }
    if (now - btnT[i] >= 30 && raw != btnStable[i]) {
      if (raw && ev >= 0) continue;
      btnStable[i] = raw;
      if (raw) ev = i;
    }
  }
  return ev;
}

void onButton(int b) {
  if (pairingSlot >= 0) {
    if (b == B_NEXT) {
      portENTER_CRITICAL(&tpmsMux);
      pairingSlot = pairingSlot + 1;
      pairUiDirty = true;
      portEXIT_CRITICAL(&tpmsMux);
    } else if (b == B_MENU) cancelPairing();
    return;
  }
  if (menuOpen) {
    if (b == B_MENU) menuClose();
    else if (b == B_NEXT) { menuSel = (menuSel + 1) % MENU_N; menuMsg[0] = 0; menuRefresh(); }
    else menuActivate();
    return;
  }
  if (b == B_MENU) menuOpenNow();
  else if (b == B_NEXT) setUnit(!useBar);
  else if (b == B_OK) markWrongGear(false, 100);
}

/* ========================================================= */
/* ================= SERIAL COMMANDS ======================= */
/* ========================================================= */

float kpaToUnit(float kpa) { return useBar ? kpa / 100.0f : kpa * 0.145038f; }
float unitToKpa(float v)   { return useBar ? v * 100.0f : v / 0.145038f; }

LearnResult learnGearCore(int g) {
  int idx = gearIdx(g);
  long sum[NH] = {0, 0, 0};
  int mn[NH] = {99999, 99999, 99999}, mx[NH] = {-1, -1, -1};
  for (int s = 0; s < LEARN_SAMPLES; s++) {
    for (int i = 0; i < NH; i++) {
      int v = readAvg(i);
      sum[i] += v;
      if (v < mn[i]) mn[i] = v;
      if (v > mx[i]) mx[i] = v;
    }
    uiTick();
    delay(5);
  }
  LearnResult r;
  Run run;
  for (int i = 0; i < NH; i++) {
    run.mean[i] = (int16_t)(sum[i] / LEARN_SAMPLES);
    run.lo[i] = (int16_t)mn[i];
    run.hi[i] = (int16_t)mx[i];
    r.spread[i] = mx[i] - mn[i];
  }
  runCnt[idx] = 0;
  addRun(idx, run);
  for (int i = 0; i < NH; i++) hf[i] = vecs[idx][i];

  r.nearIdx = -1; r.nearDist = 1e9f;
  for (int o = 0; o < 7; o++) {
    if (o == idx || !(learnedMask & (1 << o))) continue;
    float d = 0;
    for (int i = 0; i < NH; i++) { float diff = (float)vecs[idx][i] - vecs[o][i]; d += diff * diff; }
    d = sqrtf(d);
    if (d < r.nearDist) { r.nearDist = d; r.nearIdx = o; }
  }
  return r;
}

void clearLearnedCore() {
  learnedMask = 0;
  memset(vecs, 0, sizeof(vecs));
  memset(runs, 0, sizeof(runs));
  memset(runCnt, 0, sizeof(runCnt));
  saveLearned();
  saveRuns();
  updateLearnedLabel();
}

#if DEBUG_MODE == 1
void printSettings() {
  const char* u = useBar ? "bar" : "psi";
  Serial.printf("lo=%.2f warn=%.2f hi=%.2f %s | mode=%s\n",
                kpaToUnit(LOW_KPA), kpaToUnit(WARN_KPA), kpaToUnit(HIGH_KPA), u, demoMode ? "DEMO" : "REAL");
}
void printHelp() {
  Serial.println(">> เกียร์: n 1 2 3 4 5 r | p=ค่าสด | l=ตาราง | b=LDR | s=stream | x=ลบ | learn on/off");
  Serial.println(">> TPMS/ระบบ: show | lo/warn/hi <val> | pair | unit psi/bar | mode demo/real | wifi on/off");
}
void printTable() {
  Serial.println("เกียร์   H0(บน)  H1(กลาง)  H2(ล่าง)");
  for (int idx = 0; idx < 7; idx++) {
    const char* nm = gearName(idxToGear(idx));
    if (learnedMask & (1 << idx)) Serial.printf("  %s      %4d     %4d      %4d\n", nm, vecs[idx][0], vecs[idx][1], vecs[idx][2]);
    else Serial.printf("  %s      (ยังไม่เรียนรู้)\n", nm);
  }
}
void printNow() {
  Serial.printf("NOW H0=%4d H1=%4d H2=%4d", hraw[0], hraw[1], hraw[2]);
  Match m = matchGear();
  if (!m.valid) { Serial.println(" | ยังไม่มีเกียร์"); return; }
  Serial.printf(" | ใกล้สุด=%s (%.0f) | แสดง=%s\n", gearName(m.gear), m.d1, gearName(currentGear));
}
void printLight() {
  Serial.printf("LIGHT raw=%d filtered=%.0f -> bright=%d/255\n", readLight(), lightF, ledBright);
}
void learnGear(int g) {
  LearnResult r = learnGearCore(g);
  int idx = gearIdx(g);
  Serial.printf(">> เรียนรู้ %s: H0=%d H1=%d H2=%d | แกว่ง %d/%d/%d\n",
                gearName(g), vecs[idx][0], vecs[idx][1], vecs[idx][2], r.spread[0], r.spread[1], r.spread[2]);
  if (r.nearIdx >= 0 && r.nearDist < MIN_SEP)
    Serial.printf("   คำเตือน: ใกล้เกียร์ %s แค่ %.0f\n", gearName(idxToGear(r.nearIdx)), r.nearDist);
}
void runTpmsCommand(char* cmd) {
  char name[12] = "", arg[12] = "";
  int n = sscanf(cmd, "%11s %11s", name, arg);
  if (n < 1) return;
  float v = (n == 2) ? (float)atof(arg) : 0.0f;
  if (!strcmp(name, "show")) printSettings();
  else if (!strcmp(name, "reset")) { prefsTpms.begin("tpms", false); prefsTpms.clear(); prefsTpms.end(); delay(200); ESP.restart(); }
  else if (!strcmp(name, "pair")) { Serial.println(startPairing() ? ">> เริ่มจับคู่" : ">> โหมด DEMO จับคู่ไม่ได้"); }
  else if (!strcmp(name, "wifi")) {
    if (n == 2 && !strcasecmp(arg, "on")) { if (!wifiStart()) Serial.println(">> เปิด WiFi ไม่ได้"); }
    else if (n == 2 && !strcasecmp(arg, "off")) wifiStop();
    else Serial.printf(">> WiFi=%s heap=%u\n", wifiOn ? "ON" : "OFF", (unsigned)ESP.getFreeHeap());
  } else if (!strcmp(name, "learn")) {
    if (n == 2 && !strcasecmp(arg, "on")) { learnEnabled = true; saveLearnFlag(); updateLearnedLabel(); }
    else if (n == 2 && !strcasecmp(arg, "off")) { learnEnabled = false; saveLearnFlag(); updateLearnedLabel(); }
    Serial.printf(">> learn=%s\n", learnEnabled ? "ON" : "LOCK");
  } else if (!strcmp(name, "unit")) {
    if (n == 2 && !strcasecmp(arg, "psi")) setUnit(false);
    else if (n == 2 && !strcasecmp(arg, "bar")) setUnit(true);
    else setUnit(!useBar);
  } else if (!strcmp(name, "mode")) {
    if (n == 2 && !strcasecmp(arg, "demo")) setModeAndRestart(true);
    else if (n == 2 && !strcasecmp(arg, "real")) setModeAndRestart(false);
  } else if (n == 2 && (!strcmp(name, "lo") || !strcmp(name, "warn") || !strcmp(name, "hi"))) {
    float kpa = unitToKpa(v);
    float lo = LOW_KPA, wa = WARN_KPA, hi = HIGH_KPA;
    if (!strcmp(name, "lo")) lo = kpa; else if (!strcmp(name, "warn")) wa = kpa; else hi = kpa;
    if (lo > 0 && lo < wa && wa < hi && hi < 1000) {
      LOW_KPA = lo; WARN_KPA = wa; HIGH_KPA = hi; saveThresholds();
      portENTER_CRITICAL(&tpmsMux); for (int i = 0; i < 4; i++) tires[i].dirty = true; portEXIT_CRITICAL(&tpmsMux);
      printSettings();
    } else Serial.println("ต้องเรียง lo < warn < hi");
  } else printHelp();
}
void processCommand(char* s) {
  while (*s == ' ') s++;
  int len = strlen(s);
  while (len > 0 && s[len - 1] == ' ') s[--len] = 0;
  if (!len) return;
  char word[12] = "";
  sscanf(s, "%11s", word);
  if (!strcmp(word, "show") || !strcmp(word, "lo") || !strcmp(word, "warn") || !strcmp(word, "hi") ||
      !strcmp(word, "reset") || !strcmp(word, "pair") || !strcmp(word, "unit") || !strcmp(word, "mode") ||
      !strcmp(word, "learn") || !strcmp(word, "wifi")) { runTpmsCommand(s); return; }
  if (len > 1) { printHelp(); return; }
  char c = tolower(s[0]);
  if (!learnEnabled && (c == 'n' || c == '0' || (c >= '1' && c <= '5') || c == 'r' || c == 'x')) {
    Serial.println(">> ถูกล็อกอยู่ พิมพ์ learn on ก่อน"); return;
  }
  if (c == 'n' || c == '0') learnGear(0);
  else if (c >= '1' && c <= '5') learnGear(c - '0');
  else if (c == 'r') learnGear(-1);
  else if (c == 'p') printNow();
  else if (c == 'l') printTable();
  else if (c == 'b') printLight();
  else if (c == 's') { streamOn = !streamOn; Serial.println(streamOn ? ">> STREAM ON" : ">> STREAM OFF"); }
  else if (c == 'x') { clearLearnedCore(); Serial.println(">> ลบค่าทั้งหมดแล้ว"); }
  else printHelp();
}
void handleSerial() {
  static char buf[32]; static uint8_t n = 0; static unsigned long lastChar = 0;
  while (Serial.available()) {
    char ch = Serial.read(); lastChar = millis();
    if (ch == '\n' || ch == '\r') { if (n) { buf[n] = 0; processCommand(buf); n = 0; } }
    else if (n < sizeof(buf) - 1) buf[n++] = ch;
  }
  if (n && millis() - lastChar > 300) { buf[n] = 0; processCommand(buf); n = 0; }
}
#endif

/* ========================================================= */
/* ================= WiFi + DNS + mDNS + OTA =============== */
/* ========================================================= */

WebServer server(80);
bool wifiOn = false;
bool wifiStopReq = false;
uint32_t wifiLastAct = 0;
volatile uint16_t wifiDrops = 0;
bool wifiEvReg = false;
void wifiTouch() { wifiLastAct = millis(); }

/* ================= DIAG (RTC RAM + Low-Wear NVS) ================= */
static void sendJson(const String& j);
static void jNum(String& j, float v, int dec);

BootRec boots[LOG_BOOTS];
uint8_t nBoots = 0;
GearEv evs[LOG_EVENTS];
uint8_t evHead = 0, evCnt = 0;
SysEv sysEvs[LOG_SYSEVS];
uint8_t seHead = 0, seCnt = 0;
portMUX_TYPE diagMux = portMUX_INITIALIZER_UNLOCKED;
GearStat gst[2][7];
Hb hb;
uint8_t bootReason = 0;
uint32_t epochOff = 0;
bool dirtyBoots = false, dirtyEv = false, dirtyGs = false;
volatile bool dirtySe = false;
uint32_t diagLastSave = 0, diagLastLoop = 0, diagLastSample = 0;

static const char* rstName(uint8_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "POWERON";
    case ESP_RST_EXT:       return "EXT";
    case ESP_RST_SW:        return "SW";
    case ESP_RST_PANIC:     return "PANIC";
    case ESP_RST_INT_WDT:   return "INT_WDT";
    case ESP_RST_TASK_WDT:  return "TASK_WDT";
    case ESP_RST_WDT:       return "WDT";
    case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
    case ESP_RST_BROWNOUT:  return "BROWNOUT";
    default:                return "UNKNOWN";
  }
}
static const char* gnm(int g) {
  static const char* const t[] = {"R", "N", "1", "2", "3", "4", "5"};
  return (g >= -1 && g <= 5) ? t[g + 1] : "-";
}

static void diagLive() {
  hb.up = millis() / 1000UL;
  hb.heap = ESP.getFreeHeap();
  hb.minHeap = ESP.getMinFreeHeap();
  hb.gear = (currentGear == 999) ? 100 : currentGear;
  hb.wifi = wifiOn ? 1 : 0;
  rtcHb = hb;
  rtcHbMagic = RTC_HB_MAGIC;
}

void diagSysEv(uint8_t type, int8_t alt = 100, uint16_t code = 0) {
  portENTER_CRITICAL(&diagMux);
  SysEv& e = sysEvs[seHead];
  e.seq = hb.seq;
  e.t = millis() / 1000UL;
  e.type = type;
  e.gear = (currentGear == 999) ? 100 : (int8_t)currentGear;
  e.alt = alt;
  e.wifi = wifiOn ? 1 : 0;
  e.code = code;
  for (int k = 0; k < NH; k++) e.h[k] = (int16_t)hraw[k];
  seHead = (seHead + 1) % LOG_SYSEVS;
  if (seCnt < LOG_SYSEVS) seCnt++;
  dirtySe = true;
  portEXIT_CRITICAL(&diagMux);
}

void diagSave(bool forceHb = false) {
  diagLive();
  bool seDirty;
  static SysEv seSnap[LOG_SYSEVS];
  uint8_t shSnap = 0, scSnap = 0;
  portENTER_CRITICAL(&diagMux);
  seDirty = dirtySe;
  if (seDirty) {
    dirtySe = false;
    memcpy(seSnap, sysEvs, sizeof(sysEvs));
    shSnap = seHead;
    scSnap = seCnt;
  }
  portEXIT_CRITICAL(&diagMux);
  if (!forceHb && !dirtyBoots && !dirtyEv && !dirtyGs && !seDirty) return;
  prefsDiag.begin("diag", false);
  prefsDiag.putBytes("hb", &hb, sizeof(hb));
  if (dirtyBoots) {
    dirtyBoots = false;
    prefsDiag.putBytes("boots", boots, sizeof(boots));
    prefsDiag.putUChar("nb", nBoots);
  }
  if (dirtyEv) {
    dirtyEv = false;
    prefsDiag.putBytes("ev", evs, sizeof(evs));
    prefsDiag.putUChar("eh", evHead);
    prefsDiag.putUChar("ec", evCnt);
  }
  if (seDirty) {
    prefsDiag.putBytes("se", seSnap, sizeof(seSnap));
    prefsDiag.putUChar("sh", shSnap);
    prefsDiag.putUChar("sc", scSnap);
  }
  if (dirtyGs) {
    dirtyGs = false;
    prefsDiag.putBytes("gs", gst, sizeof(gst));
  }
  prefsDiag.end();
}

void markWrongGear(bool fromWeb, int8_t actualGear) {
  Match m = matchGear();
  int8_t alt = (actualGear != 100) ? actualGear : (m.valid ? (int8_t)m.gear2 : 100);
  uint16_t d1 = (m.valid && m.d1 < 65535.0f) ? (uint16_t)m.d1 : 65535;
  diagSysEv(fromWeb ? SE_MARK_WEB : SE_MARK_BTN, alt, d1);
  diagSave(true);
  markToastUntil = millis() + 1800UL;
  uiWifiBadge();
#if DEBUG_MODE == 1
  Serial.printf(">> MARKED (%s): show=%s alt=%s H=%d/%d/%d d=%u\n",
                fromWeb ? "WEB" : "BTN", gnm(currentGear == 999 ? 100 : currentGear),
                gnm(alt), hraw[0], hraw[1], hraw[2], d1);
#endif
}

void diagInit() {
  bootReason = (uint8_t)esp_reset_reason();
  Hb prev;
  memset(&prev, 0, sizeof(prev));
  prefsDiag.begin("diag", false);
  bool havePrev = prefsDiag.getBytes("hb", &prev, sizeof(prev)) == sizeof(prev);
  if (prefsDiag.getBytes("boots", boots, sizeof(boots)) == sizeof(boots)) nBoots = prefsDiag.getUChar("nb", 0);
  if (prefsDiag.getBytes("ev", evs, sizeof(evs)) == sizeof(evs)) {
    evHead = prefsDiag.getUChar("eh", 0);
    evCnt = prefsDiag.getUChar("ec", 0);
  }
  if (prefsDiag.getBytes("se", sysEvs, sizeof(sysEvs)) == sizeof(sysEvs)) {
    seHead = prefsDiag.getUChar("sh", 0);
    seCnt = prefsDiag.getUChar("sc", 0);
  }
  if (prefsDiag.getBytes("gs", gst, sizeof(gst)) != sizeof(gst)) memset(gst, 0, sizeof(gst));
  uint16_t seq = prefsDiag.getUShort("seq", 0) + 1;
  prefsDiag.putUShort("seq", seq);
  prefsDiag.end();

  // ถ้ารีเซ็ตจาก WDT/Panic/SW ให้ใช้ Hb จาก RTC RAM ที่สดกว่า NVS
  if (bootReason != ESP_RST_POWERON && rtcHbMagic == RTC_HB_MAGIC && rtcHb.seq == (uint16_t)(seq - 1)) {
    prev = rtcHb;
    havePrev = true;
  }

  if (nBoots > LOG_BOOTS) nBoots = 0;
  if (evCnt > LOG_EVENTS || evHead >= LOG_EVENTS) { evCnt = 0; evHead = 0; }
  if (seCnt > LOG_SYSEVS || seHead >= LOG_SYSEVS) { seCnt = 0; seHead = 0; }

  if (havePrev) {
    if (nBoots == LOG_BOOTS) { memmove(&boots[0], &boots[1], sizeof(BootRec) * (LOG_BOOTS - 1)); nBoots--; }
    BootRec& r = boots[nBoots++];
    r.seq = seq; r.reason = bootReason; r.pad = 0; r.prev = prev;
    dirtyBoots = true;
  }
  memset(&hb, 0, sizeof(hb));
  hb.seq = seq;
  diagSave(true);
  diagLastSave = millis();
}

void diagArm() {
#if ESP_IDF_VERSION_MAJOR >= 5
  esp_task_wdt_config_t wc = { WDT_TIMEOUT_MS, 0, true };
  esp_task_wdt_reconfigure(&wc);
#else
  esp_task_wdt_init(WDT_TIMEOUT_MS / 1000, true);
#endif
  enableLoopWDT();
}

void diagGear(int to, const Match& m) {
  GearEv& e = evs[evHead];
  e.seq = hb.seq; e.t = millis() / 1000UL;
  e.from = (currentGear == 999) ? 100 : currentGear;
  e.to = to;
  for (int k = 0; k < NH; k++) e.h[k] = hraw[k];
  e.d1 = (m.valid && m.d1 < 65535.0f) ? (uint16_t)m.d1 : 65535;
  evHead = (evHead + 1) % LOG_EVENTS;
  if (evCnt < LOG_EVENTS) evCnt++;
  dirtyEv = true;
}

void diagLoop(const Match& m) {
  uint32_t now = millis();
  if (diagLastLoop) {
    uint32_t dt = now - diagLastLoop;
    if (dt > hb.loopMax) hb.loopMax = dt > 65535UL ? 65535 : (uint16_t)dt;
    if (dt > 500) {
      if (hb.stalls < 65535) hb.stalls++;
      static uint32_t lastStallLog = 0;
      if (now - lastStallLog >= 2000) {
        lastStallLog = now;
        diagSysEv(SE_STALL, 100, dt > 65535UL ? 65535 : (uint16_t)dt);
      }
    }
  }
  diagLastLoop = now;

  if (now - diagLastSample >= 250) {
    diagLastSample = now;
    diagLive(); // อัปเดต RTC RAM ทุก 250ms (ไม่เปลือง Flash)
#if VSENSE_PIN >= 0
    uint32_t mv = (uint32_t)(analogReadMilliVolts(VSENSE_PIN) * VSENSE_RATIO);
    hb.vLast = (uint16_t)mv;
    if (!hb.vMin || mv < hb.vMin) hb.vMin = (uint16_t)mv;
    if (mv > hb.vMax) hb.vMax = (uint16_t)mv;
#endif
    if (currentGear != 999 && !cap.on && m.valid && m.gear == currentGear && m.d1 <= UNKNOWN_DIST) {
      GearStat& s = gst[wifiOn ? 1 : 0][gearIdx(currentGear)];
      s.n++;
      for (int k = 0; k < NH; k++) {
        float x = hraw[k], d = x - s.mean[k];
        s.mean[k] += d / s.n;
        s.m2[k] += d * (x - s.mean[k]);
        if (s.n == 1 || x < s.mn[k]) s.mn[k] = (int16_t)x;
        if (s.n == 1 || x > s.mx[k]) s.mx[k] = (int16_t)x;
      }
      dirtyGs = true;
    }
  }
  if (now - diagLastSave >= DIAG_SAVE_MS) { diagLastSave = now; diagSave(true); }
}

static uint32_t sessEpoch(uint16_t seq) {
  if (seq == hb.seq) return epochOff;
  for (int i = 0; i < nBoots; i++) if (boots[i].prev.seq == seq) return boots[i].prev.e0;
  return 0;
}
static void fmtEpoch(char* out, size_t n, uint32_t e) {
  if (!e) { out[0] = 0; return; }
  time_t t = (time_t)e; struct tm tmv;
  gmtime_r(&t, &tmv);
  strftime(out, n, "%Y-%m-%d %H:%M:%S", &tmv);
}
static void jHb(String& j, const Hb& h) {
  char b[220];
  snprintf(b, sizeof(b), "{\"seq\":%u,\"e0\":%lu,\"up\":%lu,\"heap\":%lu,\"mh\":%lu,\"lm\":%u,\"st\":%u,\"v\":[%u,%u,%u],\"g\":%d,\"w\":%u}",
           h.seq, (unsigned long)h.e0, (unsigned long)h.up, (unsigned long)h.heap, (unsigned long)h.minHeap,
           h.loopMax, h.stalls, h.vLast, h.vMin, h.vMax, h.gear, h.wifi);
  j += b;
}
static void jDiag(String& j) {
  diagLive();
  char b[96];
  snprintf(b, sizeof(b), "\"boot\":{\"seq\":%u,\"rs\":\"%s\",\"e0\":%lu},\"now\":", hb.seq, rstName(bootReason), (unsigned long)epochOff);
  j += b; jHb(j, hb); j += ",\"boots\":[";
  for (int i = 0; i < nBoots; i++) {
    snprintf(b, sizeof(b), "%s{\"seq\":%u,\"rs\":\"%s\",\"p\":", i ? "," : "", boots[i].seq, rstName(boots[i].reason));
    j += b; jHb(j, boots[i].prev); j += "}";
  }
  j += "]";
}
static void sendChunk(String& s) { if (s.length()) { esp_task_wdt_reset(); server.sendContent(s); s = ""; } }
static void startDownload(const char* type, const char* name) {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  char b[64]; snprintf(b, sizeof(b), "attachment; filename=\"%s\"", name);
  server.sendHeader("Content-Disposition", b);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, type, "");
}

void hDiag() {
  wifiTouch();
  static SysEv seSnap[LOG_SYSEVS];
  uint8_t shSnap, scSnap;
  portENTER_CRITICAL(&diagMux);
  memcpy(seSnap, sysEvs, sizeof(sysEvs));
  shSnap = seHead; scSnap = seCnt;
  portEXIT_CRITICAL(&diagMux);

  String j; j.reserve(4096); j = "{"; jDiag(j);
  char b[160];
  snprintf(b, sizeof(b), ",\"ne\":%u,\"ns\":%u,\"sysLog\":[", evCnt, scSnap);
  j += b;
  int take = scSnap > 20 ? 20 : scSnap;
  int start = (shSnap + LOG_SYSEVS - take) % LOG_SYSEVS;
  for (int n = 0; n < take; n++) {
    const SysEv& e = seSnap[(start + n) % LOG_SYSEVS];
    uint32_t e0 = sessEpoch(e.seq);
    snprintf(b, sizeof(b), "%s{\"s\":%u,\"t\":%lu,\"e\":%lu,\"ty\":%u,\"g\":%d,\"a\":%d,\"w\":%u,\"c\":%u,\"h\":[%d,%d,%d]}",
             n ? "," : "", e.seq, (unsigned long)e.t, (unsigned long)(e0 ? e0 + e.t : 0),
             e.type, e.gear, e.alt, e.wifi, e.code, e.h[0], e.h[1], e.h[2]);
    j += b;
  }
  j += "]}";
  sendJson(j);
}

void hMark() {
  wifiTouch();
  int8_t act = 100;
  if (server.hasArg("g") && server.arg("g").length()) {
    int g = server.arg("g").toInt();
    if (g >= -1 && g <= 5) act = (int8_t)g;
  }
  markWrongGear(true, act);
  sendJson("{\"ok\":true}");
}

void hExport() {
  wifiTouch();
  startDownload("application/json", "geartpms-log.json");
  String j; j.reserve(1600);
  j = "{\"fw\":\"" FW_VERSION "\","; jDiag(j); sendChunk(j);
  char b[200];
  j = ",\"events\":[";
  int start = (evHead + LOG_EVENTS - evCnt) % LOG_EVENTS;
  for (int n = 0; n < evCnt; n++) {
    const GearEv& e = evs[(start + n) % LOG_EVENTS];
    uint32_t e0 = sessEpoch(e.seq);
    snprintf(b, sizeof(b), "%s{\"s\":%u,\"t\":%lu,\"e\":%lu,\"f\":%d,\"g\":%d,\"h\":[%d,%d,%d],\"d\":%u}", n ? "," : "",
             e.seq, (unsigned long)e.t, (unsigned long)(e0 ? e0 + e.t : 0), e.from, e.to, e.h[0], e.h[1], e.h[2], e.d1);
    j += b; if (j.length() > 1200) sendChunk(j);
  }
  j += "],\"sysLog\":[";
  static SysEv seSnap[LOG_SYSEVS];
  uint8_t shSnap, scSnap;
  portENTER_CRITICAL(&diagMux);
  memcpy(seSnap, sysEvs, sizeof(sysEvs));
  shSnap = seHead; scSnap = seCnt;
  portEXIT_CRITICAL(&diagMux);
  int seStart = (shSnap + LOG_SYSEVS - scSnap) % LOG_SYSEVS;
  for (int n = 0; n < scSnap; n++) {
    const SysEv& e = seSnap[(seStart + n) % LOG_SYSEVS];
    uint32_t e0 = sessEpoch(e.seq);
    snprintf(b, sizeof(b), "%s{\"s\":%u,\"t\":%lu,\"e\":%lu,\"ty\":%u,\"g\":%d,\"a\":%d,\"w\":%u,\"c\":%u,\"h\":[%d,%d,%d]}",
             n ? "," : "", e.seq, (unsigned long)e.t, (unsigned long)(e0 ? e0 + e.t : 0),
             e.type, e.gear, e.alt, e.wifi, e.code, e.h[0], e.h[1], e.h[2]);
    j += b; if (j.length() > 1200) sendChunk(j);
  }
  j += "],\"stats\":[";
  for (int w = 0; w < 2; w++) {
    j += w ? ",[" : "[";
    for (int g = 0; g < 7; g++) {
      const GearStat& s = gst[w][g];
      float sd[3]; for (int k = 0; k < NH; k++) sd[k] = s.n > 1 ? sqrtf(s.m2[k] / s.n) : 0;
      snprintf(b, sizeof(b), "%s{\"n\":%lu,\"mean\":[%.1f,%.1f,%.1f],\"sd\":[%.1f,%.1f,%.1f],\"mn\":[%d,%d,%d],\"mx\":[%d,%d,%d]}",
               g ? "," : "", (unsigned long)s.n, s.mean[0], s.mean[1], s.mean[2], sd[0], sd[1], sd[2],
               s.mn[0], s.mn[1], s.mn[2], s.mx[0], s.mx[1], s.mx[2]);
      j += b;
    }
    j += "]";
  }
  j += "]"; sendChunk(j);
  snprintf(b, sizeof(b), ",\"learned\":{\"mask\":%u,\"lock\":%s,\"vec\":[", (unsigned)learnedMask, learnEnabled ? "false" : "true");
  j = b;
  for (int g = 0; g < 7; g++) { snprintf(b, sizeof(b), "%s[%d,%d,%d]", g ? "," : "", vecs[g][0], vecs[g][1], vecs[g][2]); j += b; }
  j += "],\"runs\":[";
  for (int g = 0; g < 7; g++) {
    j += g ? ",[" : "[";
    for (int r = 0; r < runCnt[g]; r++) {
      const Run& u = runs[g][r];
      snprintf(b, sizeof(b), "%s[%d,%d,%d,%d,%d,%d,%d,%d,%d]", r ? "," : "", u.mean[0], u.mean[1], u.mean[2],
               u.lo[0], u.lo[1], u.lo[2], u.hi[0], u.hi[1], u.hi[2]);
      j += b;
    }
    j += "]"; if (j.length() > 1200) sendChunk(j);
  }
  j += "]}}"; sendChunk(j); server.sendContent("");
}

void hEventsCsv() {
  wifiTouch();
  startDownload("text/csv; charset=utf-8", "geartpms-events.csv");
  server.sendContent("boot,t_s,datetime,from,to,h0,h1,h2,dist\n");
  char b[120], dt[24]; String j;
  int start = (evHead + LOG_EVENTS - evCnt) % LOG_EVENTS;
  for (int n = 0; n < evCnt; n++) {
    const GearEv& e = evs[(start + n) % LOG_EVENTS];
    uint32_t e0 = sessEpoch(e.seq);
    fmtEpoch(dt, sizeof(dt), e0 ? e0 + e.t : 0);
    snprintf(b, sizeof(b), "%u,%lu,%s,%s,%s,%d,%d,%d,%u\n", e.seq, (unsigned long)e.t, dt, gnm(e.from), gnm(e.to),
             e.h[0], e.h[1], e.h[2], e.d1);
    j += b; if (j.length() > 1000) sendChunk(j);
  }
  sendChunk(j); server.sendContent("");
}

static void safeAppend(char* b, size_t sz, int& p, const char* fmt, ...) {
  if (p < 0 || (size_t)p >= sz - 1) return;
  va_list ap; va_start(ap, fmt);
  int w = vsnprintf(b + p, sz - p, fmt, ap);
  va_end(ap);
  if (w > 0) p = ((size_t)(p + w) < sz) ? (p + w) : (int)(sz - 1);
}

void hStatsCsv() {
  wifiTouch();
  startDownload("text/csv; charset=utf-8", "geartpms-gearstats.csv");
  server.sendContent("wifi,gear,seconds,samples,learned_h0,learned_h1,learned_h2,mean_h0,mean_h1,mean_h2,sd_h0,sd_h1,sd_h2,"
                     "min_h0,min_h1,min_h2,max_h0,max_h1,max_h2,drift_h0,drift_h1,drift_h2\n");
  char b[360];
  for (int w = 0; w < 2; w++) {
    for (int g = 0; g < 7; g++) {
      const GearStat& s = gst[w][g];
      if (!s.n) continue;
      bool lr = (learnedMask >> g) & 1;
      float sd[3]; for (int k = 0; k < NH; k++) sd[k] = s.n > 1 ? sqrtf(s.m2[k] / s.n) : 0;
      int p = 0;
      safeAppend(b, sizeof(b), p, "%s,%s,%lu,%lu,", w ? "on" : "off", gnm(idxToGear(g)), (unsigned long)(s.n / 4), (unsigned long)s.n);
      for (int k = 0; k < NH; k++) {
        if (lr) safeAppend(b, sizeof(b), p, "%d,", vecs[g][k]);
        else    safeAppend(b, sizeof(b), p, ",");
      }
      safeAppend(b, sizeof(b), p, "%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%d,%d,%d,%d,%d,%d,",
                 s.mean[0], s.mean[1], s.mean[2], sd[0], sd[1], sd[2], s.mn[0], s.mn[1], s.mn[2], s.mx[0], s.mx[1], s.mx[2]);
      for (int k = 0; k < NH; k++) {
        if (lr) safeAppend(b, sizeof(b), p, "%.1f%s", s.mean[k] - vecs[g][k], k < NH - 1 ? "," : "");
        else if (k < NH - 1) safeAppend(b, sizeof(b), p, ",");
      }
      safeAppend(b, sizeof(b), p, "\n");
      server.sendContent(b);
    }
  }
  server.sendContent("");
}

void hLogClear() {
  wifiTouch();
  nBoots = 0; evHead = 0; evCnt = 0;
  memset(boots, 0, sizeof(boots)); memset(evs, 0, sizeof(evs)); memset(gst, 0, sizeof(gst));
  portENTER_CRITICAL(&diagMux);
  seHead = 0; seCnt = 0;
  memset(sysEvs, 0, sizeof(sysEvs));
  dirtySe = true;
  portEXIT_CRITICAL(&diagMux);
  hb.loopMax = 0; hb.stalls = 0; hb.vMin = 0; hb.vMax = 0;
  dirtyBoots = dirtyEv = dirtyGs = true;
  diagSave(true);
  sendJson("{\"ok\":true}");
}

void hTime() {
  wifiTouch();
  uint32_t t = strtoul(server.arg("t").c_str(), nullptr, 10);
  if (t < 1600000000UL) { sendJson("{\"ok\":false}"); return; }
  epochOff = t - millis() / 1000UL;
  hb.e0 = epochOff;
  sendJson("{\"ok\":true}");
}

bool wifiStart() {
  if (wifiOn) return true;
  if (ESP.getFreeHeap() < WIFI_MIN_HEAP) return false;
  if (!wifiEvReg) {
    wifiEvReg = true;
    WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t) {
      diagSysEv(SE_STA_CONN, 100, 0);
    }, ARDUINO_EVENT_WIFI_AP_STACONNECTED);
    WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) {
      wifiDrops++;
#if ESP_IDF_VERSION_MAJOR >= 5
      uint16_t reason = info.wifi_ap_stadisconnected.reason;
#else
      uint16_t reason = info.wifi_ap_stadisconnected.aid;
#endif
      diagSysEv(SE_STA_DISC, 100, reason);
    }, ARDUINO_EVENT_WIFI_AP_STADISCONNECTED);
  }
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);                  // ปิด modem sleep กัน WiFi หลุดตอนใช้ร่วมกับ BLE
  WiFi.setTxPower(WIFI_POWER_17dBm);     // แรงพอทะลุคอนโซลรถ แต่ยังต่ำกว่า 19.5dBm กันไฟกระชาก
  IPAddress apIp;
  apIp.fromString(WIFI_IP);
  WiFi.softAPConfig(apIp, apIp, IPAddress(255, 255, 255, 0));
  if (!WiFi.softAP(WIFI_SSID, WIFI_PASS, 6, 0, 2)) {
    WiFi.mode(WIFI_OFF);
    return false;
  }
  MDNS.begin("geartpms");                // เข้าผ่าน http://geartpms.local ได้
  server.begin();
  wifiOn = true;
  wifiStopReq = false;
  wifiTouch();
  diagSysEv(SE_WIFI_ON, 100, 0);
  uiWifiBadge();
#if DEBUG_MODE == 1
  Serial.printf(">> WiFi เปิด: %s / %s  http://%s (http://geartpms.local)\n", WIFI_SSID, WIFI_PASS, WIFI_IP);
#endif
  return true;
}

void wifiStop() {
  if (!wifiOn) return;
  MDNS.end();
  server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiOn = false;
  wifiStopReq = false;
  diagSysEv(SE_WIFI_OFF, 100, 0);
  uiWifiBadge();
  if (menuOpen) menuRefresh();
#if DEBUG_MODE == 1
  Serial.println(">> WiFi ปิดแล้ว");
#endif
}

static void sendJson(const String& j) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", j);
}
static void jNum(String& j, float v, int dec) {
  if (isnan(v)) { j += "null"; return; }
  char b[20]; snprintf(b, sizeof(b), "%.*f", dec, v); j += b;
}
static void safeNum(char* b, size_t sz, int& p, float v, int dec) {
  if (isnan(v)) safeAppend(b, sz, p, "null");
  else          safeAppend(b, sz, p, "%.*f", dec, v);
}

void hRoot() {
  wifiTouch();
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html; charset=utf-8", WEB_UI, sizeof(WEB_UI) - 1);
}
void hManifest() {
  server.sendHeader("Cache-Control", "public, max-age=86400");
  server.send_P(200, "application/manifest+json", WEB_MANIFEST, sizeof(WEB_MANIFEST) - 1);
}
void hIcon() {
  server.sendHeader("Cache-Control", "public, max-age=86400");
  server.send_P(200, "image/svg+xml", WEB_ICON, sizeof(WEB_ICON) - 1);
}

// ใช้ static buffer แทน String dynamic allocation ลด Heap Fragmentation 100% เมื่อเปิดหน้าปัด Live นานๆ
void hState() {
  Tire snap[4];
  int ps;
  portENTER_CRITICAL(&tpmsMux);
  for (int i = 0; i < 4; i++) snap[i] = tires[i];
  ps = pairingSlot;
  portEXIT_CRITICAL(&tpmsMux);
  if (ps >= 4) ps = -1;

  static char j[2048];
  int p = 0;
  safeAppend(j, sizeof(j), p, "{\"h\":[%d,%d,%d],\"g\":", (int)(hf[0] + 0.5f), (int)(hf[1] + 0.5f), (int)(hf[2] + 0.5f));
  if (currentGear == 999) safeAppend(j, sizeof(j), p, "null");
  else                    safeAppend(j, sizeof(j), p, "%d", currentGear);
  safeAppend(j, sizeof(j), p, ",\"m\":%u,\"lrn\":%s,\"v\":[", (unsigned)learnedMask, learnEnabled ? "true" : "false");
  for (int g = 0; g < 7; g++) safeAppend(j, sizeof(j), p, "%s[%d,%d,%d]", g ? "," : "", vecs[g][0], vecs[g][1], vecs[g][2]);
  safeAppend(j, sizeof(j), p, "],\"rc\":[%d,%d,%d,%d,%d,%d,%d],\"ln\":{\"on\":%d,\"i\":%d,\"t\":%lu,\"d\":%lu,\"n\":%lu,\"seq\":%u,\"ok\":%d,\"li\":%d,\"lo\":[%d,%d,%d],\"hi\":[%d,%d,%d]}",
             runCnt[0], runCnt[1], runCnt[2], runCnt[3], runCnt[4], runCnt[5], runCnt[6],
             cap.on ? 1 : 0, cap.idx, cap.on ? (unsigned long)(millis() - cap.t0) : 0UL, (unsigned long)cap.dur, (unsigned long)cap.n,
             (unsigned)cap.seq, cap.lastOk ? 1 : 0, cap.lastIdx,
             cap.on && cap.n ? cap.mn[0] : 0, cap.on && cap.n ? cap.mn[1] : 0, cap.on && cap.n ? cap.mn[2] : 0,
             cap.on && cap.n ? cap.mx[0] : 0, cap.on && cap.n ? cap.mx[1] : 0, cap.on && cap.n ? cap.mx[2] : 0);
  safeAppend(j, sizeof(j), p, ",\"tp\":{\"demo\":%s,\"bar\":%s,\"lo\":", demoMode ? "true" : "false", useBar ? "true" : "false");
  safeNum(j, sizeof(j), p, LOW_KPA, 1); safeAppend(j, sizeof(j), p, ",\"wa\":");
  safeNum(j, sizeof(j), p, WARN_KPA, 1); safeAppend(j, sizeof(j), p, ",\"hi\":");
  safeNum(j, sizeof(j), p, HIGH_KPA, 1); safeAppend(j, sizeof(j), p, ",\"pair\":%d,\"tires\":[", ps);
  for (int i = 0; i < 4; i++) {
    const Tire& t = snap[i];
    safeAppend(j, sizeof(j), p, "%s{\"k\":", i ? "," : "");
    safeNum(j, sizeof(j), p, t.kpa, 1); safeAppend(j, sizeof(j), p, ",\"c\":");
    safeNum(j, sizeof(j), p, t.tempC, 1);
    safeAppend(j, sizeof(j), p, ",\"b\":%d,\"s\":%d,\"m\":\"%s\",\"a\":%lu}", t.batt, tireStatus(t), t.mac,
               t.last ? (unsigned long)((millis() - t.last) / 1000) : 0UL);
  }
  long remain = (long)(WIFI_IDLE_MS - (millis() - wifiLastAct)) / 1000;
  if (remain < 0) remain = 0;
  safeAppend(j, sizeof(j), p, "]},\"sys\":{\"ssid\":\"%s\",\"ip\":\"%s\",\"cl\":%d,\"wd\":%u,\"off\":%ld,\"heap\":%u,\"up\":%lu,\"ver\":\"%s\","
                              "\"rs\":\"%s\",\"bs\":%u,\"lm\":%u,\"st\":%u,\"mh\":%u,\"vv\":[%u,%u,%u]}}",
             WIFI_SSID, WIFI_IP, WiFi.softAPgetStationNum(), (unsigned)wifiDrops, remain, (unsigned)ESP.getFreeHeap(), millis() / 1000UL, FW_VERSION,
             rstName(bootReason), hb.seq, hb.loopMax, hb.stalls, (unsigned)ESP.getMinFreeHeap(), hb.vLast, hb.vMin, hb.vMax);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", j);
}

void hLearn() {
  wifiTouch();
  if (!learnEnabled) { sendJson("{\"ok\":false,\"err\":\"locked\"}"); return; }
  int i = server.arg("i").toInt();
  int sec = server.hasArg("s") ? server.arg("s").toInt() : CAP_DEFAULT_S;
  if (i < 0 || i > 6) { sendJson("{\"ok\":false,\"err\":\"index\"}"); return; }
  if (!capStart(i, sec)) { sendJson("{\"ok\":false,\"err\":\"busy\"}"); return; }
  sendJson("{\"ok\":true}");
}
void hLearnCancel() { wifiTouch(); capCancel(); sendJson("{\"ok\":true}"); }

void hGears() {
  String j; j.reserve(900); char b[160]; j += "{\"g\":[";
  for (int g = 0; g < 7; g++) {
    int mn[NH], mx[NH];
    for (int k = 0; k < NH; k++) {
      mn[k] = vecs[g][k]; mx[k] = vecs[g][k];
      for (int r = 0; r < runCnt[g]; r++) {
        if (runs[g][r].lo[k] < mn[k]) mn[k] = runs[g][r].lo[k];
        if (runs[g][r].hi[k] > mx[k]) mx[k] = runs[g][r].hi[k];
      }
    }
    snprintf(b, sizeof(b), "%s{\"n\":%d,\"c\":[%d,%d,%d],\"mn\":[%d,%d,%d],\"mx\":[%d,%d,%d]}", g ? "," : "",
             runCnt[g], vecs[g][0], vecs[g][1], vecs[g][2], mn[0], mn[1], mn[2], mx[0], mx[1], mx[2]);
    j += b;
  }
  j += "]}"; sendJson(j);
}

void hRuns() {
  int i = server.arg("i").toInt();
  if (i < 0 || i > 6) { sendJson("{\"ok\":false}"); return; }
  String j; j.reserve(500); char b[100];
  snprintf(b, sizeof(b), "{\"i\":%d,\"r\":[", i); j += b;
  for (int r = 0; r < runCnt[i]; r++) {
    const Run& u = runs[i][r];
    snprintf(b, sizeof(b), "%s[%d,%d,%d,%d,%d,%d,%d,%d,%d]", r ? "," : "", u.mean[0], u.mean[1], u.mean[2],
             u.lo[0], u.lo[1], u.lo[2], u.hi[0], u.hi[1], u.hi[2]);
    j += b;
  }
  j += "]}"; sendJson(j);
}

void hRunDel() {
  wifiTouch();
  if (!learnEnabled) { sendJson("{\"ok\":false,\"err\":\"locked\"}"); return; }
  int i = server.arg("i").toInt();
  if (i < 0 || i > 6) { sendJson("{\"ok\":false}"); return; }
  removeRun(i, server.arg("r").toInt());
  sendJson("{\"ok\":true}");
}
void hGearClear() {
  wifiTouch();
  if (!learnEnabled) { sendJson("{\"ok\":false,\"err\":\"locked\"}"); return; }
  int i = server.arg("i").toInt();
  if (i < 0 || i > 6) { sendJson("{\"ok\":false}"); return; }
  clearGear(i);
  sendJson("{\"ok\":true}");
}
void hClear() {
  wifiTouch();
  if (!learnEnabled) { sendJson("{\"ok\":false,\"err\":\"locked\"}"); return; }
  clearLearnedCore();
  sendJson("{\"ok\":true}");
}
void hImport() {
  wifiTouch();
  if (!learnEnabled) { sendJson("{\"ok\":false,\"err\":\"locked\"}"); return; }
  int mask = server.arg("mask").toInt();
  String vs = server.arg("vec");
  int16_t nv[7][NH];
  memset(nv, 0, sizeof(nv));
  int g = 0, pos = 0;
  while (g < 7 && pos <= (int)vs.length()) {
    int semi = vs.indexOf(';', pos);
    String part = (semi < 0) ? vs.substring(pos) : vs.substring(pos, semi);
    int a = 0, b = 0, c = 0;
    if (sscanf(part.c_str(), "%d,%d,%d", &a, &b, &c) != 3) { sendJson("{\"ok\":false,\"err\":\"format\"}"); return; }
    nv[g][0] = a; nv[g][1] = b; nv[g][2] = c;
    g++;
    if (semi < 0) break;
    pos = semi + 1;
  }
  if (g != 7) { sendJson("{\"ok\":false,\"err\":\"count\"}"); return; }
  learnedMask = (uint8_t)(mask & 0x7F);
  memcpy(vecs, nv, sizeof(vecs));
  memset(runs, 0, sizeof(runs));
  memset(runCnt, 0, sizeof(runCnt));
  saveLearned();
  saveRuns();
  updateLearnedLabel();
  sendJson("{\"ok\":true}");
}

void hLock() { wifiTouch(); learnEnabled = server.arg("on") == "1"; saveLearnFlag(); updateLearnedLabel(); sendJson("{\"ok\":true}"); }
void hUnit() { wifiTouch(); setUnit(server.arg("bar") == "1"); sendJson("{\"ok\":true}"); }
void hMode() {
  wifiTouch();
  bool demo = server.arg("demo") == "1";
  if (demo == demoMode) { sendJson("{\"ok\":true}"); return; }
  sendJson("{\"ok\":true,\"restart\":true}");
  delay(150);
  setModeAndRestart(demo);
}
void hTpms() {
  wifiTouch();
  float lo = server.arg("lo").toFloat(), wa = server.arg("wa").toFloat(), hi = server.arg("hi").toFloat();
  if (!(lo > 0 && lo < wa && wa < hi && hi < 1000)) { sendJson("{\"ok\":false,\"err\":\"order\"}"); return; }
  LOW_KPA = lo; WARN_KPA = wa; HIGH_KPA = hi; saveThresholds();
  portENTER_CRITICAL(&tpmsMux); for (int i = 0; i < 4; i++) tires[i].dirty = true; portEXIT_CRITICAL(&tpmsMux);
  sendJson("{\"ok\":true}");
}
void hPair() {
  wifiTouch();
  String a = server.arg("a");
  if (a == "start") { if (!startPairing()) { sendJson("{\"ok\":false,\"err\":\"demo\"}"); return; } }
  else if (a == "skip") {
    portENTER_CRITICAL(&tpmsMux);
    if (pairingSlot >= 0) { pairingSlot = pairingSlot + 1; pairUiDirty = true; }
    portEXIT_CRITICAL(&tpmsMux);
  } else if (a == "cancel") { if (pairingSlot >= 0) cancelPairing(); }
  sendJson("{\"ok\":true}");
}
void hWifi() { wifiTouch(); sendJson("{\"ok\":true}"); if (server.arg("on") != "1") wifiStopReq = true; }

void hOtaDone() {
  otaBusy = false;
  if (Update.hasError()) {
    server.send(500, "text/plain", Update.errorString());
  } else {
    server.send(200, "text/plain", "OK");
    delay(400);
    ESP.restart();
  }
}
void hOtaUpload() {
  HTTPUpload& up = server.upload();
  wifiTouch();
  esp_task_wdt_reset();
  if (up.status == UPLOAD_FILE_START) {
    otaBusy = true;
    if (!demoMode) NimBLEDevice::getScan()->stop();
    diagSave(true);
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
#if DEBUG_MODE == 1
      Update.printError(Serial);
#endif
    }
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (Update.write(up.buf, up.currentSize) != up.currentSize) {
#if DEBUG_MODE == 1
      Update.printError(Serial);
#endif
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (!Update.end(true)) {
#if DEBUG_MODE == 1
      Update.printError(Serial);
#endif
    }
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    otaBusy = false;
  }
}

void wifiRoutes() {
  server.on("/", HTTP_GET, hRoot);
  server.on("/manifest.json", HTTP_GET, hManifest);
  server.on("/icon.svg", HTTP_GET, hIcon);
  server.on("/api/state", HTTP_GET, hState);
  server.on("/api/learn", HTTP_POST, hLearn);
  server.on("/api/learncancel", HTTP_POST, hLearnCancel);
  server.on("/api/gears", HTTP_GET, hGears);
  server.on("/api/runs", HTTP_GET, hRuns);
  server.on("/api/rundel", HTTP_POST, hRunDel);
  server.on("/api/gearclear", HTTP_POST, hGearClear);
  server.on("/api/clear", HTTP_POST, hClear);
  server.on("/api/import", HTTP_POST, hImport);
  server.on("/api/lock", HTTP_POST, hLock);
  server.on("/api/unit", HTTP_POST, hUnit);
  server.on("/api/mode", HTTP_POST, hMode);
  server.on("/api/tpms", HTTP_POST, hTpms);
  server.on("/api/pair", HTTP_POST, hPair);
  server.on("/api/wifi", HTTP_POST, hWifi);
  server.on("/api/diag", HTTP_GET, hDiag);
  server.on("/api/mark", HTTP_POST, hMark);
  server.on("/api/export.json", HTTP_GET, hExport);
  server.on("/api/events.csv", HTTP_GET, hEventsCsv);
  server.on("/api/stats.csv", HTTP_GET, hStatsCsv);
  server.on("/api/logclear", HTTP_POST, hLogClear);
  server.on("/api/time", HTTP_POST, hTime);
  server.on("/api/ota", HTTP_POST, hOtaDone, hOtaUpload);
  server.on("/favicon.ico", HTTP_GET, hIcon);
  server.onNotFound([]() { server.send(404, "text/plain", "not found"); });
}

void wifiLoop() {
  if (!wifiOn) return;
  server.handleClient();
  if (!otaBusy && (wifiStopReq || millis() - wifiLastAct > WIFI_IDLE_MS)) wifiStop();
}

/* ========================================================= */
/* ================= BLE (TPMS, Passive + Safe) ============ */
/* ========================================================= */

int findSlotLocked(const char* mac) {
  for (int i = 0; i < 4; i++) {
    if (SENSOR_MAC[i][0] && strcasecmp(SENSOR_MAC[i], mac) == 0) return i;
    if (tires[i].mac[0] && strcasecmp(tires[i].mac, mac) == 0) return i;
  }
  return -1;
}

void handleDevice(const NimBLEAdvertisedDevice* d) {
  if (otaBusy || !d || !d->haveManufacturerData()) return;
  std::string md = d->getManufacturerData();
  if (md.length() != 18) return;
  const uint8_t* p = (const uint8_t*)md.data();

  uint32_t pr = p[8] | (p[9] << 8) | (p[10] << 16) | ((uint32_t)p[11] << 24);
  int32_t tp = (int32_t)(p[12] | (p[13] << 8) | (p[14] << 16) | ((uint32_t)p[15] << 24));
  float kpa = pr / PRESSURE_DIV;
  float tc = tp / 100.0f;
  if (kpa < 0 || kpa > 1000 || tc < -40 || tc > 150) return;

  std::string macStr = d->getAddress().toString();
  const char* mac = macStr.c_str();

  portENTER_CRITICAL(&tpmsMux);
  int ps = pairingSlot;
  if (ps >= 0) {
    if (ps < 4 && d->getRSSI() > PAIR_RSSI) {
      bool dup = false;
      for (int k = 0; k < ps; k++) if (strcasecmp(tires[k].mac, mac) == 0) { dup = true; break; }
      if (!dup) {
        strncpy(tires[ps].mac, mac, sizeof(tires[ps].mac) - 1);
        tires[ps].mac[sizeof(tires[ps].mac) - 1] = 0;
        needSave = true;
        pairingSlot = ps + 1;
        pairUiDirty = true;
      }
    }
    portEXIT_CRITICAL(&tpmsMux);
    return;
  }

  int s = findSlotLocked(mac);
  if (s >= 0) {
    tires[s].kpa = kpa;
    tires[s].tempC = tc;
    tires[s].batt = p[16];
    tires[s].alarm = p[17] != 0;
    tires[s].last = millis();
    tires[s].dirty = true;
  }
  portEXIT_CRITICAL(&tpmsMux);
}

class TpmsCB : public NimBLEScanCallbacks {
 public:
  void onResult(const NimBLEAdvertisedDevice* d) override { handleDevice(d); }
};

void scanTask(void*) {
  NimBLEScan* s = NimBLEDevice::getScan();
  for (;;) {
    if (otaBusy) { delay(500); continue; }
    if (wifiOn && pairingSlot < 0) {
      // เปิด WiFi อยู่ (ไม่ได้จับคู่): สแกนสั้นๆ + พักยาว เพื่อให้ WiFi นิ่งไม่หลุด
      s->setInterval(200);
      s->setWindow(25);
      s->getResults(2000, false);
      delay(1500);
    } else {
      s->setInterval(100);
      s->setWindow(80);
      s->getResults(3000, false);
      delay(150);
    }
  }
}

void bleStart() {
  NimBLEDevice::init("");
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setScanCallbacks(new TpmsCB(), true);
  scan->setActiveScan(false);     // Passive scan: ไม่ส่ง SCAN_REQ แย่งคลื่น 2.4GHz กับ WiFi
  scan->setMaxResults(0);         // ไม่เก็บ list ใน RAM (ใช้ callback อย่างเดียว ประหยัด RAM)
  scan->setInterval(100);
  scan->setWindow(80);
  xTaskCreatePinnedToCore(scanTask, "scan", 4096, nullptr, 1, nullptr, 0);  // แยก BLE ไว้ Core 0 ไม่แย่ง Core 1 กับ LVGL/loop
}

/* ========================================================= */
/* ================= DEMO DATA (TPMS) ====================== */
/* ========================================================= */

void demoUpdate() {
  static uint32_t lastMs = 0;
  if (millis() - lastMs < 1500) return;
  lastMs = millis();
  float base[4] = { 235, 210, 232, 190 };
  portENTER_CRITICAL(&tpmsMux);
  for (int i = 0; i < 4; i++) {
    tires[i].kpa = base[i] + random(-30, 30) / 10.0f;
    tires[i].tempC = 30 + i + random(-10, 10) / 10.0f;
    tires[i].batt = 90 - i * 25;
    tires[i].alarm = false;
    tires[i].last = millis();
    tires[i].dirty = true;
  }
  portEXIT_CRITICAL(&tpmsMux);
}

/* ========================================================= */
/* ================= SETUP & LOOP ========================== */
/* ========================================================= */

void setup() {
#if DEBUG_MODE == 1
  Serial.begin(115200);
  delay(400);
#endif
  for (int i = 0; i < NBTN; i++) pinMode(btnPin[i], INPUT_PULLUP);

  uiInit();
  loadSettings();
  diagInit();
  uiUnitLabel();
  loadLearned();
  updateLearnedLabel();
  wifiRoutes();
  for (int i = 0; i < 4; i++) refreshPanel(i);

#if USE_LED
  strip.begin();
  strip.setBrightness(LED_BRIGHT_MAX);
  strip.show();
#endif

  analogReadResolution(12);
  analogSetAttenuation(ADC_ATTEN);
#if !LDR_ANALOG
  pinMode(LDR_PIN, INPUT);
#endif

  delay(200);
  for (int i = 0; i < NH; i++) { hraw[i] = readAvg(i); hf[i] = hraw[i]; }
  lightF = readLight();
  ledBright = brightFromLight(lightF);

#if BOOT_STEP_MS > 0
  bootSweep();
#endif

  if (!demoMode) bleStart();
  diagArm();

#if DEBUG_MODE == 1
  Serial.printf("=== GEAR INDICATOR + TPMS (%s) ===\n", FW_VERSION);
  Serial.printf("เรียนรู้ %d/7 (%s) | TPMS=%s\n", __builtin_popcount(learnedMask),
                learnEnabled ? "เปิด" : "ล็อก", demoMode ? "DEMO" : "REAL");
  printHelp();
#endif
}

void loop() {
#if DEBUG_MODE == 1
  handleSerial();
#endif
  wifiLoop();

  int btn = pollButtons();
  if (btn >= 0) onButton(btn);

  bool doSave = false, doUi = false;
  int ps;
  portENTER_CRITICAL(&tpmsMux);
  if (needSave) { needSave = false; doSave = true; }
  ps = pairingSlot;
  if (ps >= 4) { pairingSlot = -1; }
  else if (ps >= 0 && pairUiDirty) { pairUiDirty = false; doUi = true; }
  portEXIT_CRITICAL(&tpmsMux);

  if (doSave) savePairs();
  if (ps >= 4) {
    savePairs();
    uiPairHide();
    portENTER_CRITICAL(&tpmsMux); for (int i = 0; i < 4; i++) tires[i].dirty = true; portEXIT_CRITICAL(&tpmsMux);
  } else if (doUi) {
    uiPairShow(ps);
    for (int i = 0; i < 4; i++) refreshPanel(i);
  }

  if (demoMode) demoUpdate();

  static uint32_t lastStaleCheck = 0;
  bool staleCheck = millis() - lastStaleCheck > 10000;
  if (staleCheck) lastStaleCheck = millis();
  if (pairingSlot < 0) {
    for (int i = 0; i < 4; i++) {
      if (tires[i].dirty || staleCheck) refreshPanel(i);
    }
  }

  /* ===== HALL + GEAR (Fixed 10ms sample cadence) ===== */
  static uint32_t lastHallMs = 0;
  static Match m = { false, 0, 1e9f, 0, 1e9f };
  if (millis() - lastHallMs >= HALL_INTERVAL_MS) {
    lastHallMs = millis();
    readHall();
    capSample();
    m = matchGear();

    int cand = (currentGear == 999) ? 0 : currentGear;
    if (!m.valid) cand = 0;
    else if (m.d1 <= UNKNOWN_DIST) cand = m.gear;

    static int pathGear = 999, rawPrev = 999;
    static bool passedN = false;
    static uint32_t rawSince = 0;
    if (cand != rawPrev) { rawPrev = cand; rawSince = millis(); }
    if (currentGear != pathGear) { pathGear = currentGear; passedN = false; }
    if ((m.valid && m.gear == 0 && m.d1 <= PATH_N_DIST) || rawDistToN() <= PATH_N_DIST) passedN = true;
    // กฎความปลอดภัยเกียร์ถอย: ห้ามกระโดดจากเกียร์เดินหน้า (1-5) เข้า R ตรงๆ โดยไม่ผ่าน N (กัน 5->4 หรือ 3->4 เพี้ยนเป็น R)
    if (currentGear >= 1 && currentGear <= 5 && cand == -1 && !passedN) {
      static uint32_t lastRevBlkLog = 0;
      if (millis() - lastRevBlkLog >= 3000) {
        lastRevBlkLog = millis();
        diagSysEv(SE_REV_BLOCK, -1, (m.valid && m.d1 < 65535.0f) ? (uint16_t)m.d1 : 65535);
      }
      cand = currentGear;
    }
    if (currentGear != 999 && currentGear != 0 && cand != 0 && cand != currentGear &&
        gearColumn(currentGear) != gearColumn(cand) && !passedN &&
        millis() - rawSince < PATH_TIMEOUT_MS) cand = currentGear;

    if (m.valid && currentGear != 999 && cand != currentGear &&
        m.gear2 == currentGear && (m.d2 - m.d1) < GEAR_HYST) cand = currentGear;

    if (cand != lastCand) { lastCand = cand; candSince = millis(); }

    uint32_t needMs = (cand == 5 || cand == -1) ? GEAR_WEAK_MS : GEAR_STABLE_MS;
    if (cand != currentGear && millis() - candSince >= needMs) {
#if DEBUG_MODE == 1
      if (currentGear != 999) {
        Serial.printf("### GEAR: %s -> %s | H=%d/%d/%d | d=%.0f\n",
                      gearName(currentGear), gearName(cand), hraw[0], hraw[1], hraw[2], m.d1);
      }
#endif
      diagGear(cand, m);
      currentGear = cand;
      showGear(currentGear);
    }
  }

  diagLoop(m);
  if (markToastUntil && (int32_t)(millis() - markToastUntil) >= 0) {
    markToastUntil = 0;
    uiWifiBadge();
  }
  updateBrightness();
  updateHallValues();

#if DEBUG_MODE == 1
  static unsigned long lastDebug = 0;
  if (streamOn && millis() - lastDebug >= DEBUG_INTERVAL) {
    lastDebug = millis();
    Serial.printf("RAW H=%4d/%4d/%4d | %s (%.0f) | show=%s\n",
                  hraw[0], hraw[1], hraw[2], m.valid ? gearName(m.gear) : "-", m.d1, gearName(currentGear));
  }
#endif

  uiTick();
  delay(2);
}
