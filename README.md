# Esp32DebugConfigHelpers

Small helpers for ESP32 projects using the Arduino framework:

- **`db(...)`**: serial debug output that you can switch on and off at runtime with `serialDebugOutput`. It does not allocate heap.
- **`dbf(__func__)`**: prints the function name, a timestamp and heap statistics. If the same function is called again, it prints only a dot. It also tracks the free-heap low watermark, even when debug output is off.
- **`resetReasonStr()`**: returns `esp_reset_reason()` as readable text.
- **`listDir(fs, "/", levels)`**: lists a directory on LittleFS, SPIFFS or SD to Serial.
- **`loadConfig()` / `saveConfig()`**: save and load a JSON configuration ([ArduinoJson](https://arduinojson.org) 7). Defaults are loaded first and then overwritten by the stored file. A firmware update can therefore add new keys and their defaults without migrating the saved file.

## Installation (PlatformIO)

```ini
lib_deps =
  https://github.com/CharlyTheBrave/lib_02_esp32_debug_config_helpers.git#v0.1.1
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
| `const char* lastFunctionCalled` | name of the last function printed by `dbf()` |

## License

MIT. See [LICENSE](LICENSE).
