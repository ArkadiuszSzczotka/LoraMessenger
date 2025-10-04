// LoRaMessenger for ESP32-C3 with IRQ, Configurable LoRa Settings
// Author: SzczotkaSoftware

#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include "lorahandler.h"
#include "timeutil.h"
#include "webserver.h"

// ==== Pin Configuration ====
#define SCK     4
#define MISO    5
#define MOSI    6
#define SS      7
#define RST     3
#define DIO0    2

// ==== Globals ====
Preferences prefs;
LoRaHandler loraHandler;
TimeUtil timeUtil;
WebServerHandler webServer;

// Sleep configuration
uint32_t sleepMinutes = 0;
unsigned long lastActivityTime = 0;
const unsigned long ACTIVITY_TIMEOUT = 600000;

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("🚀 LoRaMessenger Starting...");
  
  // Initialize preferences
  prefs.begin("loramsg", false);
  sleepMinutes = prefs.getUInt("sleep_min", 0);
  
  // Initialize LoRa with error handling
  if (!loraHandler.begin(SCK, MISO, MOSI, SS, RST, DIO0)) {
    Serial.println("❌ LoRa initialization failed!");
    Serial.println("🔧 Check wiring: SCK=4, MISO=5, MOSI=6, SS=7, RST=3, DIO0=2");
    while (true) delay(1000);
  }
  
  // Load saved LoRa settings with validation
  LoRaSettings settings;
  settings.frequency = prefs.getFloat("lora_freq", 433.0);
  settings.spreadingFactor = prefs.getUInt("lora_sf", 12);
  settings.bandwidth = prefs.getFloat("lora_bw", 125.0);
  settings.codingRate = prefs.getUInt("lora_cr", 5);
  settings.txPower = prefs.getUInt("lora_power", 12);
  
  // Validate loaded settings
  /*settings.frequency = constrain(settings.frequency, 433.0, 434.0);
  settings.spreadingFactor = constrain(settings.spreadingFactor, 6, 12);
  settings.codingRate = constrain(settings.codingRate, 5, 8);
  settings.txPower = constrain(settings.txPower, 2, 20);
  */
  loraHandler.updateSettings(settings);
  
  // Initialize WiFi AP with better security
  if (!WiFi.softAP("LoRaMessengerSat", "12345678")) {
    Serial.println("❌ WiFi AP failed to start!");
    while (true) delay(1000);
  }
  
  IPAddress IP = WiFi.softAPIP();
  Serial.printf("📶 WiFi AP started - IP: %s\n", IP.toString().c_str());
  Serial.printf("🔗 WebUI: http://%s/\n", IP.toString().c_str());
  
  // Initialize web server
  webServer.begin(&loraHandler, &timeUtil, &prefs);
  
  // Enhanced callback with activity tracking
  loraHandler.setMessageCallback([](const String& message, int rssi, float snr, uint64_t timestamp) {
    Serial.printf("📨 Message callback triggered: %s\n", message.c_str());
    
    // Broadcast to WebSocket clients
    webServer.broadcastMessage(message, rssi, snr, timestamp);
    
    // Reset activity timer when LoRa message received
    lastActivityTime = millis();
  });
  
  lastActivityTime = millis();
  Serial.println("✅ LoRaMessenger Ready!");
  Serial.printf("💤 Sleep mode: %s\n", sleepMinutes > 0 ? 
                (String(sleepMinutes) + " minutes").c_str() : "Disabled");
}

void loop() {
  // handle() może być opcjonalne po naszych zmianach
  // Przerwania obsługują LoRa automatycznie
  //loraHandler.handle();
  
  // Handle web server (non-blocking)
  webServer.handle();
  
  // Check for activity
  if (webServer.hasActivity() || loraHandler.hasActivity()) {
    lastActivityTime = millis();
  }
  
  // Sleep management
  if (sleepMinutes > 0 && millis() - lastActivityTime > ACTIVITY_TIMEOUT) {
    Serial.printf("💤 No activity for %d seconds, going to sleep for %d minutes...\n", 
                  ACTIVITY_TIMEOUT/1000, sleepMinutes);
    
    // Inform WebSocket clients about sleep
    if (webServer.getClientCount() > 0) {
      DynamicJsonDocument sleepMsg(256);
      sleepMsg["type"] = "system";
      sleepMsg["message"] = "Device going to sleep for " + String(sleepMinutes) + " minutes";
      sleepMsg["timestamp"] = timeUtil.getCurrentTime();
      
      String sleepMsgStr;
      serializeJson(sleepMsg, sleepMsgStr);
      // Note: This would need a method in WebServerHandler to send system messages
    }
    
    // CRITICAL: Disable LoRa interrupt before deep sleep
    LoRa.onReceive(nullptr);
    delay(100); // Let any pending operations complete
    
    // Save current state
    prefs.end();
    
    // Multiple wake sources
    esp_sleep_enable_timer_wakeup(sleepMinutes * 60 * 1000000ULL);
    
    // OPCJONALNE: Wake on DIO0 (incoming LoRa message)
    // esp_sleep_enable_ext0_wakeup(GPIO_NUM_2, 1); // DIO0 = GPIO2
    
    Serial.println("💤 Entering deep sleep...");
    Serial.flush(); // Ensure message is sent
    
    // Deep sleep
    esp_deep_sleep_start();
  }
  
  // Batch settings updates
  static unsigned long lastSettingsCheck = 0;
  if (millis() - lastSettingsCheck > 1000) { // Check only every second
    uint32_t newSleepMinutes = webServer.getSleepMinutes();
    if (newSleepMinutes != sleepMinutes) {
      sleepMinutes = newSleepMinutes;
      prefs.putUInt("sleep_min", sleepMinutes);
      Serial.printf("💾 Sleep time updated: %d minutes\n", sleepMinutes);
    }
    lastSettingsCheck = millis();
  }
  
  delay(10);
  
  // Periodic status info (optional)
  static unsigned long lastStatusPrint = 0;
  if (millis() - lastStatusPrint > 60000) {
    Serial.printf("📊 Status: %d WebSocket clients, last activity: %ds ago\n", 
                  webServer.getClientCount(), 
                  (millis() - lastActivityTime) / 1000);
    lastStatusPrint = millis();
  }
  
  String msg;
  int rssi;
  float snr;
  uint64_t timestamp;
  if (loraHandler.getPendingMessage(msg, rssi, snr, timestamp)) {
    Serial.printf("📨 Message received: %s\n", msg.c_str());
    webServer.broadcastMessage(msg, rssi, snr, timestamp);
    lastActivityTime = millis();
  }
}