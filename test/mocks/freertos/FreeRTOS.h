#ifndef FREERTOS_H_MOCK
#define FREERTOS_H_MOCK
#define INC_FREERTOS_H

typedef void* TaskHandle_t;
typedef unsigned int TickType_t;
typedef int BaseType_t;

#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
#define portMAX_DELAY 0xFFFFFFFF

inline void vTaskDelay(TickType_t ticks) { (void)ticks; }

#endif
