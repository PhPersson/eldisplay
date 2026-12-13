#include "wifi_manager.h"
#include "display_manager.h"
#include "app_state.h"
#include <WiFi.h>
#include <WiFiManager.h>
#include <ESPmDNS.h>

bool connectWifi() {
  WiFi.setHostname("eldisplay");
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  drawCenteredMessage("Connecting...");

  WiFiManager wifiManager;
  wifiManager.setConnectTimeout(30);
  wifiManager.setConfigPortalTimeout(180);
  wifiManager.setAPCallback([](WiFiManager *mgr) {
    displayConnectionFailedMessage();
  });

  const bool connected = wifiManager.autoConnect("Eldisplay");

  if (!connected) {
    drawCenteredMessage("WiFi failed");
    Serial.println("WiFi connection failed");
    return false;
  }

  drawConnectedMessage("WiFi: " + WiFi.SSID());
  if (!MDNS.begin("eldisplay")) {
    Serial.println("mDNS responder failed to start");
  }
  delay(2000);
  return true;
}
