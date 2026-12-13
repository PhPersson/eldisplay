#include "time_manager.h"
#include "app_state.h"
#include <time.h>

namespace {
constexpr const char* SWEDEN_TZ = "CET-1CEST,M3.5.0/2,M10.5.0/3";
}

bool setupTime() {
  configTzTime(SWEDEN_TZ, "pool.ntp.org", "time.google.com", "time.cloudflare.com");

  struct tm timeinfo{};
  for (int retries = 0; retries < 20; ++retries) {
    if (getLocalTime(&timeinfo, 500)) {
      return true;
    }
  }

  Serial.println("Failed to obtain NTP time");
  return false;
}

String datePathForOffsetDays(int offsetDays) {
  struct tm timeinfo{};
  if (!getLocalTime(&timeinfo, 1000)) {
    return "";
  }

  if (offsetDays != 0) {
    timeinfo.tm_hour = 12;
    timeinfo.tm_min = 0;
    timeinfo.tm_sec = 0;
    timeinfo.tm_mday += offsetDays;
    timeinfo.tm_isdst = -1;
    if (mktime(&timeinfo) == static_cast<time_t>(-1)) {
      return "";
    }
  }

  char buf[64];
  strftime(buf, sizeof(buf), "/api/v1/prices/%Y/%m-%d_", &timeinfo);
  return String(buf) + priceArea + ".json?unit=kr";
}

String todayPath() {
  return datePathForOffsetDays(0);
}