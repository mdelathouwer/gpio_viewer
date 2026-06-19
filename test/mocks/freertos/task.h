#ifndef TASK_H_MOCK
#define TASK_H_MOCK
#define INC_TASK_H

#include "FreeRTOS.h"

typedef void (*TaskFunction_t)(void*);

inline BaseType_t xTaskCreate(
    TaskFunction_t pvTaskCode,
    const char* pcName,
    uint32_t usStackDepth,
    void* pvParameters,
    int uxPriority,
    TaskHandle_t* pxCreatedTask)
{
    (void)pvTaskCode; (void)pcName; (void)usStackDepth;
    (void)pvParameters; (void)uxPriority; (void)pxCreatedTask;
    return 1; // pdPASS
}

#endif
