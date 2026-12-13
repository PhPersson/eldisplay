#pragma once
#include <Arduino.h>

bool isValidPriceArea(const String& area);
void loadSettings();
bool saveSettings(const String& area, bool tax, float thresh);