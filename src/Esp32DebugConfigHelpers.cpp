#include "Esp32DebugConfigHelpers.h"

#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <esp_system.h>   // esp_reset_reason()
#include <esp_idf_version.h>
#include <inttypes.h>     // PRIu32
#include <freertos/FreeRTOS.h>
#include <freertos/task.h> // uxTaskGetStackHighWaterMark(), pcTaskGetName()

// ===================== Debug state =====================

int serialDebugOutput = 0;
int freeHeapLow = INT32_MAX;
long long int freeHeapLowTimeStamp = 0;
const char* freeHeapLowFunction = "";
const char* lastFunctionCalled = nullptr;

// ===================== Debug output =====================

void db(const char* msg) {
  if (!serialDebugOutput) return;
  Serial.println();
  Serial.print("      ");
  Serial.print(msg);
}

void db(const char* label, const char* value) {
  if (!serialDebugOutput) return;
  Serial.println();
  Serial.print("      ");
  Serial.print(label);
  Serial.print(value);
}

void db(const char* label, int value) {
  if (!serialDebugOutput) return;
  Serial.println();
  Serial.printf("      %s%d", label, value);
}

void db(const char* label, float value, int decimals) {
  if (!serialDebugOutput) return;
  Serial.println();
  Serial.print("      ");
  Serial.print(label);
  Serial.print(value, decimals);
}

void db(const char* label, const String& value) {
  if (!serialDebugOutput) return;
  Serial.println();
  Serial.print("      ");
  Serial.print(label);
  Serial.print(value);
}

void dbf(const char* functionName) {
  uint32_t freeHeap = heap_caps_get_free_size(MALLOC_CAP_8BIT);

  if ((int)freeHeap < freeHeapLow) {
    freeHeapLow = (int)freeHeap;
    freeHeapLowTimeStamp = esp_timer_get_time();
    freeHeapLowFunction = functionName;   // callers pass __func__ / literals: static storage
  }

  if (!serialDebugOutput) return;

  if (lastFunctionCalled && strcmp(lastFunctionCalled, functionName) == 0) { Serial.print("."); return; }

  Serial.println();
  // PRIu32 for uint32_t: it is unsigned int up to ESP-IDF 4.x but unsigned long from ESP-IDF 5.x.
  // On ESP-IDF, uxTaskGetStackHighWaterMark() returns bytes (StackType_t is uint8_t), i.e. the
  // minimum free stack of the calling task since it started.
  // Fixed column widths so consecutive lines line up; longer function names are not truncated,
  // they only shift the rest of that one line.
  Serial.printf(
    "-> %-40s | us=%12lld | free=%6" PRIu32 " | low=%6d | min=%6u | largest=%6u | %-10s stack=%5u",
    functionName,
    (long long)esp_timer_get_time(),
    freeHeap,
    freeHeapLow,
    (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT),
    (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
    pcTaskGetName(NULL),
    (unsigned)uxTaskGetStackHighWaterMark(NULL)
  );

  lastFunctionCalled = functionName;
}

// ===================== System info =====================

const char* resetReasonStr() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:   return "power-on";
    case ESP_RST_EXT:       return "external reset pin";
    case ESP_RST_SW:        return "software reset (esp_restart)";
    case ESP_RST_PANIC:     return "panic/exception";
    case ESP_RST_INT_WDT:   return "interrupt watchdog";
    case ESP_RST_TASK_WDT:  return "task watchdog (loop() stalled)";
    case ESP_RST_WDT:       return "other watchdog";
    case ESP_RST_DEEPSLEEP: return "deep sleep wake";
    case ESP_RST_BROWNOUT:  return "brownout (power supply dip)";
    case ESP_RST_SDIO:      return "SDIO";
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 3, 0)   // added in ESP-IDF 5.x (Arduino-ESP32 3.x)
    case ESP_RST_USB:        return "USB peripheral";
    case ESP_RST_JTAG:       return "JTAG";
    case ESP_RST_EFUSE:      return "efuse error";
    case ESP_RST_PWR_GLITCH: return "power glitch";
    case ESP_RST_CPU_LOCKUP: return "CPU lockup (double exception)";
#endif
    default:                return "unknown";
  }
}

// ===================== Filesystem =====================

void listDir(fs::FS& fs, const char* dirname, uint8_t levels) {
  dbf(__func__);
  if (!serialDebugOutput) return;
  Serial.printf("\r\nListing directory: %s", dirname);

  fs::File root = fs.open(dirname);
  if (!root) {
    db("FS: failed to open directory");
    return;
  }
  if (!root.isDirectory()) {
    db("FS: not a directory");
    return;
  }

  fs::File file = root.openNextFile();
  while (file) {
    if (file.isDirectory()) {
      db("  DIR : ", file.name());
      if (levels) { listDir(fs, file.path(), levels - 1); }
    } else {
      db("  FILE: ", String(file.name()) + "\tSIZE: " + String(file.size()));
    }
    file = root.openNextFile();
  }
}

// ===================== JSON configuration =====================

bool saveConfig(fs::FS& fs, const JsonDocument& doc, const char* path) {
  dbf(__func__);

  File file = fs.open(path, FILE_WRITE);
  if (!file) {
    db("Failed to open file for writing: ", path);
    return false;
  }
  bool ok = serializeJson(doc, file) > 0;
  file.close();
  db(ok ? "Configuration saved successfully" : "Failed to write JSON to file");
  return ok;
}

bool loadConfig(fs::FS& fs, JsonDocument& doc, const char* defaultJson, bool readFile, const char* path) {
  dbf(__func__);

  deserializeJson(doc, defaultJson);   // always start with the defaults

  if (!readFile) {
    db("Config load disabled - default config is used.");
    return false;
  }

  File file = fs.open(path, FILE_READ);
  if (!file) {
    db("Failed to open file for reading - using default config: ", path);
    return false;
  }

  JsonDocument userDoc;
  DeserializationError error = deserializeJson(userDoc, file);
  file.close();
  if (error) {
    db("Failed to read JSON file: ", error.c_str());
    return false;
  }

  for (JsonPair kv : userDoc.as<JsonObject>()) {
    doc[kv.key()] = kv.value();   // overwrite defaults
  }

  db("Configuration loaded successfully, merged with default config");
  if (serialDebugOutput) {
    Serial.println("\n---- JSON Configuration Dump ----");
    serializeJsonPretty(doc, Serial);
    Serial.println("\n---------------------------------");
  }
  return true;
}
