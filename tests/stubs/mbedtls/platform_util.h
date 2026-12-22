#ifndef MBEDTLS_PLATFORM_UTIL_H
#define MBEDTLS_PLATFORM_UTIL_H
#include <stddef.h>
#include <string.h>
static inline void mbedtls_platform_zeroize(void*p,size_t n){volatile unsigned char*q=p;while(n--)*q++=0;}
#endif
