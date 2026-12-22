#ifndef ESPNOW_FLUIDNC_NVS_H
#define ESPNOW_FLUIDNC_NVS_H
#include "espnow_fluidnc_proto.h"
typedef struct {bool(*get)(void*,const char*,void*,size_t*);bool(*set)(void*,const char*,const void*,size_t);bool(*commit)(void*);void*ctx;} efn_blob_store_t;
bool efn_nvs_save(const efn_blob_store_t*,const efn_peer_t*,size_t,const uint8_t secret[32]);
size_t efn_nvs_load(const efn_blob_store_t*,efn_peer_t*,size_t,uint8_t secret_out[32]);
bool efn_nvs_delete(const efn_blob_store_t*,const uint8_t secret[32]);
#endif
