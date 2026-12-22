#ifndef FREERTOS_H
#define FREERTOS_H
#include <stdint.h>
typedef uint32_t TickType_t; typedef unsigned int UBaseType_t; typedef int BaseType_t; typedef uint32_t StackType_t;
typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(m) ((void)(m))
#define portEXIT_CRITICAL(m) ((void)(m))
#define pdTRUE 1
#define pdMS_TO_TICKS(x) (x)
#define tskIDLE_PRIORITY 0
#define portTICK_PERIOD_MS 1u
#endif
