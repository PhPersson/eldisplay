#include "price_service.h"
#include "app_state.h"
#include "time_manager.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <time.h>

static WiFiClientSecure client;

namespace {

bool isValidPrice(float price) {
  return isfinite(price) && price > -100.0f && price < 1000.0f;
}

bool parseTwoDigits(const char* p, int& outValue) {
  if (!isdigit(static_cast<unsigned char>(p[0])) ||
      !isdigit(static_cast<unsigned char>(p[1]))) {
    return false;
  }
  outValue = (p[0] - '0') * 10 + (p[1] - '0');
  return true;
}

bool parseFourDigits(const char* p, int& outValue) {
  int high = 0;
  int low = 0;
  if (!parseTwoDigits(p, high) || !parseTwoDigits(p + 2, low)) {
    return false;
  }
  outValue = high * 100 + low;
  return true;
}

int64_t daysFromCivil(int year, int month, int day) {
  const int64_t y = year - (month <= 2 ? 1 : 0);
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const uint64_t yoe = static_cast<uint64_t>(y - era * 400);
  const uint64_t m = static_cast<uint64_t>(month);
  const uint64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + static_cast<uint64_t>(day) - 1;
  const uint64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + static_cast<int64_t>(doe) - 719468;
}

bool parseT0ToEpochUtc(const char* t0, time_t& outEpochUtc) {
  if (t0 == nullptr) {
    return false;
  }

  const size_t len = strlen(t0);
  if (len < 19 ||
      t0[4] != '-' ||
      t0[7] != '-' ||
      t0[10] != 'T' ||
      t0[13] != ':' ||
      t0[16] != ':') {
    return false;
  }

  int year = 0;
  int month = 0;
  int day = 0;
  int hour = 0;
  int minute = 0;
  int second = 0;

  if (!parseFourDigits(t0, year) ||
      !parseTwoDigits(t0 + 5, month) ||
      !parseTwoDigits(t0 + 8, day) ||
      !parseTwoDigits(t0 + 11, hour) ||
      !parseTwoDigits(t0 + 14, minute) ||
      !parseTwoDigits(t0 + 17, second)) {
    return false;
  }

  if (year < 2020 ||
      month < 1 || month > 12 ||
      day < 1 || day > 31 ||
      hour < 0 || hour > 23 ||
      minute < 0 || minute > 59 ||
      second < 0 || second > 59) {
    return false;
  }

  int offsetMinutes = 0;
  if (len >= 25 && (t0[19] == '+' || t0[19] == '-') && t0[22] == ':') {
    int offsetHours = 0;
    int offsetMins = 0;
    if (!parseTwoDigits(t0 + 20, offsetHours) ||
        !parseTwoDigits(t0 + 23, offsetMins) ||
        offsetHours > 23 ||
        offsetMins > 59) {
      return false;
    }
    offsetMinutes = offsetHours * 60 + offsetMins;
    if (t0[19] == '-') {
      offsetMinutes = -offsetMinutes;
    }
  } else if (len >= 20 && t0[19] != 'Z') {
    return false;
  }

  const int64_t days = daysFromCivil(year, month, day);
  const int64_t epoch =
    days * 86400LL +
    static_cast<int64_t>(hour) * 3600LL +
    static_cast<int64_t>(minute) * 60LL +
    static_cast<int64_t>(second) -
    static_cast<int64_t>(offsetMinutes) * 60LL;

  outEpochUtc = static_cast<time_t>(epoch);
  return true;
}

bool fetchPriceDocument(const String& path, JsonDocument& outDoc) {
  if (path.isEmpty()) {
    Serial.println("Price path is empty (time not ready)");
    return false;
  }

  HTTPClient http;
  const String url = String("https://se.elpris.eu") + path;
  Serial.printf("Fetching prices from: %s\n", url.c_str());

  client.stop();
  client.setInsecure();

  if (!http.begin(client, url)) {
    Serial.println("http.begin() failed");
    return false;
  }

  http.setReuse(false);
  http.setTimeout(15000);

  const int httpCode = http.GET();
  if (httpCode <= 0) {
    Serial.printf("HTTP error: %s\n", http.errorToString(httpCode).c_str());
    http.end();
    return false;
  }

  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("HTTP status: %d\n", httpCode);
    http.end();
    return false;
  }

  const String payload = http.getString();
  http.end();

  const DeserializationError error = deserializeJson(outDoc, payload);
  if (error) {
    Serial.printf("JSON error: %s\n", error.c_str());
    return false;
  }

  return true;
}

bool parsePricePayload(
  const JsonDocument& doc,
  int& outStepSeconds,
  time_t& outStartEpochUtc,
  JsonArrayConst& outData
) {
  outStepSeconds = doc["s"] | 0;
  if (outStepSeconds <= 0 || outStepSeconds > 3600) {
    Serial.printf("Invalid step size: %d\n", outStepSeconds);
    return false;
  }

  outData = doc["p"].as<JsonArrayConst>();
  if (outData.isNull() || outData.size() == 0) {
    Serial.println("No price data");
    return false;
  }

  const char* startTime = doc["t0"] | "";
  if (!parseT0ToEpochUtc(startTime, outStartEpochUtc)) {
    Serial.printf("Invalid t0: %s\n", startTime);
    return false;
  }

  return true;
}

bool readPriceAtEpoch(
  JsonArrayConst data,
  time_t startEpochUtc,
  int stepSeconds,
  time_t targetEpochUtc,
  float& outPrice
) {
  const int64_t elapsed = static_cast<int64_t>(targetEpochUtc) - static_cast<int64_t>(startEpochUtc);
  if (elapsed < 0) {
    return false;
  }

  const int64_t index = elapsed / stepSeconds;
  if (index < 0 || index >= static_cast<int64_t>(data.size())) {
    return false;
  }

  JsonVariantConst item = data[static_cast<size_t>(index)];
  if (item.isNull() || (!item.is<float>() && !item.is<int>())) {
    return false;
  }

  const float adjusted = applyTax(item.as<float>());
  if (!isValidPrice(adjusted)) {
    return false;
  }

  outPrice = adjusted;
  return true;
}

bool fetchPriceWindow(bool includeUpcoming) {
  struct tm nowInfo{};
  if (!getLocalTime(&nowInfo, 1000)) {
    Serial.println("No time loaded");
    return false;
  }

  time_t nowEpochUtc = 0;
  time(&nowEpochUtc);

  JsonDocument todayDoc;
  if (!fetchPriceDocument(todayPath(), todayDoc)) {
    return false;
  }

  int stepSeconds = 0;
  time_t startEpochUtc = 0;
  JsonArrayConst data;
  if (!parsePricePayload(todayDoc, stepSeconds, startEpochUtc, data)) {
    return false;
  }

  float newCurrentPrice = NAN;
  if (!readPriceAtEpoch(data, startEpochUtc, stepSeconds, nowEpochUtc, newCurrentPrice)) {
    Serial.println("Current price unavailable or out of range");
    return false;
  }

  float newUpcomingPrice1 = NAN;
  float newUpcomingPrice2 = NAN;

  if (includeUpcoming) {
    const time_t next1Epoch = nowEpochUtc + stepSeconds;
    const time_t next2Epoch = nowEpochUtc + 2 * stepSeconds;

    const bool gotNext1 = readPriceAtEpoch(data, startEpochUtc, stepSeconds, next1Epoch, newUpcomingPrice1);
    const bool gotNext2 = readPriceAtEpoch(data, startEpochUtc, stepSeconds, next2Epoch, newUpcomingPrice2);

    if (!gotNext1 || !gotNext2) {
      JsonDocument tomorrowDoc;
      int tomorrowStep = 0;
      time_t tomorrowStartUtc = 0;
      JsonArrayConst tomorrowData;

      if (fetchPriceDocument(datePathForOffsetDays(1), tomorrowDoc) &&
          parsePricePayload(tomorrowDoc, tomorrowStep, tomorrowStartUtc, tomorrowData)) {
        if (!gotNext1) {
          readPriceAtEpoch(tomorrowData, tomorrowStartUtc, tomorrowStep, next1Epoch, newUpcomingPrice1);
        }
        if (!gotNext2) {
          readPriceAtEpoch(tomorrowData, tomorrowStartUtc, tomorrowStep, next2Epoch, newUpcomingPrice2);
        }
      }
    }
  }

  Serial.printf(
    "Prices updated (step=%ds): current=%.2f, next1=%.2f, next2=%.2f\n",
    stepSeconds,
    newCurrentPrice,
    newUpcomingPrice1,
    newUpcomingPrice2
  );

  priceStepSeconds = stepSeconds;
  currentPrice = newCurrentPrice;
  if (includeUpcoming) {
    upcomingPrice1 = newUpcomingPrice1;
    upcomingPrice2 = newUpcomingPrice2;
  }

  return true;
}

} 

float applyTax(float price) {
  if (addTax) {
    price = price * 1.25f + 0.535f;
  }
  return roundf(price * 100.0f) / 100.0f;
}

bool fetchCurrentPrice() {
  return fetchPriceWindow(false);
}

bool fetchUpcomingCurrentPrices() {
  return fetchPriceWindow(true);
}