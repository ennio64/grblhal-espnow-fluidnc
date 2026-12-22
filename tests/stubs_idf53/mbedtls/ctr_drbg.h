#ifndef MBEDTLS_CTR_DRBG_H
#define MBEDTLS_CTR_DRBG_H
#include <stddef.h>
typedef struct{int x;}mbedtls_ctr_drbg_context;static inline void mbedtls_ctr_drbg_init(mbedtls_ctr_drbg_context*p){(void)p;}static inline void mbedtls_ctr_drbg_free(mbedtls_ctr_drbg_context*p){(void)p;}static inline int mbedtls_ctr_drbg_seed(mbedtls_ctr_drbg_context*p,int(*f)(void*,unsigned char*,unsigned int),void*e,const unsigned char*s,size_t n){(void)p;(void)f;(void)e;(void)s;(void)n;return 0;}static inline int mbedtls_ctr_drbg_random(void*p,unsigned char*b,size_t n){(void)p;(void)b;(void)n;return 0;}
#endif
