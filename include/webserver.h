#ifndef WEBSERVER_H
#define WEBSERVER_H

#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>

// Fix for ESPAsyncWebServer 3.7.10 missing HTTP method definitions
#ifndef HTTP_GET
#define HTTP_GET     0b00000001
#define HTTP_POST    0b00000010
#define HTTP_DELETE  0b00000100
#define HTTP_PUT     0b00001000
#define HTTP_PATCH   0b00010000
#define HTTP_HEAD    0b00100000
#define HTTP_OPTIONS 0b01000000
#define HTTP_ANY     0b01111111
#endif

#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include "lorahandler.h"
#include "timeutil.h"

class WebServerHandler {
private:
  AsyncWebServer server;
  AsyncWebSocket ws;
  
  LoRaHandler* loraHandler = nullptr;
  TimeUtil* timeUtil = nullptr;
  Preferences* prefs = nullptr;
  
  bool activityFlag = false;
  uint32_t sleepMinutes = 0;
  
  static WebServerHandler* instance;
  
  void handleMessage(void *arg, uint8_t *data, size_t len);
  
  void sendCurrentSettings();
  
  static void onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
                     AwsEventType type, void *arg, uint8_t *data, size_t len);

public:
  WebServerHandler();
  void begin(LoRaHandler* lora, TimeUtil* time, Preferences* preferences);
  void handle();
  void broadcastMessage(const String& message, int rssi, float snr, uint64_t timestamp);
  void broadcastSentMessage(const String& message, bool success);
  bool hasActivity();
  uint32_t getSleepMinutes();
  uint32_t getClientCount();
};

#endif