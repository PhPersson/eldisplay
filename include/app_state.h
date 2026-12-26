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

enum class DisplayOrientation : uint8_t {
  Deg0 = 0,
  Deg90 = 1,
  Deg180 = 2,
  Deg270 = 3,
};

extern String priceArea;
extern bool addTax;
extern float threshold;
extern DisplayMode displayMode;
extern Language language;
extern DisplayOrientation displayOrientation;

extern float currentPrice;
extern float upcomingPrice1;
extern float upcomingPrice2;
extern float upcomingAvg4;
extern int priceStepSeconds;
extern volatile bool restartRequested;