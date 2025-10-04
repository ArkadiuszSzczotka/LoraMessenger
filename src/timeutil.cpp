#include "timeutil.h"

uint64_t TimeUtil::syncedTimestamp = 0;
uint32_t TimeUtil::syncedMillis = 0;
bool TimeUtil::timeSynced = false;

TimeUtil::TimeUtil() {
}

void TimeUtil::syncTime(uint64_t browserTimestamp) {
  syncedTimestamp = browserTimestamp;
  syncedMillis = millis();
  timeSynced = true;
  
  Serial.printf("🕐 Time synced with browser: %s\n", formatTimestamp(browserTimestamp).c_str());
}

uint64_t TimeUtil::getCurrentTime() {
  if (!timeSynced) {
    return millis(); // Fallback to millis if not synced
  }
  
  return syncedTimestamp + (millis() - syncedMillis);
}

String TimeUtil::formatTimestamp(uint64_t timestamp) {
  if (!timeSynced && timestamp < 1000000000000ULL) {
    // If timestamp is too small, it's probably millis()
    uint32_t seconds = timestamp / 1000;
    uint32_t minutes = seconds / 60;
    uint32_t hours = minutes / 60;
    return String(hours % 24) + ":" + 
           String((minutes % 60) < 10 ? "0" : "") + String(minutes % 60) + ":" +
           String((seconds % 60) < 10 ? "0" : "") + String(seconds % 60);
  }
  
  // Convert JavaScript timestamp (ms) to seconds
  time_t rawTime = timestamp / 1000;
  struct tm* timeInfo = localtime(&rawTime);
  
  char buffer[20];
  strftime(buffer, sizeof(buffer), "%H:%M:%S", timeInfo);
  
  return String(buffer);
}

void TimeUtil::resetSync() {
  timeSynced = false;
  syncedTimestamp = 0;
  syncedMillis = 0;
  Serial.println("🕐 Time sync reset");
}