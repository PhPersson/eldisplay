#pragma once
#include <Arduino.h>

extern String priceArea;
extern bool addTax;
extern float threshold;

extern float currentPrice;
extern float upcomingPrice1;
extern float upcomingPrice2;
extern int priceStepSeconds;
extern volatile bool restartRequested;