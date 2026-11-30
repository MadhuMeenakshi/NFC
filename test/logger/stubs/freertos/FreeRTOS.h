#ifndef FREERTOS_H
#define FREERTOS_H

#include <stdint.h>

typedef int BaseType_t;
typedef unsigned int UBaseType_t;
typedef uint32_t TickType_t;

#define pdTRUE       1
#define pdFALSE      0
#define pdPASS       1
#define portMAX_DELAY UINT32_MAX

typedef int portMUX_TYPE;

#define portMUX_INITIALIZER_UNLOCKED 0

#define taskENTER_CRITICAL(mux) ((void)(mux))
#define taskEXIT_CRITICAL(mux)  ((void)(mux))

#endif
