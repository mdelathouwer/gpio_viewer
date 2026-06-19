#ifndef WIFI_H_MOCK
#define WIFI_H_MOCK
#define WiFi_h

#include "Arduino.h"

class IPAddressMock {
public:
    String toString() const { return String("192.168.1.100"); }
    operator const char*() const { return "192.168.1.100"; }
};

class WiFiMock {
public:
    void begin(const char* ssid, const char* password) { (void)ssid; (void)password; _status = WL_CONNECTED; }
    int status() { return _status; }
    wifi_mode_t getMode() { return WIFI_STA; }
    IPAddressMock localIP() { return IPAddressMock(); }

    void setStatus(int s) { _status = s; }

private:
    int _status = WL_CONNECTED;
};

static WiFiMock WiFi;

#endif // WIFI_H_MOCK
