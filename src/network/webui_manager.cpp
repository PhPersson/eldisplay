#include "webui.h"
#include "app_state.h"
#include "settings.h"
#include "web_not_found.h"
#include <ESPAsyncWebServer.h>
#include <math.h>
#include <stdlib.h>

AsyncWebServer server(80);

static bool parseThresholdParam(const String& raw, float& outValue) {
  String normalized = raw;
  normalized.trim();
  normalized.replace(',', '.');
  if (normalized.isEmpty()) {
    return false;
  }

  char* endPtr = nullptr;
  const float parsed = strtof(normalized.c_str(), &endPtr);
  if (endPtr == normalized.c_str() || *endPtr != '\0' || !isfinite(parsed)) {
    return false;
  }

  outValue = parsed;
  return true;
}

void setupWeb() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    String html;
    html.reserve(strlen_P(index_html) + 64);
    html = FPSTR(index_html);

    const char* areas[] = {"SE1", "SE2", "SE3", "SE4"};
    for (const char* area : areas) {
      if (priceArea == area) {
        String target = String("value=\"") + area + "\">" + area;
        String replacement = String("value=\"") + area + "\" selected>" + area;
        html.replace(target, replacement);
        break;
      }
    }

    html.replace("name=\"threshold\">", "name=\"threshold\" value=\"" + String(threshold, 2) + "\">");
    if (addTax) {
      html.replace("name=\"tax\" value=\"1\">", "name=\"tax\" value=\"1\" checked>");
    }

    request->send(200, "text/html; charset=utf-8", html);
  });

  server.on("/save", HTTP_GET, [](AsyncWebServerRequest *request) {
    const String area = request->hasParam("area") ? request->getParam("area")->value() : priceArea;
    if (!isValidPriceArea(area)) {
      request->send(400, "text/html; charset=utf-8", "<h3>Invalid price area</h3><p><a href=\"/\">Back</a></p>");
      return;
    }

    float newThreshold = threshold;
    if (request->hasParam("threshold")) {
      if (!parseThresholdParam(request->getParam("threshold")->value(), newThreshold)) {
        request->send(400, "text/html; charset=utf-8", "<h3>Invalid threshold</h3><p><a href=\"/\">Back</a></p>");
        return;
      }
    }

    const bool tax = request->hasParam("tax");

    if (!saveSettings(area, tax, newThreshold)) {
      request->send(500, "text/html; charset=utf-8", "<h3>Failed to save settings</h3><p><a href=\"/\">Back</a></p>");
      return;
    }

    request->send(200, "text/html; charset=utf-8",
      "<!DOCTYPE html><html><head><meta charset=\"UTF-8\">"
      "<meta http-equiv=\"refresh\" content=\"8;url=/\">"
      "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\"></head>"
      "<body style=\"font-family:sans-serif;text-align:center;padding:40px;\">"
      "<h3>Saved</h3><p>Restarting device...</p>"
      "<p><a href=\"/\">Back to settings</a></p></body></html>");

    restartRequested = true;
  });

  server.onNotFound([](AsyncWebServerRequest *request) {
    request->send(404, "text/html; charset=utf-8", FPSTR(not_found_html));
  });

  server.begin();
}