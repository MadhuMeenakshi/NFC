#ifndef FREERTOS_TASK_H
#define FREERTOS_TASK_H

#include "FreeRTOS.h"

typedef void *TaskHandle_t;

typedef void (*TaskFunction_t)(void *);

BaseType_t xTaskCreate(TaskFunction_t task_function,
                       const char *name,
                       uint32_t stack_size,
                       void *parameter,
                       UBaseType_t priority,
                       TaskHandle_t *task_handle);

const char *pcTaskGetName(TaskHandle_t task_handle);

#endif
