#pragma once
#include <Arduino.h>
#include "app_state.h"

bool isValidPriceArea(const String& area);
bool parseDisplayMode(const String& modeStr, DisplayMode& outMode);
const char* displayModeToString(DisplayMode mode);
bool parseLanguage(const String& langStr, Language& outLang);
const char* languageToString(Language lang);
bool parseDisplayOrientation(const String& orientStr, DisplayOrientation& outOrient);
const char* displayOrientationToString(DisplayOrientation orient);
void loadSettings();
bool saveSettings(
  const String& area,
  bool tax,
  float thresh,
  DisplayMode mode,
  Language lang,
  DisplayOrientation orient
);