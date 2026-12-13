#pragma once

extern float currentPrice;
extern float upcomingPrice1;
extern float upcomingPrice2;
extern float upcomingAvg4;

float applyTax(float price);
bool fetchCurrentPrice();
bool fetchUpcomingCurrentPrices();