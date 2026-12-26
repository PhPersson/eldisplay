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
    html.reserve(strlen_P(index_html) + 96);
    html = FPSTR(index_html);

    const String activeLang = languageToString(language);
    html.replace("value=\"" + activeLang + "\">", "value=\"" + activeLang + "\" selected>");

    const char* areas[] = {"SE1", "SE2", "SE3", "SE4"};
    for (const char* area : areas) {
      if (priceArea == area) {
        String target = String("value=\"") + area + "\">";
        String replacement = String("value=\"") + area + "\" selected>";
        html.replace(target, replacement);
        break;
      }
    }

    const String activeMode = displayModeToString(displayMode);
    html.replace("value=\"" + activeMode + "\">", "value=\"" + activeMode + "\" selected>");

    const String activeOrientation = displayOrientationToString(displayOrientation);
    html.replace("value=\"" + activeOrientation + "\">", "value=\"" + activeOrientation + "\" selected>");

    html.replace("name=\"threshold\">", "name=\"threshold\" value=\"" + String(threshold, 2) + "\">");
    if (addTax) {
      html.replace("name=\"tax\" value=\"1\">", "name=\"tax\" value=\"1\" checked>");
    }

    request->send(200, "text/html; charset=utf-8", html);
  });

  server.on("/save", HTTP_GET, [](AsyncWebServerRequest *request) {
    Language newLang = language;
    if (request->hasParam("lang")) {
      if (!parseLanguage(request->getParam("lang")->value(), newLang)) {
        const bool en = (language == Language::English);
        request->send(400, "text/html; charset=utf-8",
          en ? "<h3>Invalid language</h3><p><a href=\"/\">Back</a></p>"
             : "<h3>Ogiltigt språk</h3><p><a href=\"/\">Tillbaka</a></p>");
        return;
      }
    }
    const bool en = (newLang == Language::English);

    const String area = request->hasParam("area") ? request->getParam("area")->value() : priceArea;
    if (!isValidPriceArea(area)) {
      request->send(400, "text/html; charset=utf-8",
        en ? "<h3>Invalid price area</h3><p><a href=\"/\">Back</a></p>"
           : "<h3>Ogiltigt elprisområde</h3><p><a href=\"/\">Tillbaka</a></p>");
      return;
    }

    float newThreshold = threshold;
    if (request->hasParam("threshold")) {
      if (!parseThresholdParam(request->getParam("threshold")->value(), newThreshold)) {
        request->send(400, "text/html; charset=utf-8",
          en ? "<h3>Invalid threshold</h3><p><a href=\"/\">Back</a></p>"
             : "<h3>Ogiltig prisgräns</h3><p><a href=\"/\">Tillbaka</a></p>");
        return;
      }
    }

    DisplayMode newMode = displayMode;
    if (request->hasParam("mode")) {
      if (!parseDisplayMode(request->getParam("mode")->value(), newMode)) {
        request->send(400, "text/html; charset=utf-8",
          en ? "<h3>Invalid display mode</h3><p><a href=\"/\">Back</a></p>"
             : "<h3>Ogiltigt visningsläge</h3><p><a href=\"/\">Tillbaka</a></p>");
        return;
      }
    }

    DisplayOrientation newOrientation = displayOrientation;
    if (request->hasParam("orientation")) {
      if (!parseDisplayOrientation(request->getParam("orientation")->value(), newOrientation)) {
        request->send(400, "text/html; charset=utf-8",
          en ? "<h3>Invalid screen orientation</h3><p><a href=\"/\">Back</a></p>"
             : "<h3>Ogiltig skärmorientering</h3><p><a href=\"/\">Tillbaka</a></p>");
        return;
      }
    }

    const bool tax = request->hasParam("tax");

    if (!saveSettings(area, tax, newThreshold, newMode, newLang, newOrientation)) {
      request->send(500, "text/html; charset=utf-8",
        en ? "<h3>Failed to save settings</h3><p><a href=\"/\">Back</a></p>"
           : "<h3>Kunde inte spara inställningar</h3><p><a href=\"/\">Tillbaka</a></p>");
      return;
    }

    request->send(200, "text/html; charset=utf-8",
      en ? "<!DOCTYPE html><html><head><meta charset=\"UTF-8\">"
           "<meta http-equiv=\"refresh\" content=\"8;url=/\">"
           "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\"></head>"
           "<body style=\"font-family:sans-serif;text-align:center;padding:40px;\">"
           "<h3>Saved</h3><p>Restarting device...</p>"
           "<p><a href=\"/\">Back to settings</a></p></body></html>"
         : "<!DOCTYPE html><html><head><meta charset=\"UTF-8\">"
           "<meta http-equiv=\"refresh\" content=\"8;url=/\">"
           "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\"></head>"
           "<body style=\"font-family:sans-serif;text-align:center;padding:40px;\">"
           "<h3>Sparat</h3><p>Startar om enheten...</p>"
           "<p><a href=\"/\">Tillbaka till inställningar</a></p></body></html>");

    restartRequested = true;
  });

  server.onNotFound([](AsyncWebServerRequest *request) {
    request->send(404, "text/html; charset=utf-8", FPSTR(not_found_html));
  });

  server.begin();
}