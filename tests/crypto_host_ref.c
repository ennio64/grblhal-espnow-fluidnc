/* HOST-ONLY deterministic crypto test backend. Not suitable for firmware/security.
 * SHA/HMAC use OpenSSL libcrypto; ECDH is a symmetric deterministic simulator. */
#include "../espnow_fluidnc_crypto.h"
#include <string.h>
#include <openssl/sha.h>
#include <openssl/hmac.h>
#include <openssl/rand.h>
void efn_zero(void*p,size_t n){volatile unsigned char*q=p;while(n--)*q++=0;}
bool efn_ct_equal(const uint8_t*a,const uint8_t*b,size_t n){unsigned x=0;for(size_t i=0;i<n;i++)x|=a[i]^b[i];return x==0;}
bool efn_sha256(const uint8_t*p,size_t n,uint8_t o[32]){return SHA256(p,n,o)!=NULL;}
bool efn_hmac256(const uint8_t*k,size_t kn,const uint8_t*p,size_t n,uint8_t o[32]){unsigned l=0;return HMAC(EVP_sha256(),k,(int)kn,p,n,o,&l)!=NULL&&l==32;}
bool efn_random(uint8_t*p,size_t n){return RAND_bytes(p,(int)n)==1;}
bool efn_p256_keypair(uint8_t priv[32],uint8_t pub[65]){if(RAND_bytes(priv,32)!=1)return false;pub[0]=4;memcpy(pub+1,priv,32);uint8_t b[33];memcpy(b,priv,32);b[32]=0xA5;SHA256(b,33,pub+33);return true;}
bool efn_p256_shared(const uint8_t priv[32],const uint8_t peer[65],uint8_t out[32]){uint8_t own[65],b[65];own[0]=4;memcpy(own+1,priv,32);uint8_t tmp[33];memcpy(tmp,priv,32);tmp[32]=0xA5;SHA256(tmp,33,own+33);/* symmetric test agreement from public points */if(memcmp(own,peer,65)<0){memcpy(b,own,65);memcpy(b+0,own,65);uint8_t mix[130];memcpy(mix,own,65);memcpy(mix+65,peer,65);SHA256(mix,sizeof(mix),out);}else{uint8_t mix[130];memcpy(mix,peer,65);memcpy(mix+65,own,65);SHA256(mix,sizeof(mix),out);}return true;}
