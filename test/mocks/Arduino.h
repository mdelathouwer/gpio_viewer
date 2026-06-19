#ifndef ARDUINO_H_MOCK
#define ARDUINO_H_MOCK

#include <cstdint>
#include <cstring>
#include <string>
#include <cstdio>

// Arduino type aliases
typedef uint8_t byte;
typedef bool boolean;

// Pin modes
#define INPUT 0x0
#define OUTPUT 0x1
#define INPUT_PULLUP 0x2

// Pin states
#define LOW 0
#define HIGH 1

// WiFi modes (mock)
typedef enum {
    WIFI_OFF = 0,
    WIFI_STA = 1,
    WIFI_AP = 2,
    WIFI_AP_STA = 3
} wifi_mode_t;

#define WL_CONNECTED 3

// Arduino String class mock
class String {
public:
    std::string _str;

    String() : _str("") {}
    String(const char* s) : _str(s ? s : "") {}
    String(const std::string& s) : _str(s) {}
    String(int val) : _str(std::to_string(val)) {}
    String(unsigned int val) : _str(std::to_string(val)) {}
    String(long val) : _str(std::to_string(val)) {}
    String(unsigned long val) : _str(std::to_string(val)) {}
    String(float val, int decimalPlaces = 2) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%.*f", decimalPlaces, val);
        _str = buf;
    }
    String(double val, int decimalPlaces = 2) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%.*f", decimalPlaces, val);
        _str = buf;
    }

    String operator+(const String& other) const {
        return String((_str + other._str).c_str());
    }
    String operator+(const char* other) const {
        return String((_str + std::string(other)).c_str());
    }
    String& operator+=(const String& other) {
        _str += other._str;
        return *this;
    }
    String& operator+=(const char* other) {
        _str += other;
        return *this;
    }

    const char* c_str() const { return _str.c_str(); }
    int length() const { return _str.length(); }

    int indexOf(const char* s) const {
        auto pos = _str.find(s);
        return pos == std::string::npos ? -1 : (int)pos;
    }
    int indexOf(const String& s) const {
        return indexOf(s.c_str());
    }

    friend String operator+(const char* lhs, const String& rhs) {
        return String((std::string(lhs) + rhs._str).c_str());
    }
};

// Millis mock
inline unsigned long millis() { return 1000; }

// Delay mock
inline void delay(unsigned long ms) { (void)ms; }

// Digital I/O mocks
static int mock_pin_states[64] = {0};

inline void pinMode(int pin, int mode) { (void)pin; (void)mode; }
inline void digitalWrite(int pin, int val) { if (pin >= 0 && pin < 64) mock_pin_states[pin] = val; }
inline int digitalRead(int pin) { return (pin >= 0 && pin < 64) ? mock_pin_states[pin] : 0; }

// Analog mocks
inline void analogWrite(int pin, int val) { (void)pin; (void)val; }
inline uint8_t analogGetChannel(int pin) { (void)pin; return 0; }

// LEDC mocks
static uint32_t mock_ledc_values[64] = {0};

inline void ledcWrite(int channel, uint32_t duty) {
    if (channel >= 0 && channel < 64) mock_ledc_values[channel] = duty;
}
inline uint32_t ledcRead(int channel) {
    return (channel >= 0 && channel < 64) ? mock_ledc_values[channel] : 0;
}
inline void ledcAttachPin(int pin, int channel) { (void)pin; (void)channel; }
inline void ledcSetup(int channel, int freq, int resolution) { (void)channel; (void)freq; (void)resolution; }

// Map function
inline long map(long x, long in_min, long in_max, long out_min, long out_max) {
    if (in_max == in_min) return out_min;
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

// ESP class mock
class ESPClass {
public:
    const char* getChipModel() { return "ESP32"; }
    int getChipRevision() { return 1; }
    int getChipCores() { return 2; }
    int getCpuFreqMHz() { return 240; }
    unsigned long getCycleCount() { return 100000; }
    uint64_t getEfuseMac() { return 0x112233445566ULL; }
    uint32_t getFlashChipSize() { return 4194304; }
    uint32_t getFlashChipSpeed() { return 80000000; }
    int getFlashChipMode() { return 0; }
    uint32_t getHeapSize() { return 327680; }
    uint32_t getMaxAllocHeap() { return 113792; }
    uint32_t getPsramSize() { return 0; }
    uint32_t getFreePsram() { return 0; }
    uint32_t getMaxAllocPsram() { return 0; }
    uint32_t getFreeHeap() { return 200000; }
    uint32_t getFreeSketchSpace() { return 1310720; }
};

static ESPClass ESP;

// PSRAM mock
inline bool psramFound() { return false; }

// Free heap mock
inline uint32_t esp_get_free_heap_size() { return 200000; }

// FlashMode type
typedef int FlashMode_t;

// Serial mock
class SerialMock {
public:
    void begin(int baud) { (void)baud; }
    void println(const char* s) { (void)s; }
    void println(int val) { (void)val; }
    void println(unsigned int val) { (void)val; }
    void println(const String& s) { (void)s; }
    void print(const char* s) { (void)s; }
    void print(int val) { (void)val; }
    void print(unsigned int val) { (void)val; }
    void print(const String& s) { (void)s; }
    template<typename T>
    void print(T val) { (void)val; }
    template<typename T>
    void println(T val) { (void)val; }
    void printf(const char* fmt, ...) { (void)fmt; }
    void setDebugOutput(bool en) { (void)en; }
};

static SerialMock Serial;

// ESP_ARDUINO_VERSION macros
#define ESP_ARDUINO_VERSION_MAJOR 2
#define ESP_ARDUINO_VERSION_MINOR 0
#define ESP_ARDUINO_VERSION_PATCH 5

// channels_resolution mock
static uint8_t channels_resolution[64] = {
    8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8
};

#endif // ARDUINO_H_MOCK
