/* 中文版：ESP32-C3 + 0.96" SSD1306 WiFi 时钟
 * 基于 Abaymelethil/rolling-digit-wifi-clock-esp32（MIT License）改写
 * 改动：东八区 CST-8 / 24 小时制 / 底部中文日期「12月3日 星期四」
 *
 * 硬件：ESP32-C3，4MB flash
 * 屏幕：0.96" SSD1306 128x64 I2C，地址 0x3C
 * 接线：SDA -> GPIO8，SCL -> GPIO9，VCC -> 3.3V，GND -> GND
 */

#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "time.h"
#include "cn_font.h"

// ---------------- 配置区 ----------------
const char* ssid     = "YOUR_WIFI_SSID";       // 改成你的 Wi-Fi 名称
const char* password = "YOUR_WIFI_PASSWORD";   // 改成你的 Wi-Fi 密码

const char* timezoneCST = "CST-8";             // 中国标准时间 UTC+8（无夏令时）
const char* ntpServer   = "cn.pool.ntp.org";   // 国内 NTP 服务器

#define I2C_SDA 8
#define I2C_SCL 9

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

int lastSecTens = 0, currentSecTens = 0;
int lastSecOnes = 0, currentSecOnes = 0;
int lastMinTens = 0, currentMinTens = 0;
int lastMinOnes = 0, currentMinOnes = 0;
int lastHourTens = 0, currentHourTens = 0;
int lastHourOnes = 0, currentHourOnes = 0;

unsigned long animStartSecTens = 0, animStartSecOnes = 0;
unsigned long animStartMinTens = 0, animStartMinOnes = 0;
unsigned long animStartHourTens = 0, animStartHourOnes = 0;

const unsigned long normalAnimDuration = 180;
unsigned long currentAnimDuration = 350;

bool isAnimatingSecTens = false, isAnimatingSecOnes = false;
bool isAnimatingMinTens = false, isAnimatingMinOnes = false;
bool isAnimatingHourTens = false, isAnimatingHourOnes = false;

bool initialRollTriggered = false;

void drawCenteredString(String text, int y) {
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(text, 0, y, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, y);
  display.print(text);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    for (;;);
  }

  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.clearDisplay();
  drawCenteredString("Live WiFi Clock", 28);
  display.display();

  display.clearDisplay();
  drawCenteredString("Connecting to WiFi...", 28);
  display.display();

  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(100);
    attempts++;
  }

  display.clearDisplay();
  if (WiFi.status() == WL_CONNECTED) {
    configTzTime(timezoneCST, ntpServer);

    struct tm timeinfo;
    int timeout = 0;
    while (!getLocalTime(&timeinfo) && timeout < 20) {
      delay(50);
      timeout++;
    }
    drawCenteredString("WiFi Connected!", 28);
  } else {
    drawCenteredString("Connection Failed", 28);
  }
  display.display();
}

void drawRollingSingleDigit(char current, char next, int x, int baseY, float progress) {
  int fontHeight = 16;
  int yOffset = progress * fontHeight;
  display.setCursor(x, baseY - yOffset);
  display.print(current);
  display.setCursor(x, (baseY + fontHeight) - yOffset);
  display.print(next);
}

void drawChineseDate(struct tm &t) {
  const char* weekdays[] = {"日", "一", "二", "三", "四", "五", "六"};
  int month = t.tm_mon + 1;
  int day   = t.tm_mday;
  int wday  = t.tm_wday;

  int monthW = (month >= 10) ? 12 : 6;
  int dayW   = (day >= 10) ? 12 : 6;

  int total = monthW + CN_W + dayW + CN_W + 3 + CN_W * 2 + CN_W;
  int x = (SCREEN_WIDTH - total) / 2;

  char numBuf[4];
  display.setFont();
  display.setTextSize(1);

  snprintf(numBuf, sizeof(numBuf), "%d", month);
  display.setCursor(x, 53);
  display.print(numBuf);
  x += monthW;

  x += drawCNText(display, "月", x, 51);

  snprintf(numBuf, sizeof(numBuf), "%d", day);
  display.setCursor(x, 53);
  display.print(numBuf);
  x += dayW;

  x += drawCNText(display, "日", x, 51);
  x += 3;
  x += drawCNText(display, "星期", x, 51);
  drawCNText(display, weekdays[wday], x, 51);
}

void drawClock() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return;

  int hours   = timeinfo.tm_hour;
  int minutes = timeinfo.tm_min;
  int seconds = timeinfo.tm_sec;

  int hourTens = hours / 10;
  int hourOnes = hours % 10;
  int minTens  = minutes / 10;
  int minOnes  = minutes % 10;
  int secTens  = seconds / 10;
  int secOnes  = seconds % 10;

  if (!initialRollTriggered) {
    lastHourTens = 0; lastHourOnes = 0;
    lastMinTens  = 0; lastMinOnes  = 0;
    lastSecTens  = 0; lastSecOnes  = 0;

    currentHourTens = hourTens; currentHourOnes = hourOnes;
    currentMinTens  = minTens;  currentMinOnes  = minOnes;
    currentSecTens  = secTens;  currentSecOnes  = secOnes;

    unsigned long now = millis();
    animStartHourTens = now; animStartHourOnes = now;
    animStartMinTens  = now; animStartMinOnes  = now;
    animStartSecTens  = now; animStartSecOnes  = now;

    isAnimatingHourTens = (hourTens != 0); isAnimatingHourOnes = (hourOnes != 0);
    isAnimatingMinTens  = (minTens != 0);  isAnimatingMinOnes  = (minOnes != 0);
    isAnimatingSecTens  = (secTens != 0);  isAnimatingSecOnes  = (secOnes != 0);

    initialRollTriggered = true;
  }

  if (initialRollTriggered && currentAnimDuration != normalAnimDuration) {
    if (!isAnimatingHourTens && !isAnimatingHourOnes && !isAnimatingMinTens &&
        !isAnimatingMinOnes && !isAnimatingSecTens && !isAnimatingSecOnes) {
      currentAnimDuration = normalAnimDuration;
    }
  }

  if (currentAnimDuration == normalAnimDuration) {
    if (secOnes != currentSecOnes) { lastSecOnes = currentSecOnes; currentSecOnes = secOnes; animStartSecOnes = millis(); isAnimatingSecOnes = true; }
    if (secTens != currentSecTens) { lastSecTens = currentSecTens; currentSecTens = secTens; animStartSecTens = millis(); isAnimatingSecTens = true; }
    if (minOnes != currentMinOnes) { lastMinOnes = currentMinOnes; currentMinOnes = minOnes; animStartMinOnes = millis(); isAnimatingMinOnes = true; }
    if (minTens != currentMinTens) { lastMinTens = currentMinTens; currentMinTens = minTens; animStartMinTens = millis(); isAnimatingMinTens = true; }
    if (hourOnes != currentHourOnes) { lastHourOnes = currentHourOnes; currentHourOnes = hourOnes; animStartHourOnes = millis(); isAnimatingHourOnes = true; }
    if (hourTens != currentHourTens) { lastHourTens = currentHourTens; currentHourTens = hourTens; animStartHourTens = millis(); isAnimatingHourTens = true; }
  }

  auto getProgress = [](unsigned long start, bool &animFlag, unsigned long duration) {
    if (!animFlag) return 1.0f;
    unsigned long elapsed = millis() - start;
    if (elapsed < duration) return (float)elapsed / duration;
    animFlag = false;
    return 1.0f;
  };

  float pHT = getProgress(animStartHourTens, isAnimatingHourTens, currentAnimDuration);
  float pHO = getProgress(animStartHourOnes, isAnimatingHourOnes, currentAnimDuration);
  float pMT = getProgress(animStartMinTens,  isAnimatingMinTens,  currentAnimDuration);
  float pMO = getProgress(animStartMinOnes,  isAnimatingMinOnes,  currentAnimDuration);
  float pST = getProgress(animStartSecTens,  isAnimatingSecTens,  currentAnimDuration);
  float pSO = getProgress(animStartSecOnes,  isAnimatingSecOnes,  currentAnimDuration);

  display.clearDisplay();

  display.setFont();
  display.setTextSize(1);
  display.setCursor(4, 2);
  display.print("Live WiFi Clock");
  display.setCursor(106, 2);
  display.print("24H");
  display.drawFastHLine(0, 12, 128, SSD1306_WHITE);

  display.setTextSize(2);
  int centerY = 24;

  int hTx = 16, hOx = 28, mTx = 52, mOx = 64, sTx = 88, sOx = 100;

  if (isAnimatingHourTens) drawRollingSingleDigit(String(lastHourTens)[0], String(currentHourTens)[0], hTx, centerY, pHT);
  else { display.setCursor(hTx, centerY); display.print(currentHourTens); }

  if (isAnimatingHourOnes) drawRollingSingleDigit(String(lastHourOnes)[0], String(currentHourOnes)[0], hOx, centerY, pHO);
  else { display.setCursor(hOx, centerY); display.print(currentHourOnes); }

  if (isAnimatingMinTens) drawRollingSingleDigit(String(lastMinTens)[0], String(currentMinTens)[0], mTx, centerY, pMT);
  else { display.setCursor(mTx, centerY); display.print(currentMinTens); }

  if (isAnimatingMinOnes) drawRollingSingleDigit(String(lastMinOnes)[0], String(currentMinOnes)[0], mOx, centerY, pMO);
  else { display.setCursor(mOx, centerY); display.print(currentMinOnes); }

  if (isAnimatingSecTens) drawRollingSingleDigit(String(lastSecTens)[0], String(currentSecTens)[0], sTx, centerY, pST);
  else { display.setCursor(sTx, centerY); display.print(currentSecTens); }

  if (isAnimatingSecOnes) drawRollingSingleDigit(String(lastSecOnes)[0], String(currentSecOnes)[0], sOx, centerY, pSO);
  else { display.setCursor(sOx, centerY); display.print(currentSecOnes); }

  if (seconds % 2 == 0 || !initialRollTriggered || currentAnimDuration != normalAnimDuration) {
    display.fillRect(44, 26, 2, 2, SSD1306_WHITE); display.fillRect(44, 34, 2, 2, SSD1306_WHITE);
    display.fillRect(80, 26, 2, 2, SSD1306_WHITE); display.fillRect(80, 34, 2, 2, SSD1306_WHITE);
  }

  drawChineseDate(timeinfo);

  display.display();
}

void loop() {
  drawClock();
  delay(10);
}
