#ifndef TASK_H
#define TASK_H
#include "FreeRTOS.h"
typedef void *TaskHandle_t; typedef struct { int x; } StaticTask_t;
static inline TickType_t xTaskGetTickCount(void){return 100;}
static inline TaskHandle_t xTaskCreateStatic(void(*f)(void*),const char*n,uint32_t s,void*a,UBaseType_t p,StackType_t*b,StaticTask_t*c){(void)f;(void)n;(void)s;(void)a;(void)p;(void)b;(void)c;return (void*)1;}
#endif
