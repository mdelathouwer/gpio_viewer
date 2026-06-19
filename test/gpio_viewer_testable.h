#ifndef GPIO_VIEWER_TESTABLE_H
#define GPIO_VIEWER_TESTABLE_H

// Include mocks first
#include "Arduino.h"
#include "WiFi.h"
#include "WebServer.h"
#include "ESPAsyncWebServer.h"
#include "AsyncTCP.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Make private members accessible for testing
#define private public
#define protected public

// Undefine the macro traps from gpio_viewer.h so we use the plain mock functions
// The header redefines ledcAttachPin and ledcSetup as macros - we handle this
// by pre-defining a flag to skip the initial include guard block
#define _GPIOVIEWER_

// Now include the main content after the guard
// Since _GPIOVIEWER_ is defined, the initial #ifndef block (which has the includes) is skipped
// We already have all those includes from our mocks above

// Define Version15 for consistent testing
#define Version15

// Pull in the rest of gpio_viewer.h content manually since the include guard blocks it
// We'll use a separate include that bypasses the guard

#undef _GPIOVIEWER_
#include "gpio_viewer.h"

#undef private
#undef protected

#endif // GPIO_VIEWER_TESTABLE_H
