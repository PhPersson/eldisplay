#include <Arduino.h>
#include <WiFi.h>
#include "webui.h"
#include "display_manager.h"
#include "time_manager.h"
#include "app_state.h"
#include "wifi_manager.h"
#include "settings.h"
#include "price_service.h"

namespace {
constexpr unsigned long FETCH_INTERVAL_MS = 5UL * 60UL * 1000UL;
constexpr unsigned long RETRY_INTERVAL_MS = 30UL * 1000UL;
constexpr unsigned long ERROR_RESTART_DELAY_MS = 10UL * 1000UL;
constexpr int MAX_CONSECUTIVE_FAILURES = 3;

unsigned long lastFetch = 0;
unsigned long nextFetchInterval = FETCH_INTERVAL_MS;
int consecutiveFailures = 0;

bool restartPending = false;
unsigned long restartAt = 0;

void requestRestart(unsigned long delayMs = 0) {
  restartPending = true;
  restartAt = millis() + delayMs;
}

void handleRestart() {
  if (restartPending && static_cast<long>(millis() - restartAt) >= 0) {
    ESP.restart();
  }
}

bool fetchAndDrawPrices() {
#if defined(BOARD_ESP32_CYD)
  if (fetchUpcomingCurrentPrices()) {
    drawUpcomingPrices(currentPrice, upcomingPrice1, upcomingPrice2, threshold);
    return true;
  }
#else
  if (fetchCurrentPrice()) {
    drawCenteredPrice(currentPrice, threshold);
    return true;
  }
#endif
  return false;
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(500);

  setupDisplay();
  drawCenteredMessage("Starting up");
  loadSettings();
  delay(1000);

  if (!connectWifi()) {
    requestRestart(ERROR_RESTART_DELAY_MS);
    return;
  }

  setupWeb();
  setupMDNS();

  if (!setupTime()) {
    drawCenteredMessage("Time error");
    requestRestart(ERROR_RESTART_DELAY_MS);
    return;
  }

  if (!fetchAndDrawPrices()) {
    drawCenteredMessage("Error");
    requestRestart(ERROR_RESTART_DELAY_MS);
    return;
  }

  lastFetch = millis();
  nextFetchInterval = FETCH_INTERVAL_MS;
}

void loop() {
  if (restartRequested) {
    restartRequested = false;
    requestRestart(1000);
  }

  handleRestart();

  if (!restartPending) {
    const unsigned long now = millis();
    if (now - lastFetch >= nextFetchInterval) {
      if (WiFi.status() != WL_CONNECTED) {
        WiFi.reconnect();
      }

      if (fetchAndDrawPrices()) {
        consecutiveFailures = 0;
        nextFetchInterval = FETCH_INTERVAL_MS;
      } else {
        consecutiveFailures++;
        if (consecutiveFailures >= MAX_CONSECUTIVE_FAILURES) {
          drawCenteredMessage("Error");
          requestRestart(ERROR_RESTART_DELAY_MS);
        } else {
          nextFetchInterval = RETRY_INTERVAL_MS;
        }
      }

      lastFetch = millis();
    }
  }

  delay(10);
}