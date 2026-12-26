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

bool isEnglish() {
  return language == Language::English;
}

void formatStepLabel(int stepSeconds, int multiplier, char* buf, size_t bufSize) {
  const int totalMinutes = (stepSeconds * multiplier) / 60;
  if (totalMinutes >= 60 && totalMinutes % 60 == 0) {
    snprintf(buf, bufSize, isEnglish() ? "%d h" : "%d tim", totalMinutes / 60);
  } else {
    snprintf(buf, bufSize, "%d min", totalMinutes);
  }
}

#if defined(BOARD_ESP32_GC9A01_ROUND)
constexpr uint8_t BASE_ROTATION = 0;
#elif defined(BOARD_ESP32_LCD2_ST7789)
constexpr uint8_t BASE_ROTATION = 1;
#elif defined(BOARD_ESP32_CYD)
constexpr uint8_t BASE_ROTATION = 6;
#endif

uint8_t resolvedRotation(DisplayOrientation orientation) {
  const uint8_t step = static_cast<uint8_t>(orientation) & 3;
  // Preserve bit 2 (hardware mirror flag) while stepping the 90-degree rotation.
  return (BASE_ROTATION & 4) | (((BASE_ROTATION & 3) + step) & 3);
}

void drawPriceRow(const char* label, float price, float thresh, int y) {
  char line[32];
  if (isfinite(price)) {
    snprintf(line, sizeof(line), "%s: %.2f SEK", label, price);
  } else {
    snprintf(line, sizeof(line), "%s: --", label);
  }

  const int maxWidth = lcd.width() - 12;
  lcd.setFont(&fonts::Font4);
  if (lcd.textWidth(line) > maxWidth) {
    lcd.setFont(&fonts::Font2);
  }

  lcd.setTextColor(priceColor(price, thresh), TFT_BLACK);
  lcd.drawString(line, lcd.width() / 2, y);
}

}  // namespace

void setupDisplay() {
  lcd.init();
  lcd.setRotation(resolvedRotation(displayOrientation));
#if defined(BOARD_ESP32_CYD)
  lcd.invertDisplay(true);
#endif
  lcd.setBrightness(180);
}

void drawHeader(const String &text, uint16_t color) {
  lcd.setTextSize(1);
  lcd.setTextColor(color, TFT_BLACK);
  lcd.setTextDatum(TC_DATUM);

#if defined(BOARD_ESP32_GC9A01_ROUND)
  const int maxHeaderWidth = lcd.width() - 96;
  const int headerY = 26;
#else
  const int maxHeaderWidth = lcd.width() - 24;
  const int headerY = 22;
#endif

  lcd.setFont(&fonts::Font4);
  if (lcd.textWidth(text) > maxHeaderWidth) {
    lcd.setFont(&fonts::Font2);
  }

  lcd.drawString(text, lcd.width() / 2, headerY);
  lcd.setTextDatum(TL_DATUM);
}

uint16_t priceColor(float price, float thresholdValue) {
  if (!isfinite(price)) {
    return TFT_LIGHTGREY;
  }
  return price > thresholdValue ? TFT_RED : TFT_GREEN;
}

static void drawCenteredPriceWithHeader(const String& header, float price, float thresholdValue) {
  lcd.fillScreen(TFT_BLACK);
  drawHeader(header, TFT_WHITE);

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

static void drawGraphicFooterPrice(float price, uint16_t color, int y) {
  char line[24];
  if (isfinite(price)) {
    snprintf(line, sizeof(line), "%.2f SEK", price);
  } else {
    snprintf(line, sizeof(line), "--");
  }

  lcd.setFont(&fonts::Font4);
  lcd.setTextSize(1);
  lcd.setTextColor(color, TFT_BLACK);
  lcd.setTextDatum(middle_center);
  lcd.drawString(line, lcd.width() / 2, y);
  lcd.setTextDatum(top_left);
}

void drawCenteredPrice(float price, float thresholdValue) {
  drawCenteredPriceWithHeader(isEnglish() ? "Price" : "Elpriset", price, thresholdValue);
}

void drawAverage4Price(float avgPrice, float thresholdValue) {
  drawCenteredPriceWithHeader(isEnglish() ? "Avg 4 quarters" : "Snitt 4 kvartar", avgPrice, thresholdValue);
}

void drawStatusButton(float price, float thresholdValue) {
  lcd.fillScreen(TFT_BLACK);

  const uint16_t color = priceColor(price, thresholdValue);
  const int cx = lcd.width() / 2;
  const int cy = (lcd.height() / 2) - 22;
  const int radius = 52;

  lcd.fillCircle(cx, cy, radius, color);
  lcd.drawCircle(cx, cy, radius + 1, TFT_DARKGREY);

  drawGraphicFooterPrice(price, color, cy + radius + 26);
}

void drawAverageArrow(float avgPrice, float thresholdValue) {
  lcd.fillScreen(TFT_BLACK);

  const uint16_t color = priceColor(avgPrice, thresholdValue);
  const bool pointUp = isfinite(avgPrice) && (avgPrice > thresholdValue);
  const int cx = lcd.width() / 2;
  const int cy = (lcd.height() / 2) - 22;

  if (pointUp) {
    lcd.fillTriangle(cx, cy - 52, cx - 44, cy - 4, cx + 44, cy - 4, color);
    lcd.fillRect(cx - 18, cy - 6, 36, 58, color);
  } else {
    lcd.fillRect(cx - 18, cy - 52, 36, 58, color);
    lcd.fillTriangle(cx - 44, cy + 4, cx + 44, cy + 4, cx, cy + 52, color);
  }

  drawGraphicFooterPrice(avgPrice, color, cy + 52 + 26);
}

void drawCenteredMessage(const String& text) {
  drawStatusMessage(text, TFT_WHITE);
}

void drawConnectedMessage(const String& text) {
  drawStatusMessage(text, TFT_GREEN);
}

void displayConnectionFailedMessage() {
  drawStatusMessage(
    isEnglish() ? "Connect to AP Eldisplay" : "Anslut till AP Eldisplay",
    TFT_RED
  );
}

void drawUpcomingPrices(
  float currPrice,
  float nextPrice1,
  float nextPrice2,
  float thresholdValue
) {
  lcd.fillScreen(TFT_BLACK);
  drawHeader(isEnglish() ? "Price" : "Elpriset", TFT_WHITE);

  lcd.setFont(&fonts::Font4);
  lcd.setTextSize(1);
  lcd.setTextDatum(middle_center);

  char label1[16];
  char label2[16];
  formatStepLabel(priceStepSeconds, 1, label1, sizeof(label1));
  formatStepLabel(priceStepSeconds, 2, label2, sizeof(label2));

  const int centerY = (lcd.height() / 2) + 5;
  const int rowStep = 45;
  drawPriceRow(isEnglish() ? "Now" : "Nu", currPrice, thresholdValue, centerY - rowStep);
  drawPriceRow(label1, nextPrice1, thresholdValue, centerY);
  drawPriceRow(label2, nextPrice2, thresholdValue, centerY + rowStep);

  lcd.setTextDatum(top_left);
}