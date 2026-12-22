#ifndef QUEUE_H
#define QUEUE_H
#include "FreeRTOS.h"
typedef void *QueueHandle_t; typedef struct { int x; } StaticQueue_t;
static inline QueueHandle_t xQueueCreateStatic(unsigned a,unsigned b,uint8_t*c,StaticQueue_t*d){(void)a;(void)b;(void)c;(void)d;return (void*)1;}
static inline BaseType_t xQueueSend(QueueHandle_t q,const void*p,TickType_t t){(void)q;(void)p;(void)t;return 1;}
static inline BaseType_t xQueueReceive(QueueHandle_t q,void*p,TickType_t t){(void)q;(void)p;(void)t;return 0;}
#endif
