# Esp32DebugConfigHelpers

Small helpers for ESP32 projects using the Arduino framework:

- **`db(...)`**: serial debug output that you can switch on and off at runtime with `serialDebugOutput`. It does not allocate heap.
- **`dbf(__func__)`**: prints the function name, a timestamp, heap statistics and the stack high-water mark of the calling task. If the same function is called again, it prints only a dot. It also tracks the free-heap low watermark and the function where it occurred, even when debug output is off.

  Output format (fixed column widths, so consecutive lines line up; function names longer than 40
  characters are not truncated and only shift the rest of their line):

  ```
  -> loadConfig                               | us=    16451527 | free=153180 | low=153148 | min=149668 | largest=110580 | loopTask   stack= 5124
  -> scanI2CDevices                           | us=    16529871 | free=149560 | low=149560 | min=142996 | largest=110580 | loopTask   stack= 5040
  ```

  | Field | Meaning |
  |---|---|
  | `us` | `esp_timer_get_time()`, µs since boot |
  | `free` | current free heap (8-bit capable), bytes |
  | `low` | lowest `free` seen by `dbf()` (`freeHeapLow`) |
  | `min` | lowest free heap since boot as tracked by ESP-IDF (also catches dips between `dbf()` calls) |
  | `largest` | largest free contiguous heap block, bytes |
  | `<task> stack` | name of the calling FreeRTOS task and its minimum free stack since it started, bytes |
- **`resetReasonStr()`**: returns `esp_reset_reason()` as readable text.
- **`listDir(fs, "/", levels)`**: lists a directory on LittleFS, SPIFFS or SD to Serial.
- **`loadConfig()` / `saveConfig()`**: save and load a JSON configuration ([ArduinoJson](https://arduinojson.org) 7). Defaults are loaded first and then overwritten by the stored file. A firmware update can therefore add new keys and their defaults without migrating the saved file.

## Installation (PlatformIO)

```ini
lib_deps =
  https://github.com/CharlyTheBrave/lib_02_esp32_debug_config_helpers.git#v0.1.3
```

Works with Arduino-ESP32 2.0.x (ESP-IDF 4.4) and 3.x (ESP-IDF 5.x).

## Usage

```cpp
#include <LittleFS.h>
#include <Esp32DebugConfigHelpers.h>

JsonDocument config;
const char* defaultConfigJson = R"json({ "interval": 10, "name": "device" })json";

void setup() {
  Serial.begin(115200);
  serialDebugOutput = 1;                  // turn debug output on
  dbf(__func__);
  db("Reset reason: ", resetReasonStr());

  LittleFS.begin(true);
  listDir(LittleFS, "/", 0);

  loadConfig(LittleFS, config, defaultConfigJson);   // defaults + /config.json
  db("Interval: ", config["interval"].as<int>());

  config["interval"] = 20;
  saveConfig(LittleFS, config);
}
```

## Global variables

The library defines these variables. Your project can read them and set `serialDebugOutput`:

| Variable | Meaning |
|---|---|
| `int serialDebugOutput` | 0 = no output; any other value = debug output to Serial |
| `int freeHeapLow` | lowest free heap in bytes seen by `dbf()` |
| `long long freeHeapLowTimeStamp` | `esp_timer_get_time()` value, in µs, when `freeHeapLow` was last lowered |
| `const char* freeHeapLowFunction` | function name passed to `dbf()` when `freeHeapLow` was last lowered (`""` until the first call) |
| `const char* lastFunctionCalled` | name of the last function printed by `dbf()` |

## License

MIT. See [LICENSE](LICENSE).
