// Single translation unit for all tests.
// gpio_viewer.h defines global variables, so it can only be included once.

#include "gpio_viewer_testable.h"
#include <gtest/gtest.h>
#include <string>

// ============================================================================
// formatBytes Tests
// ============================================================================

class FormatBytesTest : public ::testing::Test {
protected:
    GPIOViewer viewer;
};

TEST_F(FormatBytesTest, BytesUnderOneKB) {
    EXPECT_STREQ(viewer.formatBytes(0).c_str(), "0 B");
    EXPECT_STREQ(viewer.formatBytes(1).c_str(), "1 B");
    EXPECT_STREQ(viewer.formatBytes(512).c_str(), "512 B");
    EXPECT_STREQ(viewer.formatBytes(1023).c_str(), "1023 B");
}

TEST_F(FormatBytesTest, BytesInKBRange) {
    String result = viewer.formatBytes(1024);
    EXPECT_NE(std::string(result.c_str()).find("KB"), std::string::npos);

    result = viewer.formatBytes(2048);
    EXPECT_NE(std::string(result.c_str()).find("KB"), std::string::npos);

    result = viewer.formatBytes(1024 * 512);
    EXPECT_NE(std::string(result.c_str()).find("KB"), std::string::npos);
}

TEST_F(FormatBytesTest, BytesInMBRange) {
    String result = viewer.formatBytes(1024 * 1024);
    EXPECT_NE(std::string(result.c_str()).find("MB"), std::string::npos);

    result = viewer.formatBytes(1024 * 1024 * 4);
    EXPECT_NE(std::string(result.c_str()).find("MB"), std::string::npos);
}

TEST_F(FormatBytesTest, ExactKBBoundary) {
    String result = viewer.formatBytes(1024);
    EXPECT_STREQ(result.c_str(), "1.00 KB");
}

TEST_F(FormatBytesTest, ExactMBBoundary) {
    String result = viewer.formatBytes(1024 * 1024);
    EXPECT_STREQ(result.c_str(), "1.00 MB");
}

TEST_F(FormatBytesTest, FractionalKB) {
    // 1536 bytes = 1.50 KB
    String result = viewer.formatBytes(1536);
    EXPECT_STREQ(result.c_str(), "1.50 KB");
}

TEST_F(FormatBytesTest, LargeValues) {
    // 4MB typical flash
    String result = viewer.formatBytes(4194304);
    EXPECT_STREQ(result.c_str(), "4.00 MB");
}

// ============================================================================
// getLedcChannelForPin Tests
// ============================================================================

class LedcChannelTest : public ::testing::Test {
protected:
    GPIOViewer viewer;

    void SetUp() override {
        ledcChannelPinCount = 0;
        for (int i = 0; i < maxChannels; i++) {
            ledcChannelPin[i][0] = 0;
            ledcChannelPin[i][1] = 0;
        }
    }
};

TEST_F(LedcChannelTest, ReturnsNegativeOneForUnmappedPin) {
    EXPECT_EQ(viewer.getLedcChannelForPin(5), -1);
    EXPECT_EQ(viewer.getLedcChannelForPin(0), -1);
    EXPECT_EQ(viewer.getLedcChannelForPin(48), -1);
}

TEST_F(LedcChannelTest, FindsChannelForMappedPin) {
    ledcChannelPin[0][0] = 15;
    ledcChannelPin[0][1] = 0;
    ledcChannelPinCount = 1;

    EXPECT_EQ(viewer.getLedcChannelForPin(15), 0);
}

TEST_F(LedcChannelTest, FindsCorrectChannelAmongMultiple) {
    ledcChannelPin[0][0] = 15;
    ledcChannelPin[0][1] = 0;
    ledcChannelPin[1][0] = 2;
    ledcChannelPin[1][1] = 1;
    ledcChannelPin[2][0] = 4;
    ledcChannelPin[2][1] = 2;
    ledcChannelPinCount = 3;

    EXPECT_EQ(viewer.getLedcChannelForPin(15), 0);
    EXPECT_EQ(viewer.getLedcChannelForPin(2), 1);
    EXPECT_EQ(viewer.getLedcChannelForPin(4), 2);
}

TEST_F(LedcChannelTest, ReturnsNegativeOneForPinNotInList) {
    ledcChannelPin[0][0] = 15;
    ledcChannelPin[0][1] = 0;
    ledcChannelPinCount = 1;

    EXPECT_EQ(viewer.getLedcChannelForPin(16), -1);
    EXPECT_EQ(viewer.getLedcChannelForPin(0), -1);
}

// ============================================================================
// mapLedcReadTo8Bit Tests
// ============================================================================

class MapLedcTest : public ::testing::Test {
protected:
    GPIOViewer viewer;

    void SetUp() override {
        for (int i = 0; i < 64; i++) {
            mock_ledc_values[i] = 0;
            channels_resolution[i] = 8;
        }
    }
};

TEST_F(MapLedcTest, ZeroDutyMapsToZero) {
    mock_ledc_values[0] = 0;
    channels_resolution[0] = 8;

    uint32_t originalValue;
    int result = viewer.mapLedcReadTo8Bit(0, &originalValue);

    EXPECT_EQ(result, 0);
    EXPECT_EQ(originalValue, 0u);
}

TEST_F(MapLedcTest, MaxDutyMapsTo255) {
    channels_resolution[0] = 8;
    mock_ledc_values[0] = 255;

    uint32_t originalValue;
    int result = viewer.mapLedcReadTo8Bit(0, &originalValue);

    EXPECT_EQ(result, 255);
    EXPECT_EQ(originalValue, 255u);
}

TEST_F(MapLedcTest, MidDutyMapsToMid) {
    channels_resolution[0] = 8;
    mock_ledc_values[0] = 127;

    uint32_t originalValue;
    int result = viewer.mapLedcReadTo8Bit(0, &originalValue);

    EXPECT_EQ(result, 127);
    EXPECT_EQ(originalValue, 127u);
}

TEST_F(MapLedcTest, HigherResolutionMapsCorrectly) {
    channels_resolution[1] = 10; // max = 1023
    mock_ledc_values[1] = 512;

    uint32_t originalValue;
    int result = viewer.mapLedcReadTo8Bit(1, &originalValue);

    EXPECT_EQ(originalValue, 512u);
    // map(512, 0, 1023, 0, 255) = 127
    EXPECT_GE(result, 125);
    EXPECT_LE(result, 128);
}

TEST_F(MapLedcTest, SixteenBitResolution) {
    channels_resolution[2] = 16; // max = 65535
    mock_ledc_values[2] = 65535;

    uint32_t originalValue;
    int result = viewer.mapLedcReadTo8Bit(2, &originalValue);

    EXPECT_EQ(result, 255);
    EXPECT_EQ(originalValue, 65535u);
}

TEST_F(MapLedcTest, SixteenBitHalfDuty) {
    channels_resolution[3] = 16; // max = 65535
    mock_ledc_values[3] = 32768;

    uint32_t originalValue;
    int result = viewer.mapLedcReadTo8Bit(3, &originalValue);

    EXPECT_EQ(originalValue, 32768u);
    // map(32768, 0, 65535, 0, 255) ~= 127
    EXPECT_GE(result, 126);
    EXPECT_LE(result, 128);
}

// ============================================================================
// readGPIO Tests
// ============================================================================

class ReadGPIOTest : public ::testing::Test {
protected:
    GPIOViewer viewer;

    void SetUp() override {
        ledcChannelPinCount = 0;
        for (int i = 0; i < maxChannels; i++) {
            ledcChannelPin[i][0] = 0;
            ledcChannelPin[i][1] = 0;
        }
        for (int i = 0; i < 64; i++) {
            mock_pin_states[i] = 0;
            mock_ledc_values[i] = 0;
            channels_resolution[i] = 8;
        }
    }
};

TEST_F(ReadGPIOTest, DigitalPinLowReturnsZero) {
    mock_pin_states[5] = LOW;

    uint32_t originalValue;
    pinTypes pintype;
    int result = viewer.readGPIO(5, &originalValue, &pintype);

    EXPECT_EQ(pintype, digitalPin);
    EXPECT_EQ(originalValue, 0u);
    EXPECT_EQ(result, 0);
}

TEST_F(ReadGPIOTest, DigitalPinHighReturns256) {
    mock_pin_states[5] = HIGH;

    uint32_t originalValue;
    pinTypes pintype;
    int result = viewer.readGPIO(5, &originalValue, &pintype);

    EXPECT_EQ(pintype, digitalPin);
    EXPECT_EQ(originalValue, 1u);
    EXPECT_EQ(result, 256);
}

TEST_F(ReadGPIOTest, PWMPinReturnsMappedValue) {
    ledcChannelPin[0][0] = 15;
    ledcChannelPin[0][1] = 0;
    ledcChannelPinCount = 1;

    channels_resolution[0] = 8;
    mock_ledc_values[0] = 128;

    uint32_t originalValue;
    pinTypes pintype;
    int result = viewer.readGPIO(15, &originalValue, &pintype);

    EXPECT_EQ(pintype, PWMPin);
    EXPECT_EQ(originalValue, 128u);
    EXPECT_EQ(result, 128);
}

TEST_F(ReadGPIOTest, PWMPinMaxDuty) {
    ledcChannelPin[0][0] = 2;
    ledcChannelPin[0][1] = 0;
    ledcChannelPinCount = 1;

    channels_resolution[0] = 8;
    mock_ledc_values[0] = 255;

    uint32_t originalValue;
    pinTypes pintype;
    int result = viewer.readGPIO(2, &originalValue, &pintype);

    EXPECT_EQ(pintype, PWMPin);
    EXPECT_EQ(originalValue, 255u);
    EXPECT_EQ(result, 255);
}

TEST_F(ReadGPIOTest, MultiplePWMPins) {
    ledcChannelPin[0][0] = 15;
    ledcChannelPin[0][1] = 0;
    ledcChannelPin[1][0] = 2;
    ledcChannelPin[1][1] = 1;
    ledcChannelPinCount = 2;

    channels_resolution[0] = 8;
    channels_resolution[1] = 8;
    mock_ledc_values[0] = 100;
    mock_ledc_values[1] = 200;

    uint32_t originalValue;
    pinTypes pintype;

    int result1 = viewer.readGPIO(15, &originalValue, &pintype);
    EXPECT_EQ(pintype, PWMPin);
    EXPECT_EQ(result1, 100);

    int result2 = viewer.readGPIO(2, &originalValue, &pintype);
    EXPECT_EQ(pintype, PWMPin);
    EXPECT_EQ(result2, 200);
}

TEST_F(ReadGPIOTest, DigitalPinBoundaryGPIO0) {
    mock_pin_states[0] = HIGH;

    uint32_t originalValue;
    pinTypes pintype;
    int result = viewer.readGPIO(0, &originalValue, &pintype);

    EXPECT_EQ(pintype, digitalPin);
    EXPECT_EQ(result, 256);
}

TEST_F(ReadGPIOTest, DigitalPinBoundaryMaxGPIO) {
    // Test pin 48 (maxGPIOPins - 1)
    mock_pin_states[48] = LOW;

    uint32_t originalValue;
    pinTypes pintype;
    int result = viewer.readGPIO(48, &originalValue, &pintype);

    EXPECT_EQ(pintype, digitalPin);
    EXPECT_EQ(result, 0);
}

// ============================================================================
// resetStatePins Tests
// ============================================================================

class ResetStatePinsTest : public ::testing::Test {
protected:
    GPIOViewer viewer;

    void SetUp() override {
        ledcChannelPinCount = 0;
        for (int i = 0; i < 64; i++) {
            mock_pin_states[i] = 0;
            mock_ledc_values[i] = 0;
            channels_resolution[i] = 8;
        }
    }
};

TEST_F(ResetStatePinsTest, InitializesAllPinStates) {
    mock_pin_states[5] = HIGH;
    mock_pin_states[10] = HIGH;

    viewer.resetStatePins();

    // resetStatePins stores the return value of readGPIO (256 for HIGH digital)
    EXPECT_EQ(viewer.lastPinStates[5], 256u);
    EXPECT_EQ(viewer.lastPinStates[10], 256u);
    EXPECT_EQ(viewer.lastPinStates[0], 0u);
    EXPECT_EQ(viewer.lastPinStates[1], 0u);
}

TEST_F(ResetStatePinsTest, AllPinsLowAfterReset) {
    viewer.resetStatePins();

    for (int i = 0; i < maxGPIOPins; i++) {
        EXPECT_EQ(viewer.lastPinStates[i], 0u)
            << "Pin " << i << " should be 0 after reset with all pins LOW";
    }
}

// ============================================================================
// generateIndexHTML Tests
// ============================================================================

class GenerateIndexHTMLTest : public ::testing::Test {
protected:
    GPIOViewer viewer;
};

TEST_F(GenerateIndexHTMLTest, ContainsDoctype) {
    String html = viewer.generateIndexHTML();
    std::string result(html.c_str());
    EXPECT_NE(result.find("<!DOCTYPE html>"), std::string::npos);
}

TEST_F(GenerateIndexHTMLTest, ContainsBaseURL) {
    String html = viewer.generateIndexHTML();
    std::string result(html.c_str());
    EXPECT_NE(result.find("thelastoutpostworkshop.github.io"), std::string::npos);
}

TEST_F(GenerateIndexHTMLTest, ContainsGPIOViewerTitle) {
    String html = viewer.generateIndexHTML();
    std::string result(html.c_str());
    EXPECT_NE(result.find("<title>GPIOViewer</title>"), std::string::npos);
}

TEST_F(GenerateIndexHTMLTest, ContainsAppDiv) {
    String html = viewer.generateIndexHTML();
    std::string result(html.c_str());
    EXPECT_NE(result.find("<div id='app'></div>"), std::string::npos);
}

TEST_F(GenerateIndexHTMLTest, ContainsIPAddress) {
    String html = viewer.generateIndexHTML();
    std::string result(html.c_str());
    EXPECT_NE(result.find("192.168.1.100"), std::string::npos);
}

TEST_F(GenerateIndexHTMLTest, ContainsPortSetting) {
    String html = viewer.generateIndexHTML();
    std::string result(html.c_str());
    EXPECT_NE(result.find("8080"), std::string::npos);
}

TEST_F(GenerateIndexHTMLTest, ContainsGpioSettings) {
    String html = viewer.generateIndexHTML();
    std::string result(html.c_str());
    EXPECT_NE(result.find("window.gpio_settings"), std::string::npos);
}

TEST_F(GenerateIndexHTMLTest, ContainsVueScript) {
    String html = viewer.generateIndexHTML();
    std::string result(html.c_str());
    EXPECT_NE(result.find("GPIOViewerVue.js"), std::string::npos);
}

TEST_F(GenerateIndexHTMLTest, ContainsMainCSS) {
    String html = viewer.generateIndexHTML();
    std::string result(html.c_str());
    EXPECT_NE(result.find("main.css"), std::string::npos);
}

TEST_F(GenerateIndexHTMLTest, CustomPortReflectedInHTML) {
    viewer.setPort(5555);
    String html = viewer.generateIndexHTML();
    std::string result(html.c_str());
    EXPECT_NE(result.find("5555"), std::string::npos);
}

TEST_F(GenerateIndexHTMLTest, HTMLIsWellFormed) {
    String html = viewer.generateIndexHTML();
    std::string result(html.c_str());
    EXPECT_NE(result.find("<html"), std::string::npos);
    EXPECT_NE(result.find("</html>"), std::string::npos);
    EXPECT_NE(result.find("<head>"), std::string::npos);
    EXPECT_NE(result.find("</head>"), std::string::npos);
    EXPECT_NE(result.find("<body>"), std::string::npos);
    EXPECT_NE(result.find("</body>"), std::string::npos);
}

TEST_F(GenerateIndexHTMLTest, ContainsFreeSketchRam) {
    String html = viewer.generateIndexHTML();
    std::string result(html.c_str());
    EXPECT_NE(result.find("freeSketchRam"), std::string::npos);
}

// ============================================================================
// Setter and Configuration Tests
// ============================================================================

class SettersTest : public ::testing::Test {
protected:
    GPIOViewer viewer;
};

TEST_F(SettersTest, DefaultPortIs8080) {
    EXPECT_EQ(viewer.port, 8080);
}

TEST_F(SettersTest, SetPortChangesPort) {
    viewer.setPort(5555);
    EXPECT_EQ(viewer.port, 5555);
}

TEST_F(SettersTest, SetPortToZero) {
    viewer.setPort(0);
    EXPECT_EQ(viewer.port, 0);
}

TEST_F(SettersTest, SetPortToMaxUint16) {
    viewer.setPort(65535);
    EXPECT_EQ(viewer.port, 65535);
}

TEST_F(SettersTest, DefaultSamplingIntervalIs100) {
    EXPECT_EQ(viewer.samplingInterval, 100u);
}

TEST_F(SettersTest, SetSamplingIntervalChangesValue) {
    viewer.setSamplingInterval(25);
    EXPECT_EQ(viewer.samplingInterval, 25u);
}

TEST_F(SettersTest, SetSamplingIntervalToOne) {
    viewer.setSamplingInterval(1);
    EXPECT_EQ(viewer.samplingInterval, 1u);
}

TEST_F(SettersTest, SetSamplingIntervalToLargeValue) {
    viewer.setSamplingInterval(10000);
    EXPECT_EQ(viewer.samplingInterval, 10000u);
}

// ============================================================================
// Constants Tests
// ============================================================================

TEST(ConstantsTest, MaxGPIOPinsIs49) {
    EXPECT_EQ(maxGPIOPins, 49);
}

TEST(ConstantsTest, MaxChannelsIs64) {
    EXPECT_EQ(maxChannels, 64);
}

TEST(ConstantsTest, SentIntervalIfNoActivityIs1000) {
    EXPECT_EQ(sentIntervalIfNoActivity, 1000L);
}

TEST(PinTypesTest, DigitalPinIsZero) {
    EXPECT_EQ(digitalPin, 0);
}

TEST(PinTypesTest, PWMPinIsOne) {
    EXPECT_EQ(PWMPin, 1);
}

TEST(PinTypesTest, AnalogPinIsTwo) {
    EXPECT_EQ(analogPin, 2);
}

// ============================================================================
// checkGPIOValues Tests
// ============================================================================

class CheckGPIOValuesTest : public ::testing::Test {
protected:
    GPIOViewer viewer;

    void SetUp() override {
        ledcChannelPinCount = 0;
        for (int i = 0; i < maxChannels; i++) {
            ledcChannelPin[i][0] = 0;
            ledcChannelPin[i][1] = 0;
        }
        for (int i = 0; i < 64; i++) {
            mock_pin_states[i] = 0;
            mock_ledc_values[i] = 0;
            channels_resolution[i] = 8;
        }
        // Set up events mock
        viewer.events = new AsyncEventSource("/events");
        // Initialize pin states
        viewer.resetStatePins();
    }

    void TearDown() override {
        delete viewer.events;
        viewer.events = nullptr;
    }
};

TEST_F(CheckGPIOValuesTest, NoChangesReturnsFalse) {
    bool result = viewer.checkGPIOValues();
    EXPECT_FALSE(result);
}

TEST_F(CheckGPIOValuesTest, PinChangeReturnsTrue) {
    // Change a pin after reset
    mock_pin_states[5] = HIGH;
    bool result = viewer.checkGPIOValues();
    EXPECT_TRUE(result);
}

TEST_F(CheckGPIOValuesTest, SendsEventOnChange) {
    mock_pin_states[5] = HIGH;
    viewer.checkGPIOValues();

    EXPECT_GT(viewer.events->sendCount, 0);
    EXPECT_EQ(viewer.events->lastEvent, "gpio-state");
}

TEST_F(CheckGPIOValuesTest, UpdatesLastPinStatesAfterChange) {
    mock_pin_states[5] = HIGH;
    viewer.checkGPIOValues();

    // Second call with same state should return false
    bool result = viewer.checkGPIOValues();
    EXPECT_FALSE(result);
}

TEST_F(CheckGPIOValuesTest, MultiplePinChangesDetected) {
    mock_pin_states[5] = HIGH;
    mock_pin_states[10] = HIGH;
    bool result = viewer.checkGPIOValues();
    EXPECT_TRUE(result);

    // Verify the JSON contains both pins
    std::string msg = viewer.events->lastMessage;
    EXPECT_NE(msg.find("\"5\""), std::string::npos);
    EXPECT_NE(msg.find("\"10\""), std::string::npos);
}

// ============================================================================
// checkFreeHeap Tests
// ============================================================================

class CheckFreeHeapTest : public ::testing::Test {
protected:
    GPIOViewer viewer;

    void SetUp() override {
        viewer.events = new AsyncEventSource("/events");
        viewer.freeHeap = 0;
    }

    void TearDown() override {
        delete viewer.events;
        viewer.events = nullptr;
    }
};

TEST_F(CheckFreeHeapTest, DetectsHeapChange) {
    // esp_get_free_heap_size returns 200000, freeHeap starts at 0
    bool result = viewer.checkFreeHeap();
    EXPECT_TRUE(result);
    EXPECT_EQ(viewer.freeHeap, 200000u);
}

TEST_F(CheckFreeHeapTest, NoChangeReturnsFalse) {
    viewer.freeHeap = 200000; // Same as mock returns
    bool result = viewer.checkFreeHeap();
    EXPECT_FALSE(result);
}

TEST_F(CheckFreeHeapTest, SendsEventOnChange) {
    viewer.checkFreeHeap();
    EXPECT_EQ(viewer.events->lastEvent, "free_heap");
    EXPECT_GT(viewer.events->sendCount, 0);
}
