#include "display_manager.h"
#include "app_state.h"
#include <math.h>

#if defined(BOARD_ESP32_GC9A01_ROUND)
#include "LGFX_ESP32_GC9A01.hpp"
static LGFX_ESP32_GC9A01 lcd;
#elif defined(BOARD_ESP32_LCD2_ST7789)
#include "LGFX_ESP32_S3_LCD_2.hpp"
static LGFX_ESP32_S3_LCD_2 lcd;
#elif defined(BOARD_ESP32_CYD)
#include "LGFX_ESP32_CYD.hpp"
static LGFX_ESP32_CYD lcd;
#endif

namespace {

void drawStatusMessage(const String& text, uint16_t color) {
  lcd.fillScreen(TFT_BLACK);
  lcd.setTextColor(color, TFT_BLACK);
  lcd.setTextSize(1);
  lcd.setTextDatum(middle_center);

  const int maxWidth = lcd.width() - 20;
  const lgfx::IFont* chosenFont = &fonts::Font4;
  lcd.setFont(chosenFont);

  if (lcd.textWidth(text) > maxWidth) {
    chosenFont = &fonts::Font2;
    lcd.setFont(chosenFont);

    if (lcd.textWidth(text) > maxWidth) {
      // Split across two lines near the middle space if still wider than the screen.
      const int mid = text.length() / 2;
      int splitAt = text.lastIndexOf(' ', mid);
      if (splitAt <= 0) {
        splitAt = text.indexOf(' ', mid);
      }

      if (splitAt > 0) {
        const String line1 = text.substring(0, splitAt);
        const String line2 = text.substring(splitAt + 1);
        const int lineHeight = lcd.fontHeight() + 4;
        const int cx = lcd.width() / 2;
        const int cy = lcd.height() / 2;
        lcd.drawString(line1, cx, cy - lineHeight / 2);
        lcd.drawString(line2, cx, cy + lineHeight / 2);
        lcd.setTextDatum(top_left);
        return;
      }

      lcd.setFont(&fonts::Font0);
    }
  }

  lcd.drawString(text, lcd.width() / 2, lcd.height() / 2);
  lcd.setTextDatum(top_left);
}

void formatStepLabel(int stepSeconds, int multiplier, char* buf, size_t bufSize) {
  const int totalMinutes = (stepSeconds * multiplier) / 60;
  if (totalMinutes >= 60 && totalMinutes % 60 == 0) {
    snprintf(buf, bufSize, "%d h", totalMinutes / 60);
  } else {
    snprintf(buf, bufSize, "%d min", totalMinutes);
  }
}

void drawPriceRow(const char* label, float price, float thresh, int y) {
  char line[32];
  if (isfinite(price)) {
    snprintf(line, sizeof(line), "%s: %.2f SEK", label, price);
  } else {
    snprintf(line, sizeof(line), "%s: --", label);
  }

  lcd.setTextColor(priceColor(price, thresh), TFT_BLACK);
  lcd.drawString(line, lcd.width() / 2, y);
}

}  // namespace

void setupDisplay() {
  lcd.init();
#if defined(BOARD_ESP32_GC9A01_ROUND)
  lcd.setRotation(0);
#elif defined(BOARD_ESP32_LCD2_ST7789)
  lcd.setRotation(1);
#elif defined(BOARD_ESP32_CYD)
  lcd.setRotation(6);
  lcd.invertDisplay(true);
#endif
  lcd.setBrightness(180);
}

void drawHeader(const String &text, uint16_t color) {
  lcd.setFont(&fonts::Font4);
  lcd.setTextSize(1);
  lcd.setTextColor(color, TFT_BLACK);
  lcd.setTextDatum(TC_DATUM);
  const int headerY = 22;
  lcd.drawString(text, lcd.width() / 2, headerY);
  lcd.setTextDatum(TL_DATUM);
}

uint16_t priceColor(float price, float thresholdValue) {
  if (!isfinite(price)) {
    return TFT_LIGHTGREY;
  }
  return price > thresholdValue ? TFT_RED : TFT_GREEN;
}

void drawCenteredPrice(float price, float thresholdValue) {
  lcd.fillScreen(TFT_BLACK);
  drawHeader("Elpriset", TFT_WHITE);

  const String text = isfinite(price) ? String(price, 2) : String("--");
  const int maxWidth = lcd.width() - 24;
  const lgfx::IFont* candidateFonts[] = {
    &fonts::Font8,
    &fonts::Font7,
    &fonts::Font6,
    &fonts::Font4
  };

  lcd.setTextSize(1);
  if (isfinite(price)) {
    for (const lgfx::IFont* font : candidateFonts) {
      lcd.setFont(font);
      if (lcd.textWidth(text) <= maxWidth) {
        break;
      }
    }
  } else {
    lcd.setFont(&fonts::Font4);
  }

  lcd.setTextColor(priceColor(price, thresholdValue), TFT_BLACK);
  lcd.setTextDatum(middle_center);
  lcd.drawString(text, lcd.width() / 2, (lcd.height() / 2) + 12);
  lcd.setTextDatum(top_left);
}

void drawCenteredMessage(const String& text) {
  drawStatusMessage(text, TFT_WHITE);
}

void drawConnectedMessage(const String& text) {
  drawStatusMessage(text, TFT_GREEN);
}

void displayConnectionFailedMessage() {
  drawStatusMessage("Connect to AP Eldisplay", TFT_RED);
}

void drawUpcomingPrices(
  float currPrice,
  float nextPrice1,
  float nextPrice2,
  float thresholdValue
) {
  lcd.fillScreen(TFT_BLACK);
  drawHeader("Elpriset", TFT_WHITE);

  lcd.setFont(&fonts::Font4);
  lcd.setTextSize(1);
  lcd.setTextDatum(middle_center);

  char label1[16];
  char label2[16];
  formatStepLabel(priceStepSeconds, 1, label1, sizeof(label1));
  formatStepLabel(priceStepSeconds, 2, label2, sizeof(label2));

  drawPriceRow("Nu", currPrice, thresholdValue, 80);
  drawPriceRow(label1, nextPrice1, thresholdValue, 125);
  drawPriceRow(label2, nextPrice2, thresholdValue, 170);

  lcd.setTextDatum(top_left);
}