#include "wifi_manager.h"
#include "display_manager.h"
#include "app_state.h"
#include <WiFi.h>
#include <WiFiManager.h>
#include <ESPmDNS.h>
#include <mdns.h>

namespace {
constexpr const char* MDNS_HOSTNAME = "eldisplay";
constexpr const char* MDNS_INSTANCE = "Eldisplay";

bool mdnsStarted = false;
bool wifiEventRegistered = false;

void announceMdnsOnSta() {
  if (!mdnsStarted) {
    return;
  }
  esp_netif_t* staNetif = WiFi.STA.netif();
  if (staNetif != nullptr) {
    mdns_netif_action(
      staNetif,
      static_cast<mdns_event_actions_t>(MDNS_EVENT_ENABLE_IP4 | MDNS_EVENT_ANNOUNCE_IP4)
    );
  }
}

void onWifiEvent(WiFiEvent_t event) {
  if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
    WiFi.setSleep(false);
    announceMdnsOnSta();
  }
}
}  // namespace

bool setupMDNS() {
  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  MDNS.end();
  if (!MDNS.begin(MDNS_HOSTNAME)) {
    Serial.println("mDNS responder failed to start");
    mdnsStarted = false;
    return false;
  }

  MDNS.setInstanceName(MDNS_INSTANCE);
  if (!MDNS.addService("http", "tcp", 80)) {
    Serial.println("mDNS failed to add http service");
  }

  mdnsStarted = true;
  announceMdnsOnSta();

  Serial.printf(
    "mDNS started: http://%s.local (IP: %s)\n",
    MDNS_HOSTNAME,
    WiFi.localIP().toString().c_str()
  );
  return true;
}

bool connectWifi() {
  WiFi.setHostname(MDNS_HOSTNAME);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);

  if (!wifiEventRegistered) {
    WiFi.onEvent(onWifiEvent);
    wifiEventRegistered = true;
  }

  drawCenteredMessage((language == Language::English) ? "Connecting..." : "Ansluter...");

  WiFiManager wifiManager;
  wifiManager.setHostname(MDNS_HOSTNAME);
  wifiManager.setConnectTimeout(30);
  wifiManager.setConfigPortalTimeout(180);
  wifiManager.setAPCallback([](WiFiManager *mgr) {
    displayConnectionFailedMessage();
  });

  const bool connected = wifiManager.autoConnect("Eldisplay");

  if (!connected) {
    drawCenteredMessage((language == Language::English) ? "WiFi failed" : "WiFi misslyckades");
    Serial.println("WiFi connection failed");
    return false;
  }

  // Ensure AP mode is closed after portal provisioning and disable modem sleep
  // so multicast mDNS queries (224.0.0.251:5353) are not dropped.
  if (WiFi.getMode() != WIFI_STA) {
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
  }
  WiFi.setHostname(MDNS_HOSTNAME);
  WiFi.setSleep(false);

  drawConnectedMessage("WiFi: " + WiFi.SSID());
  delay(2000);
  return true;
}
