#ifndef ESP_RANDOM_H
#define ESP_RANDOM_H
#include <stddef.h>
#include <stdint.h>
static inline void esp_fill_random(void *p,size_t n){uint8_t*q=p;while(n--)*q++=0x5a;}
#endif
