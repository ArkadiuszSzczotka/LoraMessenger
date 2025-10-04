#ifndef TIMEUTIL_H
#define TIMEUTIL_H

#include <Arduino.h>

class TimeUtil {
private:
  static uint64_t syncedTimestamp;
  static uint32_t syncedMillis;
  static bool timeSynced;
  
public:
  TimeUtil();
  static void syncTime(uint64_t browserTimestamp);
  static uint64_t getCurrentTime();
  static String formatTimestamp(uint64_t timestamp);
  static bool isTimeSynced() { return timeSynced; }
  static void resetSync();
};

#endif