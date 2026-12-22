#ifndef ESPNOW_FLUIDNC_CRYPTO_H
#define ESPNOW_FLUIDNC_CRYPTO_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define EFN_HASH_LEN 32u
#define EFN_KEY_LEN 16u
bool efn_sha256(const uint8_t *in,size_t n,uint8_t out[32]);
bool efn_hmac256(const uint8_t *key,size_t kn,const uint8_t *in,size_t n,uint8_t out[32]);
bool efn_random(uint8_t *out,size_t n);
bool efn_p256_keypair(uint8_t priv[32],uint8_t pub[65]);
bool efn_p256_shared(const uint8_t priv[32],const uint8_t peer_pub[65],uint8_t out[32]);
void efn_zero(void *p,size_t n);
bool efn_ct_equal(const uint8_t *a,const uint8_t *b,size_t n);
#endif
