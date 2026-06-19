#ifndef ESPASYNCWEBSERVER_H_MOCK
#define ESPASYNCWEBSERVER_H_MOCK
#define _ESPAsyncWebServer_H_

#include "Arduino.h"
#include <functional>
#include <string>
#include <vector>

class AsyncWebServerRequest {
public:
    void send(int code, const char* contentType, const String& content) {
        lastCode = code;
        lastContentType = contentType;
        lastContent = content;
    }
    void send_P(int code, const char* contentType, const char* content) {
        lastCode = code;
        lastContentType = contentType;
        lastContent = String(content);
    }

    int lastCode = 0;
    std::string lastContentType;
    String lastContent;
};

class AsyncEventSourceClient {};

class AsyncEventSource {
public:
    AsyncEventSource(const char* url) : _url(url) {}

    void onConnect(std::function<void(AsyncEventSourceClient*)> fn) { _onConnect = fn; }
    void send(const char* message, const char* event, unsigned long id) {
        lastMessage = message;
        lastEvent = event;
        sendCount++;
    }

    std::string lastMessage;
    std::string lastEvent;
    int sendCount = 0;

private:
    std::string _url;
    std::function<void(AsyncEventSourceClient*)> _onConnect;
};

class DefaultHeadersMock {
public:
    static DefaultHeadersMock& Instance() {
        static DefaultHeadersMock instance;
        return instance;
    }
    void addHeader(const char* name, const char* value) { (void)name; (void)value; }
};

#define DefaultHeaders DefaultHeadersMock

typedef std::function<void(AsyncWebServerRequest*)> ArRequestHandlerFunction;

class AsyncWebServer {
public:
    AsyncWebServer(uint16_t port) : _port(port) {}

    void on(const char* uri, ArRequestHandlerFunction handler) {
        (void)uri; (void)handler;
    }
    void on(const char* uri, int method, ArRequestHandlerFunction handler) {
        (void)uri; (void)method; (void)handler;
    }
    void addHandler(AsyncEventSource* handler) { (void)handler; }
    void begin() {}
    void end() {}

private:
    uint16_t _port;
};

#define HTTP_GET 1

#endif // ESPASYNCWEBSERVER_H_MOCK
