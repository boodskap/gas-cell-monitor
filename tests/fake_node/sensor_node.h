// Stands in for the shared sensor_node.h: settings, small files and a battery, but no radio.
#pragma once
#include <map>
#include <string>
#include <vector>

#include "Arduino.h"
#include "config.h"
#include "sensor_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);

extern uint16_t fakeBatteryMv;
inline uint16_t readBatteryMv() { return fakeBatteryMv; }
struct Settings { sensorlink::Items<sensorlink::kMaxSettings> product; };
extern Settings settings;
extern bool describeNext;
extern std::map<std::string, std::vector<uint8_t>> fakeFiles;
extern Settings fakeSaved;
inline int32_t setting(uint8_t code) { return settings.product.get(code, 0); }
inline bool saveSettings(const Settings& s) { fakeSaved = s; return true; }
inline bool readFile(const char* name, void* data, size_t size) {
  if (!fakeFiles.count(name) || fakeFiles[name].size() != size) return false;
  memcpy(data, fakeFiles[name].data(), size);
  return true;
}
inline bool writeFile(const char* name, const void* data, size_t size) {
  const uint8_t* bytes = static_cast<const uint8_t*>(data);
  fakeFiles[name] = std::vector<uint8_t>(bytes, bytes + size);
  return true;
}
inline void beginNode() { prepareSensor(); }
inline void runNode() {}
