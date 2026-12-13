#include "settings.h"
#include "app_state.h"
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>

static Preferences prefs;

bool isValidPriceArea(const String& area) {
  return area == "SE1" || area == "SE2" || area == "SE3" || area == "SE4";
}

void loadSettings() {
  if (!prefs.begin("elpris", true)) {
    priceArea = "SE4";
    addTax = false;
    threshold = 1.0f;
    return;
  }

  String loadedArea = prefs.getString("area", "SE4");
  bool loadedTax = prefs.getBool("tax", false);
  float loadedThresh = prefs.getFloat("thresh", 1.0f);
  prefs.end();

  priceArea = isValidPriceArea(loadedArea) ? loadedArea : "SE4";
  addTax = loadedTax;
  threshold = isfinite(loadedThresh) ? loadedThresh : 1.0f;
}

bool saveSettings(const String& area, bool tax, float thresh) {
  if (!isValidPriceArea(area) || !isfinite(thresh)) {
    return false;
  }

  if (!prefs.begin("elpris", false)) {
    return false;
  }

  const size_t areaWritten = prefs.putString("area", area);
  const size_t taxWritten = prefs.putBool("tax", tax);
  const size_t threshWritten = prefs.putFloat("thresh", thresh);
  prefs.end();

  if (areaWritten == 0 || taxWritten == 0 || threshWritten == 0) {
    return false;
  }

  priceArea = area;
  addTax = tax;
  threshold = thresh;
  return true;
}