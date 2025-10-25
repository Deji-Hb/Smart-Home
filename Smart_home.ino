#include <Arduino.h>
#include <WiFi.h>
#include "SinricPro.h"
#include "SinricProSwitch.h"

// WiFi credentials
#define WIFI_SSID     "INPUT-WIFI-SSID"    
#define WIFI_PASS     "INPUT-WIFI-PASSWORD"

// SinricPro credentials
#define APP_KEY       "INPUT-APP-KEY"
#define APP_SECRET    "INPUT-SECRET-KEY"

// Device IDs (only 3 devices now)
#define device_ID_1   "INPUT-DEVICE-ID-1"
#define device_ID_2   "INPUT-DEVICE-ID-2"
#define device_ID_3   "INPUT-DEVICE-ID-3"

// Relay pins
#define RelayPin1 23  //D23
#define RelayPin2 22  //D22
#define RelayPin3 21  //D21

// WiFi indicator LED
#define wifiLed  2    //D2

#define BAUD_RATE 9600

// --- Device config (map device IDs to relays) ---
typedef struct {
  int relayPIN;
} deviceConfig_t;

std::map<String, deviceConfig_t> devices = {
  {device_ID_1, { RelayPin1 }},
  {device_ID_2, { RelayPin2 }},
  {device_ID_3, { RelayPin3 }}
};

// --- SinricPro callback ---
bool onPowerState(String deviceId, bool &state) {
  Serial.printf("%s: %s\r\n", deviceId.c_str(), state ? "on" : "off");
  int relayPIN = devices[deviceId].relayPIN;
  digitalWrite(relayPIN, !state);   // Relays are active LOW
  return true;
}

// --- Setup WiFi ---
void setupWiFi() {
  Serial.printf("\r\n[WiFi]: Connecting");
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.printf(".");
    delay(250);
  }
  digitalWrite(wifiLed, HIGH);
  Serial.printf(" connected!\r\n[WiFi]: IP-Address is %s\r\n", WiFi.localIP().toString().c_str());
}

// --- Setup Relays ---
void setupRelays() {
  for (auto &device : devices) {
    int relayPIN = device.second.relayPIN;
    pinMode(relayPIN, OUTPUT);
    digitalWrite(relayPIN, HIGH);   // Keep relay OFF at startup
  }
}

// --- Setup SinricPro ---
void setupSinricPro() {
  for (auto &device : devices) {
    const char *deviceId = device.first.c_str();
    SinricProSwitch &mySwitch = SinricPro[deviceId];
    mySwitch.onPowerState(onPowerState);
  }

  SinricPro.begin(APP_KEY, APP_SECRET);
  SinricPro.restoreDeviceStates(true);
}

// --- Arduino Setup ---
void setup() {
  Serial.begin(BAUD_RATE);
  pinMode(wifiLed, OUTPUT);
  digitalWrite(wifiLed, LOW);

  setupRelays();
  setupWiFi();
  setupSinricPro();
}

// --- Arduino Loop ---
void loop() {
  // Reconnect WiFi if dropped
  if (WiFi.status() != WL_CONNECTED) {
    digitalWrite(wifiLed, LOW);
    setupWiFi();
  }

  SinricPro.handle();
}
