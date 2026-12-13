#pragma once
#include <Arduino.h>
#include <stdint.h>
#include <LovyanGFX.hpp>

void setupDisplay();
void drawCenteredPrice(float price, float threshold);
void drawAverage4Price(float avgPrice, float threshold);
void drawStatusButton(float price, float threshold);
void drawAverageArrow(float avgPrice, float threshold);
void drawUpcomingPrices(float currentPrice, float upcomingPrice1, float upcomingPrice2, float threshold);
void drawCenteredMessage(const String& text);
void drawConnectedMessage(const String& text);
uint16_t priceColor(float price, float threshold);
void drawHeader(const String &text, uint16_t color = TFT_WHITE);

void displayConnectionFailedMessage();