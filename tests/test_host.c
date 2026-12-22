#include "../espnow_fluidnc_proto.h"
#include "../espnow_fluidnc_nvs.h"
#include "../espnow_fluidnc_crypto.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct{char keys[3][16];unsigned char blobs[3][256];size_t lens[3];uint32_t now;uint8_t mac[6];uint8_t last[250];size_t lastn;efn_ctx_t *other;} sim_t;
static bool get(void*x,const char*k,void*p,size_t*n){sim_t*s=x;int i=!strcmp(k,"pairs")?0:!strcmp(k,"pairs_tag")?1:2;if(*n<s->lens[i])return false;memcpy(p,s->blobs[i],s->lens[i]);*n=s->lens[i];return true;}
static bool set(void*x,const char*k,const void*p,size_t n){sim_t*s=x;int i=!strcmp(k,"pairs")?0:!strcmp(k,"pairs_tag")?1:2;if(n>256)return false;memcpy(s->blobs[i],p,n);s->lens[i]=n;return true;}
static bool commit(void*x){(void)x;return true;}static sim_t sim;
int main(void){efn_peer_t p[1]={{{1,2,3,4,5,6},{0}}},o[1];uint8_t secret[32],s2[32];assert(efn_random(secret,32));for(int i=0;i<16;i++)p[0].lmk[i]=(uint8_t)i;efn_blob_store_t st={get,set,commit,&sim};assert(efn_nvs_save(&st,p,1,secret));assert(efn_nvs_load(&st,o,1,s2)==1);assert(!memcmp(p,o,sizeof(p)));assert(!memcmp(secret,s2,32));sim.blobs[0][7]^=1;assert(efn_nvs_load(&st,o,1,s2)==0);
 efn_replay_t r={0};assert(efn_replay_accept(&r,7,1,1));assert(!efn_replay_accept(&r,7,1,2));assert(efn_replay_accept(&r,7,3,3));
 puts("host crypto/NVS/replay tests: PASS (ECDH simulator; not a cryptographic vector test)");return 0;}
