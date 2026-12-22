#ifndef MBEDTLS_SHA256_H
#define MBEDTLS_SHA256_H
#include <stddef.h>
#include <stdint.h>
static inline int mbedtls_sha256_ret(const unsigned char*i,size_t n,unsigned char o[32],int s){(void)i;(void)n;(void)o;(void)s;return 0;}static inline int mbedtls_sha256_hmac_ret(const unsigned char*k,size_t z,const unsigned char*i,size_t n,unsigned char o[32],int s){(void)k;(void)z;(void)i;(void)n;(void)o;(void)s;return 0;}
#endif
