#ifndef MBEDTLS_ENTROPY_H
#define MBEDTLS_ENTROPY_H
typedef struct{int x;}mbedtls_entropy_context;static inline void mbedtls_entropy_init(mbedtls_entropy_context*p){(void)p;}static inline void mbedtls_entropy_free(mbedtls_entropy_context*p){(void)p;}static inline int mbedtls_entropy_func(void*p,unsigned char*b,unsigned int n){(void)p;(void)b;(void)n;return 0;}
#endif
