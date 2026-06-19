#ifndef _GPIOVIEWER_
#define _GPIOVIEWER_
#ifndef WEBSERVER_H
// Compatiblity with the Wifi Manager if your using it in your project
#include <WebServer.h>
#endif
#ifndef WiFi_h
#include <WiFi.h>
#endif
#ifndef _ESPAsyncWebServer_H_
#include <ESPAsyncWebServer.h>
#endif
#ifndef ASYNCTCP_H_
#include <AsyncTCP.h>
#endif
#ifndef INC_FREERTOS_H
#include <freertos/FreeRTOS.h>
#endif
#ifndef INC_TASK_H
#include <freertos/task.h>
#endif
#endif

#define Version15

#ifdef Version15
const char *release = "1.5.0-unstable, please use a stable version";
#else
const char *release = "1.0.8-unstable, please use a stable version";
#endif

#ifdef Version15
const String baseURL = "https://thelastoutpostworkshop.github.io/microcontroller_devkit/gpio_viewer_1_5/";
#else
const String baseURL = "https://thelastoutpostworkshop.github.io/microcontroller_devkit/gpio_viewer/assets/";
#endif

extern uint8_t channels_resolution[];

#define maxGPIOPins 49
#define sentIntervalIfNoActivity 1000L // If no activity for this interval, resend to show connection activity

// Global variables to capture PMW pins
const int maxChannels = 64;
int ledcChannelPin[maxChannels][2];
int ledcChannelPinCount = 0;
int ledcChannelResolution[maxChannels][2];
int ledcChannelResolutionCount = 0;

// Macro to trap values pass to ledcAttachPin since there is no ESP32 API
#define ledcAttachPin(pin, channel)                                                                                                                 \
    (ledcChannelPinCount < maxChannels ? ledcChannelPin[ledcChannelPinCount][0] = (pin), ledcChannelPin[ledcChannelPinCount++][1] = (channel) : 0), \
        ledcAttachPin((pin), (channel))

// Macro to trap values pass to ledcSetup since there is no ESP32 API
#define ledcSetup(channel, freq, resolution)                                                                                                                                                  \
    (ledcChannelResolutionCount < maxChannels ? ledcChannelResolution[ledcChannelResolutionCount][0] = (channel), ledcChannelResolution[ledcChannelResolutionCount++][1] = (resolution) : 0), \
        ledcSetup((channel), (freq), (resolution))

// Shared utility: compute max duty cycle for a given bit resolution
inline uint32_t maxDutyCycle(int resolutionBits)
{
    return (1 << resolutionBits) - 1;
}

enum pinTypes
{
    digitalPin = 0,
    PWMPin = 1,
    analogPin = 2
};

class GPIOViewer
{
public:
    GPIOViewer()
    {
    }

    ~GPIOViewer()
    {
        delete events;
        server->end();
    }

    void setPort(uint16_t port)
    {
        this->port = port;
    }

    void setSamplingInterval(unsigned long samplingInterval)
    {
        this->samplingInterval = samplingInterval;
    }

    void connectToWifi(const char *ssid, const char *password)
    {
        WiFi.begin(ssid, password);
        gpioLog("Connecting to WiFi...");
        while (WiFi.status() != WL_CONNECTED)
        {
            delay(500);
            Serial.print(".");
        }
        gpioLog("Connected to WiFi");
    }

    void begin()
    {
        Serial.setDebugOutput(false);
        gpioLog("Release %s", release);
#if defined(ESP_ARDUINO_VERSION_MAJOR) && defined(ESP_ARDUINO_VERSION_MINOR) && defined(ESP_ARDUINO_VERSION_PATCH)
        gpioLog("ESP32 Core Version %d.%d.%d", ESP_ARDUINO_VERSION_MAJOR, ESP_ARDUINO_VERSION_MINOR, ESP_ARDUINO_VERSION_PATCH);
        if (ESP_ARDUINO_VERSION_MAJOR < 2)
        {
            gpioLog("Your ESP32 Core Version is not supported, update your ESP32 boards to the latest version");
            return;
        }
#endif
        gpioLog("Chip Model:%s, revision:%d", ESP.getChipModel(), ESP.getChipRevision());
        if (psramFound())
        {
            psramSize = ESP.getPsramSize();
            gpioLog("PSRAM Size %s", formatBytes(psramSize).c_str());
        }
        else
        {
            gpioLog("No PSRAM");
        }

        if (checkWifiStatus())
        {
            // printPWNTraps();
            server = new AsyncWebServer(port);

            // Set CORS headers for global responses
            DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
            DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
            DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "Content-Type");

            // Initialize and set up the AsyncEventSource
            events = new AsyncEventSource("/events");
            events->onConnect([this](AsyncEventSourceClient *client)
                              { this->resetStatePins(); });

            server->addHandler(events);

            server->on("/", [this](AsyncWebServerRequest *request)
                       { request->send_P(200, "text/html", generateIndexHTML().c_str()); });

            server->on("/release", HTTP_GET, [this](AsyncWebServerRequest *request)
                       { sendMinReleaseVersion(request); });

            server->on("/free_psram", HTTP_GET, [this](AsyncWebServerRequest *request)
                       { sendFreePSRAM(request); });

            server->on("/sampling", HTTP_GET, [this](AsyncWebServerRequest *request)
                       { sendSamplingInterval(request); });
            server->on("/espinfo", HTTP_GET, [this](AsyncWebServerRequest *request)
                       { sendESPInfo(request); });

            server->begin();

            gpioLog("Web Application URL is: http://%s:%d", WiFi.localIP().toString().c_str(), port);

            // Create a task for monitoring GPIOs
            xTaskCreate(&GPIOViewer::monitorTaskStatic, "GPIO Monitor Task", 2048, this, 1, NULL);
        }
    }

    static void monitorTaskStatic(void *pvParameter)
    {
        static_cast<GPIOViewer *>(pvParameter)->monitorTask();
    }

private:
    uint32_t lastPinStates[maxGPIOPins];
    uint16_t port = 8080;
    unsigned long samplingInterval = 100;
    unsigned long lastSentWithNoActivity = millis();
    AsyncWebServer *server;
    AsyncEventSource *events;
    u_int32_t freeHeap = 0;
    u_int32_t freePSRAM = 0;
    u_int32_t psramSize = 0;
    String freeRAM = formatBytes(ESP.getFreeSketchSpace());

    // Helper: build a single-key JSON string {"key": "value"}
    String jsonKeyValue(const String &key, const String &value)
    {
        return "{\"" + key + "\": \"" + value + "\"}";
    }

    // Helper: send a JSON response
    void sendJsonResponse(AsyncWebServerRequest *request, const String &json)
    {
        request->send(200, "application/json", json);
    }

    // Helper: log with the standard GPIOViewer prefix
    void gpioLog(const char *format, ...)
    {
        char buf[256];
        va_list args;
        va_start(args, format);
        vsnprintf(buf, sizeof(buf), format, args);
        va_end(args);
        Serial.printf("GPIOViewer >> %s\n", buf);
    }

    // Helper: check a memory value against its cached copy and send an SSE event if changed
    bool checkMemoryValue(uint32_t currentValue, uint32_t &cachedValue, const char *eventName)
    {
        if (currentValue != cachedValue)
        {
            cachedValue = currentValue;
            events->send(formatBytes(cachedValue).c_str(), eventName, millis());
            return true;
        }
        return false;
    }

    void sendESPInfo(AsyncWebServerRequest *request)
    {
        const FlashMode_t flashMode = ESP.getFlashChipMode();

        String jsonResponse = "{\"chip_model\": \"" + String(ESP.getChipModel()) + "\",";
        jsonResponse += "\"cores_count\": \"" + String(ESP.getChipCores()) + "\",";
        jsonResponse += "\"chip_revision\": \"" + String(ESP.getChipRevision()) + "\",";
        jsonResponse += "\"cpu_frequency\": \"" + String(ESP.getCpuFreqMHz()) + "\",";
        jsonResponse += "\"cycle_count\": \"" + String(ESP.getCycleCount()) + "\",";
        jsonResponse += "\"mac\": \"" + String(ESP.getEfuseMac()) + "\",";
        jsonResponse += "\"flash_mode\": \"" + String(flashMode) + "\",";
        jsonResponse += "\"flash_chip_size\": \"" + String(ESP.getFlashChipSize()) + "\",";
        jsonResponse += "\"flash_chip_speed\": \"" + String(ESP.getFlashChipSpeed()) + "\",";
        jsonResponse += "\"heap_size\": \"" + String(ESP.getHeapSize()) + "\",";
        jsonResponse += "\"heap_max_alloc\": \"" + String(ESP.getMaxAllocHeap()) + "\",";
        jsonResponse += "\"psram_size\": \"" + String(ESP.getPsramSize()) + "\",";
        jsonResponse += "\"free_psram\": \"" + String(ESP.getFreePsram()) + "\",";
        jsonResponse += "\"psram_max_alloc\": \"" + String(ESP.getMaxAllocPsram()) + "\",";
        jsonResponse += "\"free_heap\": \"" + String(ESP.getFreeHeap()) + "\",";
        jsonResponse += "\"up_time\": \"" + String(millis()) + "\"";
        jsonResponse += '}';

        sendJsonResponse(request, jsonResponse);
    }

    void sendSamplingInterval(AsyncWebServerRequest *request)
    {
        sendJsonResponse(request, jsonKeyValue("sampling", String(samplingInterval)));
    }

    void sendMinReleaseVersion(AsyncWebServerRequest *request)
    {
        sendJsonResponse(request, jsonKeyValue("release", String(release)));
    }

    void sendFreePSRAM(AsyncWebServerRequest *request)
    {
        String value = psramFound() ? formatBytes(ESP.getFreePsram()) : "No PSRAM";
        sendJsonResponse(request, jsonKeyValue("free_psram", value));
    }
    bool checkWifiStatus(void)
    {
        if (WiFi.status() == WL_CONNECTED)
        {
            return true;
        }
        else
        {
            wifi_mode_t mode = WiFi.getMode();

            switch (mode)
            {
            case WIFI_OFF:
                gpioLog("WiFi Mode: OFF");
                break;
            case WIFI_STA:
                gpioLog("WiFi Mode: Station (STA)");
                break;
            case WIFI_AP:
                gpioLog("WiFi Mode: Access Point (AP) is not supported");
                break;
            case WIFI_AP_STA:
                gpioLog("WiFi Mode: Access Point and Station (AP_STA) is not supported");
                break;
            default:
                gpioLog("WiFi Mode: Unknown, cannot run the wep application");
            }
            gpioLog("ESP32 is not connected to WiFi.");
        }
        return false;
    }

    void printPWNTraps()
    {
        gpioLog("%d pins are PWM", ledcChannelPinCount);
        for (int i = 0; i < ledcChannelPinCount; i++)
        {
            gpioLog("Pin %d is using channel %d", ledcChannelPin[i][0], ledcChannelPin[i][1]);
        }
        gpioLog("%d channels are used", ledcChannelResolutionCount);
        for (int i = 0; i < ledcChannelResolutionCount; i++)
        {
            gpioLog("Channel %d resolution is %d bits", ledcChannelResolution[i][0], ledcChannelResolution[i][1]);
        }
    }

#ifdef Version15
    String generateIndexHTML()
    {
        String html = "<!DOCTYPE html><html lang='en'><head><meta charset='UTF-8'>";
        html += "<base href ='" + baseURL + "'>";
        html += "<link rel='icon' href='favicon.ico'><meta name='viewport' content='width=device-width, initial-scale=1.0'><title>GPIOViewer</title>";
        html += "<script type='module' crossorigin src='GPIOViewerVue.js'></script>";
        html += "<link rel='stylesheet' crossorigin href='assets/main.css'></head><body><div id='app'></div>";

        html += "<script>";
        html += "window.gpio_settings = {";
        html += "ip:'" + WiFi.localIP().toString() + "',";
        html += "port:'" + String(port) + "',";
        html += "freeSketchRam:'" + freeRAM + "'";
        html += "};";
        html += "</script>";

        html += "</body></html>";
        return html;
    }
#else
    String generateIndexHTML()
    {
        String html = "<!DOCTYPE HTML><html><head><title>ESP32 GPIO State</title>";

        html += "<base href ='" + baseURL + "'>";
        html += "<link id='defaultStyleSheet' rel='stylesheet' href=''>";
        html += "<link id='boardStyleSheet' rel='stylesheet' href=''>";
        html += "<link rel='icon' href='favicon.ico' type='image/x-icon'>";

        html += "<script src='" + String("script/webSocket.js'></script>");
        html += "<script src='" + String("script/boardSwitcher.js'></script>");
        html += "</head>";

        html += "<body><div class='grid-container'>\n";
        html += "<div id='messageBox' class='message-box hidden'></div>";

        html += "<header class='header'>";
        html += "</header>";

        // Image
        html += "<div class='image-container'>\n";
        html += "<div id='imageWrapper' class='image-wrapper'>";
        html += "<img id='boardImage' src='' alt='Board Image'>\n";

        html += "<div id='indicators'></div>";

        html += "</div></div></div>";

        // Append the script variables
        String portScript = "<script>";

        portScript += "var serverPort = " + String(port) + ";";
        html += portScript;

        String eventSource = "var source = new EventSource('http://" + WiFi.localIP().toString() + ":" + String(port) + "/events');";
        html += eventSource;

        String ip = "var ip = '" + WiFi.localIP().toString() + "';";
        html += ip;

        String sampling = "var sampling_interval = '" + String(samplingInterval) + "';";
        html += sampling;

        html += "var freeSketchSpace = '" + freeRAM + "';";
        html += "var psramSize = '" + String(psramSize) + "';";
        html += "</script>";

        html += "</body></html>";
        return html;
    }
#endif

    void resetStatePins(void)
    {
        uint32_t originalValue;
        pinTypes pintype;
        gpioLog("Connected, sampling interval is %lums", samplingInterval);

        for (int i = 0; i < maxGPIOPins; i++)
        {
            lastPinStates[i] = readGPIO(i, &originalValue, &pintype);
        }
    }

    // Check GPIO values
    bool checkGPIOValues()
    {
        uint32_t originalValue;
        pinTypes pintype;

        String jsonMessage = "{";
        bool hasChanges = false;

        for (int i = 0; i < maxGPIOPins; i++)
        {
            int currentState = readGPIO(i, &originalValue, &pintype);

            if (originalValue != lastPinStates[i])
            {
                if (hasChanges)
                {
                    jsonMessage += ", ";
                }
                jsonMessage += "\"" + String(i) + "\": {\"s\": " + currentState + ", \"v\": " + originalValue + ", \"t\": " + pintype + "}";
                lastPinStates[i] = originalValue;
                hasChanges = true;
            }
        }

        jsonMessage += "}";

        if (hasChanges)
        {
            sendGPIOStates(jsonMessage);
        }
        return hasChanges;
    }

    bool checkFreeHeap()
    {
        return checkMemoryValue(esp_get_free_heap_size(), freeHeap, "free_heap");
    }

    bool checkFreePSRAM()
    {
        if (psramFound())
        {
            return checkMemoryValue(ESP.getFreePsram(), freePSRAM, "free_psram");
        }
        return false;
    }

    // Monitor Task
    void monitorTask()
    {
        while (1)
        {
            bool changes = false;
            changes = checkGPIOValues();
            changes |= checkFreeHeap();
            changes |= checkFreePSRAM();

            if (!changes)
            {
                unsigned long delay = millis() - lastSentWithNoActivity;
                if (delay > sentIntervalIfNoActivity)
                {
                    // No activity, resending for pulse
                    events->send(formatBytes(freeHeap).c_str(), "free_heap", millis());
                    lastSentWithNoActivity = millis();
                }
            }
            else
            {
                lastSentWithNoActivity = millis();
            }
            vTaskDelay(pdMS_TO_TICKS(samplingInterval));
        }
    }

    int getLedcChannelForPin(int pin)
    {
        for (int i = 0; i < ledcChannelPinCount; i++)
        {
            if (ledcChannelPin[i][0] == pin)
            {
                return ledcChannelPin[i][1];
            }
        }
        return -1; // Pin not found, return -1 to indicate no channel is associated
    }

    int readGPIO(int gpioNum, uint32_t *originalValue, pinTypes *pintype)
    {
        int channel = getLedcChannelForPin(gpioNum);
        int value;
        if (channel != -1)
        {
            // This is a PWM Pin
            value = mapLedcReadTo8Bit(channel, originalValue);
            *pintype = PWMPin;
            return value;
        }
        uint8_t analogChannel = analogGetChannel(gpioNum);
        if (analogChannel != 0 && analogChannel != 255)
        {
            value = mapLedcReadTo8Bit(analogChannel, originalValue);
            *pintype = analogPin;
            return value;
        }
        else
        {
            // This is a digital pin
            *pintype = digitalPin;
            value = digitalRead(gpioNum);
            *originalValue = value;
            if (value == 1)
            {
                return 256;
            }
            return 0;
        }
    }

    int mapLedcReadTo8Bit(int channel, uint32_t *originalValue)
    {
        uint32_t maxDuty = maxDutyCycle(channels_resolution[channel]);
        *originalValue = ledcRead(channel);
        return map(*originalValue, 0, maxDuty, 0, 255);
    }

    void sendGPIOStates(const String &states)
    {
        events->send(states.c_str(), "gpio-state", millis());
    }

    String formatBytes(size_t bytes)
    {
        if (bytes < 1024)
        {
            return String(bytes) + " B";
        }
        else if (bytes < (1024 * 1024))
        {
            return String(bytes / 1024.0, 2) + " KB";
        }
        else
        {
            return String(bytes / 1024.0 / 1024.0, 2) + " MB";
        }
    }
};