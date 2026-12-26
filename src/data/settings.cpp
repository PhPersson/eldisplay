#include "settings.h"
#include "app_state.h"
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>

static Preferences prefs;

bool isValidPriceArea(const String& area) {
  return area == "SE1" || area == "SE2" || area == "SE3" || area == "SE4";
}

bool parseDisplayMode(const String& modeStr, DisplayMode& outMode) {
  if (modeStr == "default") {
    outMode = DisplayMode::Default;
    return true;
  }
  if (modeStr == "avg4q") {
    outMode = DisplayMode::Avg4Quarters;
    return true;
  }
  if (modeStr == "button") {
    outMode = DisplayMode::StatusButton;
    return true;
  }
  if (modeStr == "arrow") {
    outMode = DisplayMode::AvgArrow;
    return true;
  }
  return false;
}

const char* displayModeToString(DisplayMode mode) {
  switch (mode) {
    case DisplayMode::Avg4Quarters:
      return "avg4q";
    case DisplayMode::StatusButton:
      return "button";
    case DisplayMode::AvgArrow:
      return "arrow";
    case DisplayMode::Default:
    default:
      return "default";
  }
}

bool parseLanguage(const String& langStr, Language& outLang) {
  if (langStr == "sv") {
    outLang = Language::Swedish;
    return true;
  }
  if (langStr == "en") {
    outLang = Language::English;
    return true;
  }
  return false;
}

const char* languageToString(Language lang) {
  return (lang == Language::English) ? "en" : "sv";
}

bool parseDisplayOrientation(const String& orientStr, DisplayOrientation& outOrient) {
  if (orientStr == "0") {
    outOrient = DisplayOrientation::Deg0;
    return true;
  }
  if (orientStr == "90") {
    outOrient = DisplayOrientation::Deg90;
    return true;
  }
  if (orientStr == "180") {
    outOrient = DisplayOrientation::Deg180;
    return true;
  }
  if (orientStr == "270") {
    outOrient = DisplayOrientation::Deg270;
    return true;
  }
  return false;
}

const char* displayOrientationToString(DisplayOrientation orient) {
  switch (orient) {
    case DisplayOrientation::Deg90:
      return "90";
    case DisplayOrientation::Deg180:
      return "180";
    case DisplayOrientation::Deg270:
      return "270";
    case DisplayOrientation::Deg0:
    default:
      return "0";
  }
}

void loadSettings() {
  if (!prefs.begin("elpris", true)) {
    priceArea = "SE4";
    addTax = false;
    threshold = 1.0f;
    displayMode = DisplayMode::Default;
    language = Language::Swedish;
    displayOrientation = DisplayOrientation::Deg0;
    return;
  }

  String loadedArea = prefs.getString("area", "SE4");
  bool loadedTax = prefs.getBool("tax", false);
  float loadedThresh = prefs.getFloat("thresh", 1.0f);
  uint8_t loadedMode = prefs.getUChar("mode", static_cast<uint8_t>(DisplayMode::Default));
  uint8_t loadedLang = prefs.getUChar("lang", static_cast<uint8_t>(Language::Swedish));
  uint8_t loadedOrient = prefs.getUChar("orient", static_cast<uint8_t>(DisplayOrientation::Deg0));
  prefs.end();

  priceArea = isValidPriceArea(loadedArea) ? loadedArea : "SE4";
  addTax = loadedTax;
  threshold = isfinite(loadedThresh) ? loadedThresh : 1.0f;
  displayMode = (loadedMode <= static_cast<uint8_t>(DisplayMode::AvgArrow))
    ? static_cast<DisplayMode>(loadedMode)
    : DisplayMode::Default;
  language = (loadedLang <= static_cast<uint8_t>(Language::English))
    ? static_cast<Language>(loadedLang)
    : Language::Swedish;
  displayOrientation = (loadedOrient <= static_cast<uint8_t>(DisplayOrientation::Deg270))
    ? static_cast<DisplayOrientation>(loadedOrient)
    : DisplayOrientation::Deg0;
}

bool saveSettings(
  const String& area,
  bool tax,
  float thresh,
  DisplayMode mode,
  Language lang,
  DisplayOrientation orient
) {
  if (!isValidPriceArea(area) || !isfinite(thresh)) {
    return false;
  }

  if (!prefs.begin("elpris", false)) {
    return false;
  }

  const size_t areaWritten = prefs.putString("area", area);
  const size_t taxWritten = prefs.putBool("tax", tax);
  const size_t threshWritten = prefs.putFloat("thresh", thresh);
  const size_t modeWritten = prefs.putUChar("mode", static_cast<uint8_t>(mode));
  const size_t langWritten = prefs.putUChar("lang", static_cast<uint8_t>(lang));
  const size_t orientWritten = prefs.putUChar("orient", static_cast<uint8_t>(orient));
  prefs.end();

  if (areaWritten == 0 || taxWritten == 0 || threshWritten == 0 || modeWritten == 0 || langWritten == 0 || orientWritten == 0) {
    return false;
  }

  priceArea = area;
  addTax = tax;
  threshold = thresh;
  displayMode = mode;
  language = lang;
  displayOrientation = orient;
  return true;
}