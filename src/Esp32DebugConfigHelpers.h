#pragma once
/**
 * Esp32DebugConfigHelpers
 *
 * Small, reusable helpers for ESP32 Arduino projects:
 *   - lightweight serial debug output (db / dbf) that can be switched on/off at runtime
 *   - free-heap low watermark tracking (updated by every dbf() call)
 *   - human readable reset reason
 *   - filesystem directory listing
 *   - JSON configuration save/load with defaults (ArduinoJson 7)
 */

#include <Arduino.h>
#include <FS.h>
#include <ArduinoJson.h>

// ===================== Debug state (owned by this library) =====================

extern int serialDebugOutput;              // 0 = no debug output, != 0 = debug output to Serial
extern int freeHeapLow;                    // free heap low watermark in bytes (updated by dbf())
extern long long int freeHeapLowTimeStamp; // esp_timer_get_time() in us when freeHeapLow was last lowered
extern const char* freeHeapLowFunction;    // function name passed to dbf() when freeHeapLow was last lowered
extern const char* lastFunctionCalled;     // last function name printed by dbf()

// ===================== Debug output =====================
// All db() variants print nothing unless serialDebugOutput != 0 and do not allocate heap.

void db(const char* msg);                                    // plain message
void db(const char* label, const char* value);               // label + text
void db(const char* label, int value);                       // label + int
void db(const char* label, float value, int decimals = 2);   // label + float
void db(const char* label, const String& value);             // label + existing String (no copy)

/**
 * @brief Print the name of the called function with timestamp, heap statistics and the stack
 * high-water mark of the calling task (task name + minimum free stack in bytes seen so far).
 * Repeated calls of the same function print only a dot. Always updates freeHeapLow and
 * freeHeapLowFunction, even if debug output is off. Typical use: dbf(__func__);
 */
void dbf(const char* functionName);

// ===================== System info =====================

/** @brief Human readable text for esp_reset_reason(). */
const char* resetReasonStr();

// ===================== Filesystem =====================

/** @brief List files and directories (recursively up to `levels`) to Serial if debug output is on. */
void listDir(fs::FS& fs, const char* dirname, uint8_t levels);

// ===================== JSON configuration =====================

/**
 * @brief Write `doc` as JSON to `path`.
 * @return true on success
 */
bool saveConfig(fs::FS& fs, const JsonDocument& doc, const char* path = "/config.json");

/**
 * @brief Fill `doc` with `defaultJson`, then overwrite each top-level key found in the file `path`.
 * Keys missing in the file keep their default value, so new firmware defaults are picked up
 * automatically. With `readFile` = false only the defaults are loaded.
 * @return true if the file was read and merged, false if only defaults are in `doc`
 */
bool loadConfig(fs::FS& fs, JsonDocument& doc, const char* defaultJson,
                bool readFile = true, const char* path = "/config.json");
