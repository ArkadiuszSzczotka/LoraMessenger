#ifndef LORAHANDLER_H
#define LORAHANDLER_H

#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>
#include <functional>

struct LoRaSettings {
  float frequency = 433.0;      // MHz
  uint8_t spreadingFactor = 12; // 6-12
  float bandwidth = 125.0;      // kHz
  uint8_t codingRate = 8;       // 5-8
  uint8_t txPower = 17;         // 2-17 dBm
};

class LoRaHandler {
private:
  String lastMessage = "";
  unsigned long lastMessageTime = 0;
  bool activityFlag = false;
  LoRaSettings currentSettings;
  
  std::function<void(const String&, int, float, uint64_t)> messageCallback;
  
  static LoRaHandler* instance;
  static void onReceiveStatic(int packetSize);
  
  volatile bool messagePending = false;
  String pendingMessage;
  int pendingRssi;
  float pendingSnr;
  uint64_t pendingTimestamp;
  
public:
  LoRaHandler();
  bool begin(int sck, int miso, int mosi, int ss, int rst, int dio0);
  void handle();
  bool sendMessage(const String& message);
  void updateSettings(const LoRaSettings& settings);
  LoRaSettings getSettings() const { return currentSettings; }
  void setMessageCallback(std::function<void(const String&, int, float, uint64_t)> callback);
  bool hasActivity();
  void onReceive(int packetSize);
  bool getPendingMessage(String &msg, int &rssi, float &snr, uint64_t &timestamp);
};

#endif