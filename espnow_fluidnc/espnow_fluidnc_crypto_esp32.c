#include "mbedtls/md.h"
#include "mbedtls/ecdh.h"
#include "espnow_fluidnc_crypto.h"
#include <string.h>
#include "esp_random.h"
#include "mbedtls/version.h"
#include "mbedtls/platform_util.h"
#include "mbedtls/sha256.h"
#include "mbedtls/ecp.h"
#include "mbedtls/entropy.h"
#include "mbedtls/ctr_drbg.h"
void efn_zero(void *p,size_t n){ if(p) mbedtls_platform_zeroize(p,n); }
bool efn_ct_equal(const uint8_t*a,const uint8_t*b,size_t n){uint8_t x=0;size_t i;for(i=0;i<n;i++)x|=(uint8_t)(a[i]^b[i]);return x==0;}
bool efn_sha256(const uint8_t *p,size_t n,uint8_t o[32])
{
#if MBEDTLS_VERSION_NUMBER >= 0x03000000
    return mbedtls_sha256(p,n,o,0)==0;
#else
    return mbedtls_sha256_ret(p,n,o,0)==0;
#endif
}
bool efn_hmac256(const uint8_t*k,size_t kn,const uint8_t*p,size_t n,uint8_t o[32])
{
#if MBEDTLS_VERSION_NUMBER >= 0x03000000
    return mbedtls_sha256_hmac(k,kn,p,n,o)==0;
#else
    return mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), k, kn, p, n, o)==0;
#endif
}
bool efn_random(uint8_t *o,size_t n){if(!o)return false;esp_fill_random(o,n);return true;}
bool efn_p256_keypair(uint8_t priv[32],uint8_t pub[65]){mbedtls_ecp_group g;mbedtls_mpi d;mbedtls_ecp_point q;mbedtls_entropy_context e;mbedtls_ctr_drbg_context c;const unsigned char pers[]="grblhal-espnow-v4";size_t olen=0;int rc;mbedtls_ecp_group_init(&g);mbedtls_mpi_init(&d);mbedtls_ecp_point_init(&q);mbedtls_entropy_init(&e);mbedtls_ctr_drbg_init(&c);rc=mbedtls_ctr_drbg_seed(&c,mbedtls_entropy_func,&e,pers,sizeof(pers)-1);if(!rc)rc=mbedtls_ecp_group_load(&g,MBEDTLS_ECP_DP_SECP256R1);if(!rc)rc=mbedtls_ecp_gen_keypair(&g,&d,&q,mbedtls_ctr_drbg_random,&c);if(!rc)rc=mbedtls_mpi_write_binary(&d,priv,32);if(!rc)rc=mbedtls_ecp_point_write_binary(&g,&q,MBEDTLS_ECP_PF_UNCOMPRESSED,&olen,pub,65);mbedtls_ecp_point_free(&q);mbedtls_mpi_free(&d);mbedtls_ecp_group_free(&g);mbedtls_ctr_drbg_free(&c);mbedtls_entropy_free(&e);if(rc!=0||olen!=65){efn_zero(priv,32);efn_zero(pub,65);}
return rc==0&&olen==65;}
bool efn_p256_shared(const uint8_t priv[32],const uint8_t peer[65],uint8_t out[32]){mbedtls_ecp_group g;mbedtls_mpi d,z;mbedtls_ecp_point q;int rc;mbedtls_ecp_group_init(&g);mbedtls_mpi_init(&d);mbedtls_mpi_init(&z);mbedtls_ecp_point_init(&q);rc=mbedtls_ecp_group_load(&g,MBEDTLS_ECP_DP_SECP256R1);if(!rc)rc=mbedtls_mpi_read_binary(&d,priv,32);if(!rc)rc=mbedtls_ecp_point_read_binary(&g,&q,peer,65);if(!rc)rc=mbedtls_ecdh_compute_shared(&g,&z,&q,&d,NULL,NULL);if(!rc)rc=mbedtls_mpi_write_binary(&z,out,32);mbedtls_ecp_point_free(&q);mbedtls_mpi_free(&d);mbedtls_mpi_free(&z);mbedtls_ecp_group_free(&g);if(rc!=0)efn_zero(out,32);return rc==0;}
