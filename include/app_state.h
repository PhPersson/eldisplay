#pragma once
#include <Arduino.h>
#include <stdint.h>

enum class DisplayMode : uint8_t {
  Default = 0,
  Avg4Quarters = 1,
  StatusButton = 2,
  AvgArrow = 3,
};

enum class Language : uint8_t {
  Swedish = 0,
  English = 1,
};

extern String priceArea;
extern bool addTax;
extern float threshold;
extern DisplayMode displayMode;
extern Language language;

extern float currentPrice;
extern float upcomingPrice1;
extern float upcomingPrice2;
extern float upcomingAvg4;
extern int priceStepSeconds;
extern volatile bool restartRequested;