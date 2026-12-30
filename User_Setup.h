/*
  TFT_eSPI User_Setup.h สำหรับจอ ILI9488 3.5" 480x320 (SPI) บน ESP32
  วางทับไฟล์ User_Setup.h ในโฟลเดอร์ Arduino/libraries/TFT_eSPI/
*/

#define USER_SETUP_INFO "Gear_TPMS_ILI9488"

#define ILI9488_DRIVER

#define TFT_MISO -1
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_CS    5
#define TFT_DC    2
#define TFT_RST   4

#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_GFXFF
#define SMOOTH_FONT

#define SPI_FREQUENCY  27000000
#define SPI_READ_FREQUENCY 16000000
