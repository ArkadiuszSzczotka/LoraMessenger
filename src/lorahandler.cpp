#include "lorahandler.h"
#include "timeutil.h"

LoRaHandler* LoRaHandler::instance = nullptr;

LoRaHandler::LoRaHandler() {
  instance = this;
}

// Static callback for LoRa.onReceive()
void LoRaHandler::onReceiveStatic(int packetSize) {
  if (instance) {
    instance->onReceive(packetSize);
  }
}

bool LoRaHandler::begin(int sck, int miso, int mosi, int ss, int rst, int dio0) {
  SPI.begin(sck, miso, mosi, ss);
  LoRa.setPins(ss, rst, dio0);
  
  if (!LoRa.begin(currentSettings.frequency * 1E6)) {
    return false;
  }
  
  // Configure LoRa with default settings
  LoRa.setTxPower(currentSettings.txPower);
  LoRa.setSpreadingFactor(currentSettings.spreadingFactor);
  LoRa.setSignalBandwidth(currentSettings.bandwidth * 1E3);
  LoRa.setCodingRate4(currentSettings.codingRate);
  LoRa.enableCrc();
  
  // Set up interrupt for receiving
  LoRa.onReceive(onReceiveStatic);
  LoRa.receive(); // Start listening
  
  Serial.printf("📡 LoRa initialized: %.1f MHz, SF%d, BW%.0f kHz, CR4/%d, %d dBm\n", 
                currentSettings.frequency, currentSettings.spreadingFactor, 
                currentSettings.bandwidth, currentSettings.codingRate, currentSettings.txPower);
  
  return true;
}

void LoRaHandler::handle() {
  // Nothing needed here for now
}

// Callback when a LoRa packet is received
void LoRaHandler::onReceive(int packetSize) {
  if (packetSize == 0) {
    LoRa.receive();
    return;
  }
  
  String incoming = "";
  while (LoRa.available()) {
    incoming += (char)LoRa.read();
  }
  
  lastMessage = incoming;
  lastMessageTime = millis();
  activityFlag = true;
  pendingMessage = incoming;
  pendingRssi = LoRa.packetRssi();
  pendingSnr = LoRa.packetSnr();
  pendingTimestamp = TimeUtil::getCurrentTime();
  messagePending = true;
  LoRa.receive();
}

bool LoRaHandler::getPendingMessage(String &msg, int &rssi, float &snr, uint64_t &timestamp) {
  if (!messagePending) return false;
  msg = pendingMessage;
  rssi = pendingRssi;
  snr = pendingSnr;
  timestamp = pendingTimestamp;
  messagePending = false;
  return true;
}

bool LoRaHandler::sendMessage(const String& message) {
  if (message.length() == 0) {
    Serial.println("❌ Empty message, not sending");
    return false;
  }
  
  if (message.length() > 250) {
    Serial.println("❌ Message too long (>250 chars)");
    return false;
  }
  
  Serial.printf("📤 Sending: %s\n", message.c_str());
  
  if (!LoRa.beginPacket()) {
    Serial.println("❌ Failed to begin packet");
    return false;
  }
  
  size_t bytesWritten = LoRa.print(message);
  bool success = LoRa.endPacket();
  
  if (success) {
    activityFlag = true;
    Serial.printf("✅ Message sent (%d bytes)\n", bytesWritten);
    
    // Restart receiving mode
    LoRa.receive();
  } else {
    Serial.println("❌ Failed to send message");
  }
  
  return success;
}

void LoRaHandler::updateSettings(const LoRaSettings& settings) {
  currentSettings = settings;
  
  // Disable receiving while changing settings
  LoRa.onReceive(nullptr);
  
  // Apply settings to LoRa module
  LoRa.setTxPower(settings.txPower);
  LoRa.setSpreadingFactor(settings.spreadingFactor);
  LoRa.setSignalBandwidth(settings.bandwidth * 1E3);
  LoRa.setCodingRate4(settings.codingRate);
  
  // Frequency change requires restart
  LoRa.end();
  delay(100);
  
  if (!LoRa.begin(settings.frequency * 1E6)) {
    Serial.println("❌ Failed to restart LoRa with new frequency!");
    return;
  }
  
  LoRa.setTxPower(settings.txPower);
  LoRa.setSpreadingFactor(settings.spreadingFactor);
  LoRa.setSignalBandwidth(settings.bandwidth * 1E3);
  LoRa.setCodingRate4(settings.codingRate);
  LoRa.enableCrc();
  
  // Re-enable receiving with updated settings
  LoRa.onReceive(onReceiveStatic);
  LoRa.receive();
  
  Serial.printf("⚙️ LoRa settings updated: %.1f MHz, SF%d, BW%.0f kHz, CR4/%d, %d dBm\n", 
                settings.frequency, settings.spreadingFactor, settings.bandwidth, 
                settings.codingRate, settings.txPower);
}

void LoRaHandler::setMessageCallback(std::function<void(const String&, int, float, uint64_t)> callback) {
  messageCallback = callback;
}

bool LoRaHandler::hasActivity() {
  bool activity = activityFlag;
  activityFlag = false;
  return activity;
}